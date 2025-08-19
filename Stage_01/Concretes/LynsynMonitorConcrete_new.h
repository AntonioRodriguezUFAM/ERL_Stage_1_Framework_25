#pragma once

// Project interfaces
#include "../Interfaces/ILynsynMonitor.h"
#include "../Interfaces/ISystemMetricsAggregator.h"
#include "../SharedStructures/ThreadManager.h"
#include "../SharedStructures/allModulesStatcs.h"
#include "../SharedStructures/LynsynMonitorConfig.h"

// STL / system
#include <atomic>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

// Logging
#include <spdlog/spdlog.h>

// Lynsyn C library
extern "C" {
  // If you use a different include path, update this line accordingly.
  #include "lynsyn.h"
  // Some trees' lynsyn.h don't declare this; add a safe forward decl so C++ sees it.
  int lynsyn_reset_device(void);
}

/**
 * @class LynsynMonitorConcrete
 * @brief Concrete implementation of ILynsynMonitor that drives the Lynsyn board
 *        using liblynsyn. Designed to be robust against device glitches without
 *        resetting the USB hub/port (so UVC cameras stay up).
 */
class LynsynMonitorConcrete final : public ILynsynMonitor {
public:
    explicit LynsynMonitorConcrete(std::shared_ptr<ISystemMetricsAggregator> aggregator,
                                   ThreadManager& threadManager)
        : initialized_(false),
          running_(false),
          threadManager_(threadManager),
          threadShouldExit_(false),
          metricAggregator_(std::move(aggregator)) {
        spdlog::debug("[LynsynMonitorConcrete] ctor");
    }

    ~LynsynMonitorConcrete() override {
        stop();
    }

    // Small accessor used by your app:
    bool isRunning() const noexcept { return running_.load(); }

    // Make UsbGuard public so external code can use it (your app does).
    struct UsbGuard {
        using Fn = void(*)();
        Fn onExit;
        explicit UsbGuard(Fn f) : onExit(f) {}
        ~UsbGuard() { if (onExit) onExit(); }
    };


    // --- ILynsynMonitor API -------------------------------------------------

    bool configure(const LynsynMonitorConfig& config) override {
        config_ = config;
        const bool ok = config_.validate();
        if (!ok) {
            reportError("[LynsynMonitorConcrete] Invalid LynsynMonitorConfig");
        }
        return ok;
    }

    bool initialize() override {
        std::lock_guard<std::mutex> g(lifecycleMutex_);
        if (initialized_) {
            spdlog::warn("[LynsynMonitorConcrete] initialize() called but already initialized");
            return true;
        }

        spdlog::info("[LynsynMonitorConcrete] Initializing Lynsyn library...");
        constexpr int MAX_ATTEMPTS = 5;
        constexpr std::chrono::milliseconds DELAY(800);

        for (int attempt = 1; attempt <= MAX_ATTEMPTS; ++attempt) {
            if (lynsyn_init()) {
                initialized_ = true;
                spdlog::info("[LynsynMonitorConcrete] Lynsyn initialized (attempt {}/{})", attempt, MAX_ATTEMPTS);
                return true;
            }
            spdlog::warn("[LynsynMonitorConcrete] lynsyn_init() failed (attempt {}/{}). Retrying in {} ms...",
                         attempt, MAX_ATTEMPTS, DELAY.count());
            std::this_thread::sleep_for(DELAY);
            // Best-effort: release any partial state before retrying
            lynsyn_release();
        }

        reportError("[LynsynMonitorConcrete] Failed to initialize Lynsyn after retries");
        return false;
    }

    void startMonitoring() override {
        std::lock_guard<std::mutex> g(lifecycleMutex_);
        if (!initialized_) {
            reportError("[LynsynMonitorConcrete] startMonitoring() called before initialize()");
            return;
        }
        if (running_) {
            spdlog::warn("[LynsynMonitorConcrete] startMonitoring() called but already running");
            return;
        }

        // Open CSV if configured
        if (!config_.outputCSV.empty()) {
            outputFile_.open(config_.outputCSV, std::ios::out | std::ios::trunc);
            if (!outputFile_) {
                reportError(std::string("[LynsynMonitorConcrete] Failed to open CSV file: ") + config_.outputCSV);
            } else {
                // Minimal header (you can extend this to include totals/avg power if desired)
                outputFile_ << "time_s";
                outputFile_ << ",pc0,pc1,pc2,pc3";
                // We don't know sensor count ahead of time (depends on HW version). We'll write as we go.
                outputFile_ << ",i0,v0,i1,v1,i2,v2";
                outputFile_ << "\n";
            }
        }

        // Arm sampling mode
        armSamplingMode_();

        // Start worker thread
        threadShouldExit_ = false;
        threadManager_.addThread(Component::Lynsyn,
            std::thread(&LynsynMonitorConcrete::monitoringThreadLoop_, this));
        running_ = true;
        spdlog::info("[LynsynMonitorConcrete] Monitoring started");
    }

    void stop() override {
        threadShouldExit_ = true;

        {
            std::lock_guard<std::mutex> g(lifecycleMutex_);
            if (running_) {
                threadManager_.joinThreadsFor(Component::Lynsyn);
                running_ = false;
            }
        }

        {
            std::lock_guard<std::mutex> g(lifecycleMutex_);
            if (initialized_) {
                // Let the library clean only Lynsyn device (no hub reset).
                lynsyn_release();
                initialized_ = false;
            }
        }

        if (outputFile_.is_open()) {
            outputFile_.close();
        }

        spdlog::info("[LynsynMonitorConcrete] Monitoring stopped");
    }

    void setSampleCallback(std::function<void(const LynsynSample&)> cb) override {
        sampleCallback_ = std::move(cb);
    }

    void setErrorCallback(std::function<void(const std::string&)> cb) override {
        errorCallback_ = std::move(cb);
    }

private:
    // --- Worker loop --------------------------------------------------------

    /**
     * Robust monitoring loop:
     *  - Reads samples with timeouts handled by lib (see your patched liblynsyn).
     *  - On repeated failures, performs **device-only** reset/reinit via lib API.
     *  - Never touches USB hub/port sysfs, so cameras remain unaffected.
     */
    void monitoringThreadLoop_() {
        spdlog::debug("[LynsynMonitorConcrete] monitoring thread started");

        constexpr int MAX_CONSECUTIVE_FAILS = 10;
        constexpr std::chrono::milliseconds BASE_BACKOFF{250};

        int consecutiveFails = 0;
        static std::atomic<size_t> sampleCount{0};

        // Ensure sampling is armed (if someone disabled it externally, re-arm)
        armSamplingMode_();

        while (!threadShouldExit_) {
            LynsynSample raw{};
            const bool got = lynsyn_getNextSample(&raw);

            if (!got) {
                consecutiveFails++;
                const auto backoff = BASE_BACKOFF * (1 << std::min(consecutiveFails - 1, 5)); // capped
                spdlog::warn("[LynsynMonitorConcrete] Failed to get sample (fail #{})  backoff {} ms",
                             consecutiveFails, backoff.count());

                // After a couple of misses, try to self-heal using the library's device-only reset/reopen.
                if (consecutiveFails == 2 || (consecutiveFails > 2 && consecutiveFails % 3 == 0)) {
                    spdlog::warn("[LynsynMonitorConcrete] Attempting Lynsyn device-only reset via lib");
                    tryDeviceOnlyResetAndRearm_();
                }

                if (consecutiveFails >= MAX_CONSECUTIVE_FAILS) {
                    reportError("[LynsynMonitorConcrete] Too many consecutive failures; stopping monitor");
                    break;
                }

                std::this_thread::sleep_for(backoff);
                continue;
            }

            // Success
            consecutiveFails = 0;

            // Device signalled halt?
            if (raw.flags & SAMPLE_FLAG_HALTED) {
                spdlog::info("[LynsynMonitorConcrete] Device halted sampling");
                // For periodic sampling, simply re-arm; for BP-only, stop.
                if (config_.periodSampling) {
                    armSamplingMode_();
                    continue;
                } else {
                    break;
                }
            }

            // Convert & publish
            PowerStats stats = convertLynsynSampleToPowerStats_(raw);
            if (metricAggregator_) {
                metricAggregator_->pushMetrics(stats.timestamp, [&stats](SystemMetricsSnapshot& snap) {
                    snap.powerStats = stats;
                });
            }
            if (sampleCallback_) {
                sampleCallback_(raw);
            }

            // Optional CSV logging
            if (outputFile_.is_open()) {
                const double seconds = lynsyn_cyclesToSeconds(raw.time);
                outputFile_ << seconds
                            << "," << raw.pc[0] << "," << raw.pc[1] << "," << raw.pc[2] << "," << raw.pc[3];

                // Up to 3 sensors for HW >= 3.0 (per liblynsyn); values are already SI from conversion.
                // If fewer sensors, lib fills with zero.
                outputFile_ << "," << raw.current[0] << "," << raw.voltage[0]
                            << "," << raw.current[1] << "," << raw.voltage[1]
                            << "," << raw.current[2] << "," << raw.voltage[2]
                            << "\n";
            }

            if ((++sampleCount % 2000) == 0) {
                spdlog::debug("[LynsynMonitorConcrete] processed {} samples", sampleCount.load());
            }
        }

        spdlog::info("[LynsynMonitorConcrete] monitoring thread exiting");
    }

    // --- Helpers ------------------------------------------------------------

    void armSamplingMode_() {
        // Decide and (re)start sampling according to config
        if (config_.periodSampling) {
            lynsyn_startPeriodSampling(config_.durationSec, config_.coreMask);
        } else if (config_.startBreakpoint != 0 && config_.endBreakpoint != 0) {
            lynsyn_startBpSampling(config_.startBreakpoint, config_.endBreakpoint, config_.coreMask);
        } else {
            // Fallback to periodic if config is incomplete
            lynsyn_startPeriodSampling(config_.durationSec, config_.coreMask);
        }
    }

    /**
     * Attempt a **device-only** reset + reopen using liblynsyn, then re-arm sampling.
     * Requires your liblynsyn to implement a robust lynsyn_reset_device() that:
     *  - releases interface,
     *  - does libusb_reset_device on Lynsyn,
     *  - closes/reopens the handle and reclaims the interface,
     *  - refreshes endpoints,
     *  - does NOT reset the hub/port.
     */
    void tryDeviceOnlyResetAndRearm_() {
        // We guard this whole sequence to avoid concurrent resets if you ever add more threads.
        std::lock_guard<std::mutex> g(lifecycleMutex_);

        // If someone requested shutdown, bail quickly.
        if (threadShouldExit_) return;

        // Ask lib to reset the device (device-only).
        const int ret = lynsyn_reset_device();
        if (ret != 0) {
            spdlog::error("[LynsynMonitorConcrete] lynsyn_reset_device failed: {}", ret);
            // Fall through to full re-init path below.
        }

        // Reinitialize Lynsyn lib (idempotent if your patched lib handles inited flags)
        // We do a cautious sequence: release -> small delay -> init.
        lynsyn_release();
        std::this_thread::sleep_for(std::chrono::milliseconds(200));

        if (!lynsyn_init()) {
            spdlog::error("[LynsynMonitorConcrete] lynsyn_init() failed after device-only reset");
            return;
        }

        // Re-arm sampling mode
        armSamplingMode_();
        spdlog::info("[LynsynMonitorConcrete] Lynsyn re-armed after device-only reset");
    }

    void reportError(const std::string& msg) {
        if (errorCallback_) {
            errorCallback_(msg);
        } else {
            spdlog::error("{}", msg);
        }
    }

    // Convert LynsynSample -> PowerStats (lightweight; assumes SI units from lib)
    PowerStats convertLynsynSampleToPowerStats_(const LynsynSample& s) {
        PowerStats stats;
        stats.timestamp = std::chrono::system_clock::now();

        // currents/voltages are doubles already (amps/volts) as produced by liblynsyns conversion
        const unsigned maxSensors = 3; // HW >= 3.0 has 3 sensors; others may map to 7 with zeros
        stats.currents.reserve(maxSensors);
        stats.voltages.reserve(maxSensors);
        for (unsigned i = 0; i < maxSensors; ++i) {
            stats.currents.push_back(static_cast<double>(s.current[i]));
            stats.voltages.push_back(static_cast<double>(s.voltage[i]));
        }
        return stats;
    }

   

private:
    // Config + callbacks
    LynsynMonitorConfig config_;
    std::function<void(const LynsynSample&)>   sampleCallback_;
    std::function<void(const std::string&)>    errorCallback_;

    // State
    std::atomic<bool> initialized_;
    std::atomic<bool> running_;
    ThreadManager&     threadManager_;
    std::atomic<bool>  threadShouldExit_;
    std::ofstream      outputFile_;
    std::shared_ptr<ISystemMetricsAggregator> metricAggregator_;

    // Guards
    std::mutex lifecycleMutex_;

    

};
