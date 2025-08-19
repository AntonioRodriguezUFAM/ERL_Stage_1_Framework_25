//========================================  SOLUTION 02 ===================================
// // LynsynMonitorConcrete.h
// #ifndef LYSYN_MONITOR_CONCRETE_H
// #define LYSYN_MONITOR_CONCRETE_H

// //#include "../Includes/lynsyn_wrapper.h"
// #include "../Interfaces/ILynsynMonitor.h"
// #include "../SharedStructures/ThreadManager.h"
// #include "../Interfaces/ISystemMetricsAggregator.h"
// #include "../SharedStructures/allModulesStatcs.h"
// #include "../SharedStructures/LynsynMonitorConfig.h"

// #include <thread>
// #include <functional>
// #include <memory>
// #include <atomic>
// #include <chrono>
// #include <mutex>
// #include <string>
// #include <vector>
// #include <fstream>
// #include <spdlog/spdlog.h>
// #include <fmt/format.h> // Use fmtlib instead of <format>
// #include <iomanip>
// #include <libusb-1.0/libusb.h>  // Adjust path based on your system
// //#include"/usr/include/libusb-1.0/libusb.h"

// //#include "../../build/lynsyn-host-software/liblynsyn/lynsyn.h"
// //"build/lynsyn-host-software/liblynsyn/lynsyn.h"
// //#include "/home/ansorosa/Desktop/CODE_REPOSITORIO/ERL_Stage_1_Framework_17_De-master-ModuloSoCLynsynTesting_GPU/build/lynsyn-host-software/liblynsyn/lynsyn.h"




// extern "C" {
//     //#include "../Includes/lynsyn.h"
//     #include "../../build/lynsyn-host-software/liblynsyn/lynsyn.h"
//     #include "../../build/lynsyn-host-software/common/usbprotocol.h" // USB 
//    //#include "/home/ansorosa/Desktop/CODE_REPOSITORIO/ERL_Stage_1_Framework_15_De-master-ModuloSoCLynsynTesting_GPU/build/lynsyn-host-software/liblynsyn/lynsyn.h"
// }

// /**
//  * @class LynsynMonitorConcrete
//  * @brief Production-grade power monitor for Lynsyn hardware.
//  *
//  * Manages power monitoring with robust USB cleanup, thread safety, and error handling.
//  * Requires CAP_SYS_RAWIO permissions or root access for USB reset operations.
//  */
// class LynsynMonitorConcrete : public ILynsynMonitor {
// public:
//     LynsynMonitorConcrete(std::shared_ptr<ISystemMetricsAggregator> agg, ThreadManager& tm);
//     ~LynsynMonitorConcrete() override;

//     bool configure(const LynsynMonitorConfig& cfg) override;
//     bool initialize() override;
//     void startMonitoring() override;
//     void stop() override;
    

    

//     void setSampleCallback(std::function<void(const LynsynSample&)> cb) override {
//         std::lock_guard lock(callbackMutex_);
//         sampleCallback_ = std::move(cb);
//     }

//     void setErrorCallback(std::function<void(const std::string&)> cb) override {
//         std::lock_guard lock(callbackMutex_);
//         errorCallback_ = std::move(cb);
//     }


//    // RAII USB Guard
//     struct UsbGuard {
//         UsbGuard(LynsynMonitorConcrete* parent) : parent_(parent) {}
//         ~UsbGuard() {
//             parent_->stop();
//             lynsyn_release();
//             //if (int err = parent_->lynsyn_reset()) {
//             //    spdlog::error("[UsbGuard] lynsyn_reset failed: {}", err);
//             //}
//         }
//     private:
//         LynsynMonitorConcrete* parent_;
//     };

     

// private:
    
//     // Constants
//     static constexpr int MAX_INIT_ATTEMPTS = 5;
//     static constexpr int MAX_SAMPLE_RETRIES = 3;
//     static constexpr std::chrono::milliseconds INIT_RETRY_DELAY{2000};
//     static constexpr std::chrono::milliseconds SAMPLE_RETRY_DELAY{2000};
//     static constexpr double DEFAULT_SAMPLING_DURATION = 5.0;
//     static constexpr std::chrono::milliseconds SAMPLE_TIMEOUT{10000};
//    // mutable std::mutex mutex_;

 



//     // Core Methods
//     void monitoringThreadLoop();
//     bool initializeUsb();
//     int lynsyn_reset();

//     bool reinitializeLynsyn();  // Declaration only
//     void processSample(const LynsynSample& sample);
//     void reportError(const std::string& msg);
//     PowerStats convertLynsynSampleToPowerStats(const LynsynSample& sample);

//     // Data Members
//     LynsynMonitorConfig config_;
//     std::function<void(const LynsynSample&)> sampleCallback_;
//     std::function<void(const std::string&)> errorCallback_;
//     std::mutex callbackMutex_;
//     std::mutex fileMutex_;
//     std::atomic<bool> initialized_{false};
//     std::atomic<bool> running_{false};
//     std::atomic<bool> threadShouldExit_{false};
//     ThreadManager& threadManager_;
//     std::shared_ptr<ISystemMetricsAggregator> metricAggregator_;
//     std::ofstream outputFile_;

//     // Add private member to store the USB handle
//     libusb_device_handle* lynsynHandle_ = nullptr;


// };

// // =========================  IMPLEMEMNTAION ========================================


// LynsynMonitorConcrete::LynsynMonitorConcrete(std::shared_ptr<ISystemMetricsAggregator> agg, ThreadManager& tm)
//     : threadManager_(tm), metricAggregator_(std::move(agg)) {
//     spdlog::debug("[LynsynMonitorConcrete] Constructed");
// }

// LynsynMonitorConcrete::~LynsynMonitorConcrete() {
//     spdlog::debug("[LynsynMonitorConcrete] Destroying object.");
//     stop();
// }

// bool LynsynMonitorConcrete::configure(const LynsynMonitorConfig& cfg) {
//     try {
//         spdlog::debug("[LynsynMonitorConcrete] Entering configure.");
//         if (!cfg.validate()) {
//             reportError("Invalid configuration");
//             return false;
//         }
//         config_ = cfg;
//         if (config_.durationSec <= 0 || config_.durationSec > 10.0) {
//             config_.durationSec = DEFAULT_SAMPLING_DURATION;
//             spdlog::warn("[LynsynMonitorConcrete] Using default sampling duration: {}s", DEFAULT_SAMPLING_DURATION);
//         }
//         spdlog::info("[LynsynMonitorConcrete] Configuration applied successfully.");
//         return true;
//     } catch (const std::exception& e) {
//         reportError(fmt::format("Exception in configure: {}", e.what()));
//         return false;
//     }
// }
// //==============================================

// bool LynsynMonitorConcrete::initialize() {
//     try {
//         spdlog::debug("[LynsynMonitorConcrete] Entering initialize.");
//         if (initialized_) {
//             spdlog::warn("[LynsynMonitorConcrete] Already initialized");
//             return true;
//         }

//         if (access("/dev/bus/usb/001/002", F_OK) != 0) {
//             reportError("Lynsyn USB device /dev/bus/usb/001/002 not found");
//             return false;
//         }

//         for (int i = 0; i < MAX_INIT_ATTEMPTS; ++i) {
//             spdlog::info("[LynsynMonitorConcrete] Initialization attempt {}/{}", i + 1, MAX_INIT_ATTEMPTS);
//             {
//                 UsbGuard guard(this);
//                 spdlog::info("[LynsynMonitorConcrete] Attempting USB reset before initialization.");
//                 int reset_result = lynsyn_reset();
//                // int reset_result = LynsynWrapper::reset();
//                 if (reset_result != 0) {
//                     spdlog::warn("[LynsynMonitorConcrete] USB reset failed with code {}, proceeding with initialization.", reset_result);
//                 } else {
//                     spdlog::info("[LynsynMonitorConcrete] USB reset succeeded.");
//                 }

//                 if (lynsyn_init()) {
//                     initialized_ = true;
//                     spdlog::info("[LynsynMonitorConcrete] Lynsyn initialized");
//                     return true;
//                 } else {
//                     spdlog::warn("[LynsynMonitorConcrete] Lynsyn_init failed, attempt {}.", i + 1);
//                 }
//             }
//             std::this_thread::sleep_for(INIT_RETRY_DELAY);
//         }

//         reportError(fmt::format("Initialization failed after {} attempts", MAX_INIT_ATTEMPTS));
//         return false;
//     } catch (const std::exception& e) {
//         reportError(fmt::format("Exception in initialize: {}", e.what()));
//         return false;
//     }
// }


// //===============================================
// bool LynsynMonitorConcrete::reinitializeLynsyn() {
//     try {
//         spdlog::debug("[LynsynMonitorConcrete] Entering reinitializeLynsyn.");

//         // Check USB device presence using libusb
//         // libusb_context* ctx = nullptr;
//         // int ret = libusb_init(&ctx);
//         // if (ret != 0) {
//         //     reportError(fmt::format("Failed to initialize libusb: {}", libusb_error_name(ret)));
//         //     return false;
//         // }
//         // libusb_device** devs;
//         // ssize_t cnt = libusb_get_device_list(ctx, &devs);
//         // bool found = false;
//         // for (ssize_t i = 0; i < cnt; ++i) {
//         //     struct libusb_device_descriptor desc;
//         //     libusb_get_device_descriptor(devs[i], &desc);
//         //     if (desc.idVendor == 0x10c4 && desc.idProduct == 0x8c1e) {
//         //         found = true;
//         //         break;
//         //     }
//         // }
//         // libusb_free_device_list(devs, 1);
//         // libusb_exit(ctx);
//         // if (!found) {
//         //     reportError("Lynsyn USB device (VID:0x10c4, PID:0x8c1e) not found");
//         //     return false;
//         // }

//         for (int i = 0; i < MAX_INIT_ATTEMPTS; ++i) {
//             spdlog::info("[LynsynMonitorConcrete] Reinitialization attempt {}/{}", i + 1, MAX_INIT_ATTEMPTS);
//             {
//                 UsbGuard guard(this);
//                 spdlog::info("[LynsynMonitorConcrete] Attempting USB reset before reinitialization.");
                
//                 int reset_result = lynsyn_reset();
//                 //int reset_result = LynsynWrapper::reset();
//                 if (reset_result != 0) {
//                     spdlog::warn("[LynsynMonitorConcrete] USB reset failed with code {}.", reset_result);
//                 } else {
//                     spdlog::info("[LynsynMonitorConcrete] USB reset succeeded.");
//                 }

//                 if (lynsyn_init()) {
//                     bool sampling_started = false;
//                     if (config_.periodSampling) {
//                         lynsyn_startPeriodSampling(config_.durationSec, config_.coreMask);
//                         sampling_started = true;
//                         spdlog::warn("[LynsynMonitorConcrete] Failed to start periodic sampling.");
                        
//                     } else if (config_.startBreakpoint && config_.endBreakpoint) {
//                         lynsyn_startBpSampling(config_.startBreakpoint, config_.endBreakpoint, config_.coreMask);
//                         sampling_started = true;
//                         spdlog::warn("[LynsynMonitorConcrete] Failed to start breakpoint sampling.");
                        
//                     } else {
//                     lynsyn_startPeriodSampling(DEFAULT_SAMPLING_DURATION, config_.coreMask);
//                     sampling_started = true;
//                     spdlog::warn("[LynsynMonitorConcrete] Failed to start default periodic sampling.");
                     
//                     }
//                     if (sampling_started) {
//                         spdlog::info("[LynsynMonitorConcrete] Reinitialization and sampling started successfully");
//                         return true;
//                     }
//                     spdlog::warn("[LynsynMonitorConcrete] Reinitialization succeeded but sampling failed, retrying.");
//                 } else {
//                     spdlog::warn("[LynsynMonitorConcrete] lynsyn_init failed, attempt {}.", i + 1);
//                 }
//             }
//             std::this_thread::sleep_for(INIT_RETRY_DELAY);
//         }
//         reportError(fmt::format("Reinitialization failed after {} attempts", MAX_INIT_ATTEMPTS));
//         return false;
//     } catch (const std::exception& e) {
//         reportError(fmt::format("Exception in reinitializeLynsyn: {}", e.what()));
//         return false;
//     }
// }
// //===============================================

// // bool LynsynMonitorConcrete::reinitializeLynsyn() {
// //     try {
// //         spdlog::debug("[LynsynMonitorConcrete] Entering reinitializeLynsyn.");
// //         if (access("/dev/bus/usb/001/002", F_OK) != 0) {
// //             reportError("Lynsyn USB device /dev/bus/usb/001/002 not found");
// //             return false;
// //         }

// //         for (int i = 0; i < MAX_INIT_ATTEMPTS; ++i) {
// //             spdlog::info("[LynsynMonitorConcrete] Reinitialization attempt {}/{}", i + 1, MAX_INIT_ATTEMPTS);
// //             {
// //                 UsbGuard guard(this);
// //                 spdlog::info("[LynsynMonitorConcrete] Attempting USB reset before reinitialization.");
// //                 int reset_result = lynsyn_reset();
// //                 if (reset_result != 0) {
// //                     spdlog::warn("[LynsynMonitorConcrete] USB reset failed with code {}.", reset_result);
// //                 } else {
// //                     spdlog::info("[LynsynMonitorConcrete] USB reset succeeded.");
// //                 }

// //                 if (lynsyn_init()) {
// //                     if (config_.periodSampling) {
// //                         lynsyn_startPeriodSampling(config_.durationSec, config_.coreMask);
// //                     } else if (config_.startBreakpoint && config_.endBreakpoint) {
// //                         lynsyn_startBpSampling(config_.startBreakpoint, config_.endBreakpoint, config_.coreMask);
// //                     } else {
// //                         lynsyn_startPeriodSampling(DEFAULT_SAMPLING_DURATION, config_.coreMask);
// //                     }
// //                     spdlog::info("[LynsynMonitorConcrete] Reinitialization successful");
// //                     return true;
// //                 }
// //             }
// //             std::this_thread::sleep_for(INIT_RETRY_DELAY);
// //         }
// //         reportError(fmt::format("Reinitialization failed after {} attempts", MAX_INIT_ATTEMPTS));
// //         return false;
// //     } catch (const std::exception& e) {
// //         reportError(fmt::format("Exception in reinitializeLynsyn: {}", e.what()));
// //         return false;
// //     }
// // }



// void LynsynMonitorConcrete::startMonitoring() {
//     try {
//         spdlog::debug("[LynsynMonitorConcrete] Entering startMonitoring.");
//         if (!initialized_) {
//             reportError("Cannot start monitoring: Not initialized");
//             return;
//         }
//         if (running_) {
//             reportError("Monitoring already running");
//             return;
//         }
//         //std::lock_guard<std::mutex> lock(mutex_);

//         // Open CSV file if specified
//         if (!config_.outputCSV.empty()) {
//             std::lock_guard lock(fileMutex_);
//             outputFile_.open(config_.outputCSV, std::ios::out | std::ios::trunc);
//             if (!outputFile_.is_open()) {
//                 reportError(fmt::format("Failed to open CSV file: {}", config_.outputCSV));
//             } else {
//                 outputFile_ << "Time,Core0_PC,Core1_PC,Core2_PC,Core3_PC,"
//                             << "Current0,Current1,Current2,Voltage0,Voltage1,Voltage2\n";
//                 outputFile_ << std::fixed << std::setprecision(6);
//                 spdlog::info("[LynsynMonitorConcrete] CSV file opened: {}.", config_.outputCSV);
//             }
//         }
//         // Start sampling with USB guard
//         bool samplingStarted = false;

//         {
//             UsbGuard guard(this);
//             if (config_.periodSampling) {
//                 lynsyn_startPeriodSampling(config_.durationSec, config_.coreMask);
//                 samplingStarted = true;
                
//             } else if (config_.startBreakpoint != 0 && config_.endBreakpoint != 0) {
//                 lynsyn_startBpSampling(config_.startBreakpoint, 
//                                            config_.endBreakpoint, 
//                                            config_.coreMask);
//                     samplingStarted = true;
                
//             } else {
//                 spdlog::warn("[LynsynMonitorConcrete] Invalid sampling mode, using periodic sampling");
//                 lynsyn_startPeriodSampling(DEFAULT_SAMPLING_DURATION, config_.coreMask);
//                 samplingStarted = true;
//             }
//         }
//         // Proceed only if sampling started successfully
//         if (!samplingStarted) {
//             spdlog::error("[LynsynMonitorConcrete] Sampling could not be started");
//             return;
//         }

//         // Launch monitoring thread
//         threadShouldExit_ = false;
//         threadManager_.addThread(Component::Lynsyn, std::thread(&LynsynMonitorConcrete::monitoringThreadLoop, this));
//         running_ = true;
//         spdlog::info("[LynsynMonitorConcrete] Monitoring started");
//     } catch (const std::exception& e) {
//         reportError(fmt::format("Exception in startMonitoring: {}", e.what()));
//     }
// }

// // void LynsynMonitorConcrete::stop() {
// //     try {
// //         spdlog::debug("[LynsynMonitorConcrete] Entering stop.");
// //         threadShouldExit_ = true;
// //         if (running_) {
// //             threadManager_.joinThreadsFor(Component::Lynsyn);
// //             {
// //                 UsbGuard guard(this);
// //                 lynsyn_release();
// //             }
// //             initialized_ = running_ = false;
// //             spdlog::info("[LynsynMonitorConcrete] Monitoring stopped and USB released.");
// //         } else {
// //                 lynsyn_release();
// //      }
// //         std::lock_guard lock(fileMutex_);
// //         if (outputFile_.is_open()) {
// //             outputFile_.close();
// //             spdlog::info("[LynsynMonitorConcrete] CSV file closed.");
// //         }
// //     } catch (const std::exception& e) {
// //         reportError(fmt::format("Exception in stop: {}", e.what()));
// //         lynsyn_release();
// //     }
// // }

// //=======================================================================
// void LynsynMonitorConcrete::stop() {
//     try {
//         spdlog::debug("[LynsynMonitorConcrete] Entering stop.");
//         threadShouldExit_ = true;
//         if (running_) {
//             threadManager_.joinThreadsFor(Component::Lynsyn);
//             lynsyn_release();
//             initialized_ = running_ = false;
//             spdlog::info("[LynsynMonitorConcrete] Monitoring stopped and USB released.");
//         }
//         std::lock_guard lock(fileMutex_);
//         if (outputFile_.is_open()) {
//             outputFile_.close();
//             spdlog::info("[LynsynMonitorConcrete] CSV file closed.");
//         }
//     } catch (const std::exception& e) {
//         reportError(fmt::format("Exception in stop: {}", e.what()));
//     }
// }
// //======================================================================

// void LynsynMonitorConcrete::monitoringThreadLoop() {
//     try {
//         size_t sampleCount = 0;
//         int failures = 0;

//         spdlog::info("[LynsynMonitorConcrete] Monitoring thread started");

//         while (!threadShouldExit_) {
//             LynsynSample sample;
//             auto start = std::chrono::steady_clock::now();
//             bool sampleRead = false;

//             while (std::chrono::steady_clock::now() - start < SAMPLE_TIMEOUT) {
//                 if (lynsyn_getNextSample(&sample) == 0) { // Assuming 0 indicates success
//                     sampleRead = true;
//                     break;
//                 }
//                 std::this_thread::sleep_for(std::chrono::milliseconds(100));
//             }

//             if (!sampleRead) {
//                 if (++failures >= MAX_SAMPLE_RETRIES) {
//                     reportError(fmt::format("Max sample read retries ({}) reached", MAX_SAMPLE_RETRIES));
//                     break;
//                 }
//                 auto delay = SAMPLE_RETRY_DELAY * (1 << failures);
//                 spdlog::warn("[LynsynMonitorConcrete] Sample read failed, retrying in {}ms", delay.count());
//                 std::this_thread::sleep_for(delay);
//                 if (failures > 1 && !reinitializeLynsyn()) {
//                     continue;
//                 }
//                 continue;
//             }

//             failures = 0;

//             if (sample.flags & SAMPLE_FLAG_HALTED) {
//                 spdlog::info("[LynsynMonitorConcrete] Sampling halted");
//                 if (config_.periodSampling) {
//                     if (!reinitializeLynsyn()) {
//                         reportError("Failed to restart periodic sampling");
//                         continue;
//                     }
//                     continue;
//                 }
//                 break;
//             }

//             threadManager_.submitTask([this, sample]() { processSample(sample); });
//             spdlog::trace("[LynsynMonitorConcrete] Dispatched sample {}", ++sampleCount);
//         }

//         spdlog::info("[LynsynMonitorConcrete] Monitoring thread exiting");
//         {
//             UsbGuard guard(this);
//         }
//     } catch (const std::exception& e) {
//         reportError(fmt::format("Exception in monitoringThreadLoop: {}", e.what()));
//     }
// }

// // bool LynsynMonitorConcrete::reinitializeLynsyn() {
// //     try {
// //         spdlog::debug("[LynsynMonitorConcrete] Entering reinitializeLynsyn.");
// //         //std::lock_guard<std::mutex> lock(mutex_);
// //         for (int i = 0; i < MAX_INIT_ATTEMPTS; ++i) {
// //             spdlog::info("[LynsynMonitorConcrete] Reinitialization attempt {}/{}", i + 1, MAX_INIT_ATTEMPTS);
// //             {
// //                 UsbGuard guard(this);
// //                 if (lynsyn_init() == true) {   // Assuming true indicates success
// //                     if (config_.periodSampling) {
// //                         lynsyn_startPeriodSampling(config_.durationSec, config_.coreMask);
// //                         spdlog::warn("[LynsynMonitorConcrete] Failed to restart periodic sampling.");
// //                         continue;
                        
// //                     } else if (config_.startBreakpoint && config_.endBreakpoint) {
// //                         lynsyn_startBpSampling(config_.startBreakpoint, config_.endBreakpoint, config_.coreMask);
// //                             spdlog::warn("[LynsynMonitorConcrete] Failed to restart breakpoint sampling.");
// //                             continue;
                        
// //                     } else {
// //                         lynsyn_startPeriodSampling(DEFAULT_SAMPLING_DURATION, config_.coreMask);
// //                             spdlog::warn("[LynsynMonitorConcrete] Failed to start default periodic sampling.");
// //                             continue;
                        
// //                     }
// //                     spdlog::info("[LynsynMonitorConcrete] Reinitialization successful");
// //                     return true;
// //                 }
// //             }
// //             std::this_thread::sleep_for(INIT_RETRY_DELAY);
// //         }
// //         reportError(fmt::format("Reinitialization failed after {} attempts", MAX_INIT_ATTEMPTS));
// //         return false;
// //     } catch (const std::exception& e) {
// //         reportError(fmt::format("Exception in reinitializeLynsyn: {}", e.what()));
// //         return false;
// //     }
// // }

// void LynsynMonitorConcrete::processSample(const LynsynSample& sample) {
//     try {
//         PowerStats stats = convertLynsynSampleToPowerStats(sample);
//         {
//             std::lock_guard lock(callbackMutex_);
//             if (metricAggregator_) {
//                 metricAggregator_->pushMetrics(stats.timestamp, [&stats](SystemMetricsSnapshot& snap) {
//                     snap.powerStats = stats;
//                 });
//             }
//             if (sampleCallback_) {
//                 sampleCallback_(sample);
//             }
//         }
//         std::lock_guard lock(fileMutex_);
//         if (outputFile_.is_open()) {
//             double seconds = lynsyn_cyclesToSeconds(sample.time);
//             outputFile_ << fmt::format("{}", seconds);
//             for (int i = 0; i < LYNSYN_MAX_CORES; ++i) {
//                 outputFile_ << fmt::format(",{}", sample.pc[i]);
//             }
//             for (int i = 0; i < LYNSYN_MAX_SENSORS; ++i) {
//                 outputFile_ << fmt::format(",{},{}", sample.current[i], sample.voltage[i]);
//             }
//             outputFile_ << "\n";
//             outputFile_.flush();
//             spdlog::debug("[LynsynMonitorConcrete] Sample written to CSV.");
//         }
//     } catch (const std::exception& e) {
//         reportError(fmt::format("Exception in processSample: {}", e.what()));
//     }
// }

// PowerStats LynsynMonitorConcrete::convertLynsynSampleToPowerStats(const LynsynSample& sample) {
//     try {
//         PowerStats stats;
//         stats.timestamp = std::chrono::system_clock::now();
//         for (int i = 0; i < LYNSYN_MAX_SENSORS; ++i) {
//             stats.currents.push_back(static_cast<double>(sample.current[i]));
//             stats.voltages.push_back(static_cast<double>(sample.voltage[i]));
//         }
//         return stats;
//     } catch (const std::exception& e) {
//         reportError(fmt::format("Exception in convertLynsynSampleToPowerStats: {}", e.what()));
//         return PowerStats(); // Return default stats on failure
//     }
// }

// void LynsynMonitorConcrete::reportError(const std::string& msg) {
//     try {
//         std::lock_guard lock(callbackMutex_);
//         if (errorCallback_) {
//             errorCallback_(msg);
//         } else {
//             spdlog::error("[LynsynMonitorConcrete] {}", msg);
//         }
//     } catch (const std::exception& e) {
//         spdlog::critical("[LynsynMonitorConcrete] Failed to report error '{}': {}", msg, e.what());
//     }
// }


// // int LynsynMonitorConcrete::lynsyn_reset() {
// //     try {
// //         spdlog::info("[LynsynMonitorConcrete] Attempting USB reset.");
// //         int result = lynsyn_reset(); // Call global lynsyn_reset from lynsyn.c
// //         if (result == 0) {
// //             spdlog::info("[LynsynMonitorConcrete] USB reset succeeded.");
// //         } else {
// //             spdlog::error("[LynsynMonitorConcrete] USB reset failed with error code: {}.", result);
// //         }
// //         return result;
// //     } catch (const std::exception& e) {
// //         spdlog::error("[LynsynMonitorConcrete] Exception during lynsyn_reset: {}", e.what());
// //         return -1;
// //     }
// // }

// // int LynsynMonitorConcrete::lynsyn_reset() {
// //     if (lynsynHandle) {
// //         spdlog::info("[LynsynMonitorConcrete] Attempting USB reset.");
// //         int result = libusb_reset_device(lynsynHandle);
// //         if (result == 0) {
// //             spdlog::info("[LynsynMonitorConcrete] USB reset succeeded.");
// //         } else {
// //             spdlog::error("[LynsynMonitorConcrete] USB reset failed with error code: {}.", result);
// //         }
// //         return result;
// //     }
// //     spdlog::warn("[LynsynMonitorConcrete] No lynsynHandle available for reset.");
// //     return -1;
// // }


// // Add private member to store the USB handle
// //libusb_device_handle* lynsynHandle_ = nullptr;

// bool LynsynMonitorConcrete::initializeUsb() {
//     libusb_context* ctx = nullptr;
//     int ret = libusb_init(&ctx);
//     if (ret != LIBUSB_SUCCESS) {
//         reportError(fmt::format("libusb_init failed: {}", libusb_error_name(ret)));
//         return false;
//     }

//     // Find Lynsyn device (VID:0x10c4, PID:0x8c1e)
//     libusb_device** devs;
//     ssize_t cnt = libusb_get_device_list(ctx, &devs);
//     for (ssize_t i = 0; i < cnt; i++) {
//         libusb_device_descriptor desc;
//         libusb_get_device_descriptor(devs[i], &desc);
        
//         if (desc.idVendor == 0x10c4 && desc.idProduct == 0x8c1e) {
//             ret = libusb_open(devs[i], &lynsynHandle_);
//             if (ret != LIBUSB_SUCCESS) {
//                 reportError(fmt::format("libusb_open failed: {}", libusb_error_name(ret)));
//                 continue;
//             }
            
//             // Claim interface 0
//             ret = libusb_claim_interface(lynsynHandle_, 0);
//             if (ret != LIBUSB_SUCCESS) {
//                 reportError(fmt::format("libusb_claim_interface failed: {}", libusb_error_name(ret)));
//                 libusb_close(lynsynHandle_);
//                 lynsynHandle_ = nullptr;
//                 continue;
//             }
            
//             spdlog::info("Lynsyn USB device opened successfully");
//             break;
//         }
//     }
    
//     libusb_free_device_list(devs, 1);
//     return (lynsynHandle_ != nullptr);
// }

// int LynsynMonitorConcrete::lynsyn_reset() {
//     if (!lynsynHandle_) {
//         if (!initializeUsb()) return -1;
//     }
    
//     int result = libusb_reset_device(lynsynHandle_);
//     if (result == LIBUSB_SUCCESS) {
//         spdlog::info("USB reset succeeded");
//     } else {
//         spdlog::error("USB reset failed: {}", libusb_error_name(result));
//     }
//     return result;
// }

// #endif // LYSYN_MONITOR_CONCRETE_H


//==================================================================================
// //========================================  SOLUTION 03 ===================================
// // LynsynMonitorConcrete.h
// #ifndef LYSYN_MONITOR_CONCRETE_H
// #define LYSYN_MONITOR_CONCRETE_H

// #include "../Interfaces/ILynsynMonitor.h"
// #include "../SharedStructures/ThreadManager.h"
// #include "../Interfaces/ISystemMetricsAggregator.h"
// #include "../SharedStructures/allModulesStatcs.h"
// #include "../SharedStructures/LynsynMonitorConfig.h"

// #include <thread>
// #include <functional>
// #include <memory>
// #include <atomic>
// #include <chrono>
// #include <mutex>
// #include <string>
// #include <vector>
// #include <fstream>
// #include <spdlog/spdlog.h>
// #include <fmt/format.h>
// #include <iomanip>
// #include <libusb-1.0/libusb.h>

// extern "C" {
//     #include "../../build/lynsyn-host-software/liblynsyn/lynsyn.h"
//     #include "../../build/lynsyn-host-software/common/usbprotocol.h"
// }

// /**
//  * @class LynsynMonitorConcrete
//  * @brief Production-grade power monitor for Lynsyn hardware.
//  *
//  * Manages power monitoring with robust USB cleanup, thread safety, and error handling.
//  * Requires CAP_SYS_RAWIO permissions or root access for USB reset operations.
//  */
// class LynsynMonitorConcrete : public ILynsynMonitor {
// public:
//     LynsynMonitorConcrete(std::shared_ptr<ISystemMetricsAggregator> agg, ThreadManager& tm);
//     ~LynsynMonitorConcrete() override;

//     bool configure(const LynsynMonitorConfig& cfg) override;
//     bool initialize() override;
//     void startMonitoring() override;
//     void stop() override;

    
//     void setSampleCallback(std::function<void(const LynsynSample&)> cb) override {
//         std::lock_guard lock(callbackMutex_);
//         sampleCallback_ = std::move(cb);
//     }

//     void setErrorCallback(std::function<void(const std::string&)> cb) override {
//         std::lock_guard lock(callbackMutex_);
//         errorCallback_ = std::move(cb);
//     }

//     // RAII USB Guard
//     struct UsbGuard {
//         UsbGuard(LynsynMonitorConcrete* parent) : parent_(parent) {}
//         ~UsbGuard() {
//             parent_->stop();
//             lynsyn_release();
//             if (int err = parent_->lynsyn_reset()) {
//                 spdlog::error("[UsbGuard] lynsyn_reset failed: {}", err);
//             }
//         }
//     private:
//         LynsynMonitorConcrete* parent_;
//     };

// private:
//     // Constants
//     static constexpr int MAX_INIT_ATTEMPTS = 5;
//     static constexpr int MAX_SAMPLE_RETRIES = 3;
//     static constexpr std::chrono::milliseconds INIT_RETRY_DELAY{2000};
//     static constexpr std::chrono::milliseconds SAMPLE_RETRY_DELAY{2000};
//     static constexpr double DEFAULT_SAMPLING_DURATION = 5.0;
//     static constexpr std::chrono::milliseconds SAMPLE_TIMEOUT{10000};
//     static constexpr uint16_t LYSYN_VID = 0x10c4; // Vendor ID
//     static constexpr uint16_t LYSYN_PID = 0x8c1e; // Product ID
//     static constexpr int MAX_RESET_RETRIES = 3;

//     // Core Methods
//     bool initializeUsb();
//     int lynsyn_reset();
//     bool reinitializeLynsyn();
//     void monitoringThreadLoop();
//     void processSample(const LynsynSample& sample);
//     void reportError(const std::string& msg);
//     PowerStats convertLynsynSampleToPowerStats(const LynsynSample& sample);

//     // Data Members
//     LynsynMonitorConfig config_;
//     std::function<void(const LynsynSample&)> sampleCallback_;
//     std::function<void(const std::string&)> errorCallback_;
//     std::mutex callbackMutex_;
//     std::mutex fileMutex_;
//     std::atomic<bool> initialized_{false};
//     std::atomic<bool> running_{false};
//     std::atomic<bool> threadShouldExit_{false};
//     ThreadManager& threadManager_;
//     std::shared_ptr<ISystemMetricsAggregator> metricAggregator_;
//     std::ofstream outputFile_;
//     libusb_context* usbContext_ = nullptr;
//     libusb_device_handle* lynsynHandle_ = nullptr;
// };

// //=======================================================================================================
// // Implementation
// LynsynMonitorConcrete::LynsynMonitorConcrete(std::shared_ptr<ISystemMetricsAggregator> agg, ThreadManager& tm)
//     : threadManager_(tm), metricAggregator_(std::move(agg)) {
//     if (libusb_init(&usbContext_) != LIBUSB_SUCCESS) {
//         spdlog::error("[LynsynMonitorConcrete] Failed to initialize libusb context");
//         usbContext_ = nullptr;
//     } else {
//         spdlog::debug("[LynsynMonitorConcrete] libusb context initialized");
//     }
//     spdlog::debug("[LynsynMonitorConcrete] Constructed");
// }

// LynsynMonitorConcrete::~LynsynMonitorConcrete() {
//     spdlog::debug("[LynsynMonitorConcrete] Destroying object.");
//     stop();
//     if (lynsynHandle_) {
//         libusb_release_interface(lynsynHandle_, 0);
//         libusb_close(lynsynHandle_);
//         lynsynHandle_ = nullptr;
//     }
//     if (usbContext_) {
//         libusb_exit(usbContext_);
//         usbContext_ = nullptr;
//     }
// }

// bool LynsynMonitorConcrete::configure(const LynsynMonitorConfig& cfg) {
//     try {
//         spdlog::debug("[LynsynMonitorConcrete] Entering configure.");
//         if (!cfg.validate()) {
//             reportError("Invalid configuration");
//             return false;
//         }
//         config_ = cfg;
//         if (config_.durationSec <= 0 || config_.durationSec > 10.0) {
//             config_.durationSec = DEFAULT_SAMPLING_DURATION;
//             spdlog::warn("[LynsynMonitorConcrete] Using default sampling duration: {}s", DEFAULT_SAMPLING_DURATION);
//         }
//         spdlog::info("[LynsynMonitorConcrete] Configuration applied successfully.");
//         return true;
//     } catch (const std::exception& e) {
//         reportError(fmt::format("Exception in configure: {}", e.what()));
//         return false;
//     }
// }

// bool LynsynMonitorConcrete::initialize() {
//     try {
//         spdlog::debug("[LynsynMonitorConcrete] Entering initialize.");
//         if (initialized_) {
//             spdlog::warn("[LynsynMonitorConcrete] Already initialized");
//             return true;
//         }

//         if (!usbContext_ || !initializeUsb()) {
//             reportError("Failed to initialize USB");
//             return false;
//         }

//         for (int i = 0; i < MAX_INIT_ATTEMPTS; ++i) {
//             spdlog::info("[LynsynMonitorConcrete] Initialization attempt {}/{}", i + 1, MAX_INIT_ATTEMPTS);
//             {
//                 UsbGuard guard(this);
//                 spdlog::info("[LynsynMonitorConcrete] Attempting USB reset before initialization.");
//                 int reset_result = lynsyn_reset();
//                 if (reset_result != 0) {
//                     spdlog::warn("[LynsynMonitorConcrete] USB reset failed with code {}, proceeding with initialization.", reset_result);
//                 } else {
//                     spdlog::info("[LynsynMonitorConcrete] USB reset succeeded.");
//                 }

//                 if (lynsyn_init()) {
//                     initialized_ = true;
//                     spdlog::info("[LynsynMonitorConcrete] Lynsyn initialized");
//                     return true;
//                 } else {
//                     spdlog::warn("[LynsynMonitorConcrete] lynsyn_init failed, attempt {}.", i + 1);
//                 }
//             }
//             std::this_thread::sleep_for(INIT_RETRY_DELAY);
//         }

//         reportError(fmt::format("Initialization failed after {} attempts", MAX_INIT_ATTEMPTS));
//         return false;
//     } catch (const std::exception& e) {
//         reportError(fmt::format("Exception in initialize: {}", e.what()));
//         return false;
//     }
// }

// bool LynsynMonitorConcrete::initializeUsb() {
//     if (!usbContext_) {
//         reportError("libusb context not initialized");
//         return false;
//     }

//     libusb_device** devs;
//     ssize_t cnt = libusb_get_device_list(usbContext_, &devs);
//     if (cnt < 0) {
//         reportError(fmt::format("libusb_get_device_list failed: {}", libusb_error_name(cnt)));
//         return false;
//     }

//     for (ssize_t i = 0; i < cnt; i++) {
//         libusb_device_descriptor desc;
//         if (libusb_get_device_descriptor(devs[i], &desc) == 0) {
//             if (desc.idVendor == LYSYN_VID && desc.idProduct == LYSYN_PID) {
//                 int ret = libusb_open(devs[i], &lynsynHandle_);
//                 if (ret != LIBUSB_SUCCESS) {
//                     reportError(fmt::format("libusb_open failed: {}", libusb_error_name(ret)));
//                     continue;
//                 }

//                 ret = libusb_claim_interface(lynsynHandle_, 0);
//                 if (ret != LIBUSB_SUCCESS) {
//                     reportError(fmt::format("libusb_claim_interface failed: {}", libusb_error_name(ret)));
//                     libusb_close(lynsynHandle_);
//                     lynsynHandle_ = nullptr;
//                     continue;
//                 }

//                 spdlog::info("Lynsyn USB device opened successfully");
//                 break;
//             }
//         }
//     }

//     libusb_free_device_list(devs, 1);
//     return (lynsynHandle_ != nullptr);
// }

// bool LynsynMonitorConcrete::reinitializeLynsyn() {
//     try {
//         spdlog::debug("[LynsynMonitorConcrete] Entering reinitializeLynsyn.");

//         if (!usbContext_ || !initializeUsb()) {
//             reportError("Failed to reinitialize USB");
//             return false;
//         }

//         for (int i = 0; i < MAX_INIT_ATTEMPTS; ++i) {
//             spdlog::info("[LynsynMonitorConcrete] Reinitialization attempt {}/{}", i + 1, MAX_INIT_ATTEMPTS);
//             {
//                 UsbGuard guard(this);
//                 spdlog::info("[LynsynMonitorConcrete] Attempting USB reset before reinitialization.");
//                 int reset_result = lynsyn_reset();
//                 if (reset_result != 0) {
//                     spdlog::warn("[LynsynMonitorConcrete] USB reset failed with code {}.", reset_result);
//                 } else {
//                     spdlog::info("[LynsynMonitorConcrete] USB reset succeeded.");
//                 }

//                 if (lynsyn_init()) {
//                     bool sampling_started = false;
//                     if (config_.periodSampling) {
//                         lynsyn_startPeriodSampling(config_.durationSec, config_.coreMask);
//                         sampling_started = true;
//                     } else if (config_.startBreakpoint && config_.endBreakpoint) {
//                         lynsyn_startBpSampling(config_.startBreakpoint, config_.endBreakpoint, config_.coreMask);
//                         sampling_started = true;
//                     } else {
//                         lynsyn_startPeriodSampling(DEFAULT_SAMPLING_DURATION, config_.coreMask);
//                         sampling_started = true;
//                     }
//                     if (sampling_started) {
//                         spdlog::info("[LynsynMonitorConcrete] Reinitialization and sampling started successfully");
//                         return true;
//                     }
//                     spdlog::warn("[LynsynMonitorConcrete] Reinitialization succeeded but sampling failed, retrying.");
//                 } else {
//                     spdlog::warn("[LynsynMonitorConcrete] lynsyn_init failed, attempt {}.", i + 1);
//                 }
//             }
//             std::this_thread::sleep_for(INIT_RETRY_DELAY);
//         }
//         reportError(fmt::format("Reinitialization failed after {} attempts", MAX_INIT_ATTEMPTS));
//         return false;
//     } catch (const std::exception& e) {
//         reportError(fmt::format("Exception in reinitializeLynsyn: {}", e.what()));
//         return false;
//     }
// }

// int LynsynMonitorConcrete::lynsyn_reset() {
//     int retries = 0;
//     while (retries < MAX_RESET_RETRIES) {
//         if (!lynsynHandle_) {
//             if (!initializeUsb()) {
//                 reportError("Failed to initialize USB for reset");
//                 return -1;
//             }
//         }

//         int result = libusb_reset_device(lynsynHandle_);
//         if (result == LIBUSB_SUCCESS) {
//             spdlog::info("USB reset succeeded");
//             return result;
//         } else {
//             spdlog::error("USB reset failed: {}, retry {}/{}", libusb_error_name(result), retries + 1, MAX_RESET_RETRIES);
//             libusb_release_interface(lynsynHandle_, 0);
//             libusb_close(lynsynHandle_);
//             lynsynHandle_ = nullptr;
//             retries++;
//             if (retries < MAX_RESET_RETRIES) {
//                 std::this_thread::sleep_for(INIT_RETRY_DELAY);
//                 continue;
//             }
//         }
//     }
//     return -1;
// }

// void LynsynMonitorConcrete::startMonitoring() {
//     try {
//         spdlog::debug("[LynsynMonitorConcrete] Entering startMonitoring.");
//         if (!initialized_) {
//             reportError("Cannot start monitoring: Not initialized");
//             return;
//         }
//         if (running_) {
//             reportError("Monitoring already running");
//             return;
//         }

//         // Open CSV file if specified
//         if (!config_.outputCSV.empty()) {
//             std::lock_guard lock(fileMutex_);
//             outputFile_.open(config_.outputCSV, std::ios::out | std::ios::trunc);
//             if (!outputFile_.is_open()) {
//                 reportError(fmt::format("Failed to open CSV file: {}", config_.outputCSV));
//             } else {
//                 outputFile_ << "Time,Core0_PC,Core1_PC,Core2_PC,Core3_PC,"
//                             << "Current0,Current1,Current2,Voltage0,Voltage1,Voltage2\n";
//                 outputFile_ << std::fixed << std::setprecision(6);
//                 spdlog::info("[LynsynMonitorConcrete] CSV file opened: {}.", config_.outputCSV);
//             }
//         }

//         // Start sampling with USB guard
//         bool samplingStarted = false;
//         {
//             UsbGuard guard(this);
//             if (config_.periodSampling) {
//                 lynsyn_startPeriodSampling(config_.durationSec, config_.coreMask);
//                 samplingStarted = true;
//             } else if (config_.startBreakpoint != 0 && config_.endBreakpoint != 0) {
//                 lynsyn_startBpSampling(config_.startBreakpoint, config_.endBreakpoint, config_.coreMask);
//                 samplingStarted = true;
//             } else {
//                 spdlog::warn("[LynsynMonitorConcrete] Invalid sampling mode, using periodic sampling");
//                 lynsyn_startPeriodSampling(DEFAULT_SAMPLING_DURATION, config_.coreMask);
//                 samplingStarted = true;
//             }
//         }
//         if (!samplingStarted) {
//             spdlog::error("[LynsynMonitorConcrete] Sampling could not be started");
//             return;
//         }

//         // Launch monitoring thread
//         threadShouldExit_ = false;
//         threadManager_.addThread(Component::Lynsyn, std::thread(&LynsynMonitorConcrete::monitoringThreadLoop, this));
//         running_ = true;
//         spdlog::info("[LynsynMonitorConcrete] Monitoring started");
//     } catch (const std::exception& e) {
//         reportError(fmt::format("Exception in startMonitoring: {}", e.what()));
//     }
// }

// void LynsynMonitorConcrete::stop() {
//     try {
//         spdlog::debug("[LynsynMonitorConcrete] Entering stop.");
//         threadShouldExit_ = true;
//         if (running_) {
//             threadManager_.joinThreadsFor(Component::Lynsyn);
//             lynsyn_release();
//             initialized_ = running_ = false;
//             spdlog::info("[LynsynMonitorConcrete] Monitoring stopped and USB released.");
//         }
//         std::lock_guard lock(fileMutex_);
//         if (outputFile_.is_open()) {
//             outputFile_.close();
//             spdlog::info("[LynsynMonitorConcrete] CSV file closed.");
//         }
//     } catch (const std::exception& e) {
//         reportError(fmt::format("Exception in stop: {}", e.what()));
//     }
// }

// void LynsynMonitorConcrete::monitoringThreadLoop() {
//     try {
//         size_t sampleCount = 0;
//         int failures = 0;

//         spdlog::info("[LynsynMonitorConcrete] Monitoring thread started");

//         while (!threadShouldExit_) {
//             LynsynSample sample;
//             auto start = std::chrono::steady_clock::now();
//             bool sampleRead = false;

//             while (std::chrono::steady_clock::now() - start < SAMPLE_TIMEOUT) {
//                 if (lynsyn_getNextSample(&sample) == 0) { // Assuming 0 indicates success
//                     sampleRead = true;
//                     break;
//                 }
//                 std::this_thread::sleep_for(std::chrono::milliseconds(100));
//             }

//             if (!sampleRead) {
//                 if (++failures >= MAX_SAMPLE_RETRIES) {
//                     reportError(fmt::format("Max sample read retries ({}) reached", MAX_SAMPLE_RETRIES));
//                     break;
//                 }
//                 auto delay = SAMPLE_RETRY_DELAY * (1 << failures);
//                 spdlog::warn("[LynsynMonitorConcrete] Sample read failed, retrying in {}ms", delay.count());
//                 std::this_thread::sleep_for(delay);
//                 if (failures > 1 && !reinitializeLynsyn()) {
//                     continue;
//                 }
//                 continue;
//             }

//             failures = 0;

//             if (sample.flags & SAMPLE_FLAG_HALTED) {
//                 spdlog::info("[LynsynMonitorConcrete] Sampling halted");
//                 if (config_.periodSampling) {
//                     if (!reinitializeLynsyn()) {
//                         reportError("Failed to restart periodic sampling");
//                         continue;
//                     }
//                     continue;
//                 }
//                 break;
//             }

//             threadManager_.submitTask([this, sample]() { processSample(sample); });
//             spdlog::trace("[LynsynMonitorConcrete] Dispatched sample {}", ++sampleCount);
//         }

//         spdlog::info("[LynsynMonitorConcrete] Monitoring thread exiting");
//         {
//             UsbGuard guard(this);
//         }
//     } catch (const std::exception& e) {
//         reportError(fmt::format("Exception in monitoringThreadLoop: {}", e.what()));
//     }
// }

// void LynsynMonitorConcrete::processSample(const LynsynSample& sample) {
//     try {
//         PowerStats stats = convertLynsynSampleToPowerStats(sample);
//         {
//             std::lock_guard lock(callbackMutex_);
//             if (metricAggregator_) {
//                 metricAggregator_->pushMetrics(stats.timestamp, [&stats](SystemMetricsSnapshot& snap) {
//                     snap.powerStats = stats;
//                 });
//             }
//             if (sampleCallback_) {
//                 sampleCallback_(sample);
//             }
//         }
//         std::lock_guard lock(fileMutex_);
//         if (outputFile_.is_open()) {
//             double seconds = lynsyn_cyclesToSeconds(sample.time);
//             outputFile_ << fmt::format("{}", seconds);
//             for (int i = 0; i < LYNSYN_MAX_CORES; ++i) {
//                 outputFile_ << fmt::format(",{}", sample.pc[i]);
//             }
//             for (int i = 0; i < lynsyn_numSensors(); ++i) {
//                 outputFile_ << fmt::format(",{},{}", sample.current[i], sample.voltage[i]);
//             }
//             outputFile_ << "\n";
//             outputFile_.flush();
//             spdlog::debug("[LynsynMonitorConcrete] Sample written to CSV.");
//         }
//     } catch (const std::exception& e) {
//         reportError(fmt::format("Exception in processSample: {}", e.what()));
//     }
// }

// PowerStats LynsynMonitorConcrete::convertLynsynSampleToPowerStats(const LynsynSample& sample) {
//     try {
//         PowerStats stats;
//         stats.timestamp = std::chrono::system_clock::now();
//         for (int i = 0; i < lynsyn_numSensors(); ++i) {
//             stats.currents.push_back(static_cast<double>(sample.current[i]));
//             stats.voltages.push_back(static_cast<double>(sample.voltage[i]));
//         }
//         return stats;
//     } catch (const std::exception& e) {
//         reportError(fmt::format("Exception in convertLynsynSampleToPowerStats: {}", e.what()));
//         return PowerStats(); // Return default stats on failure
//     }
// }

// void LynsynMonitorConcrete::reportError(const std::string& msg) {
//     try {
//         std::lock_guard lock(callbackMutex_);
//         if (errorCallback_) {
//             errorCallback_(msg);
//         } else {
//             spdlog::error("[LynsynMonitorConcrete] {}", msg);
//         }
//     } catch (const std::exception& e) {
//         spdlog::critical("[LynsynMonitorConcrete] Failed to report error '{}': {}", msg, e.what());
//     }
// }

// #endif // LYSYN_MONITOR_CONCRETE_H
// //=======================================



//========================================  SOLUTION 04 ===================================

// LynsynMonitorConcrete.h
#pragma once

// Set the active level to debug before including spdlog
#define SPDLOG_ACTIVE_LEVEL SPDLOG_LEVEL_DEBUG

#include "../Interfaces/ILynsynMonitor.h"
#include "../SharedStructures/ThreadManager.h"
#include "../Interfaces/ISystemMetricsAggregator.h"
#include "../SharedStructures/allModulesStatcs.h"
#include "../SharedStructures/LynsynMonitorConfig.h"

#include <thread>
#include <functional>
#include <memory>
#include <atomic>
#include <chrono>
#include <mutex>
#include <string>
#include <vector>
#include <fstream>
#include <spdlog/spdlog.h>
#include <fmt/format.h>
#include <iomanip>

// NEW:
#include <sys/file.h>   // NEW
#include <fcntl.h>      // NEW

extern "C" {
    #include "../../build/lynsyn-host-software/liblynsyn/lynsyn.h"
    //#include <libusb-1.0/libusb.h>
    #include"/usr/include/libusb-1.0/libusb.h"
    #include "../../build/lynsyn-host-software/common/usbprotocol.h"
}
/**
 * @class LynsynMonitorConcrete
 * @brief Production-grade power monitor for Lynsyn hardware.
 *
 * Manages power monitoring with robust USB cleanup, thread safety, and error handling.
 * Requires CAP_SYS_RAWIO permissions or root access for USB reset operations.
 */
class LynsynMonitorConcrete : public ILynsynMonitor {
public:
    LynsynMonitorConcrete(std::shared_ptr<ISystemMetricsAggregator> agg, ThreadManager& tm);
    ~LynsynMonitorConcrete() override;

    bool configure(const LynsynMonitorConfig& cfg) override;
    bool initialize() override;
    void startMonitoring() override;
    void stop() override;
    bool isRunning() const ;
    void setSampleCallback(std::function<void(const LynsynSample&)> cb) override;
    void setErrorCallback(std::function<void(const std::string&)> cb) override;

  // RAII USB Guard
    // struct UsbGuard {
    //     UsbGuard(LynsynMonitorConcrete* parent) : parent_(parent) {}
    //     ~UsbGuard() {
    //         parent_->stop();
    //         lynsyn_release();
    //         // if (int err = parent_->lynsyn_reset()) {
    //         //     spdlog::error("[UsbGuard] lynsyn_reset failed: {}", err);
    //         // }
    //     }
    // private:
    //     LynsynMonitorConcrete* parent_;
    // };
    
    // RAII USB Guard
    // LynsynMonitorConcrete.h (within class LynsynMonitorConcrete)
struct UsbGuard {
    UsbGuard(LynsynMonitorConcrete* parent) : parent_(parent) {}
    ~UsbGuard() {
        if (parent_ && parent_->isRunning()) {
            try {
                parent_->stop();
                lynsyn_release();
                spdlog::info("[Lynsyn] UsbGuard released USB resources");
            } catch (const std::exception& e) {
                spdlog::error("[Lynsyn] UsbGuard destructor failed: {}", e.what());
            }
        } else {
            spdlog::debug("[Lynsyn] UsbGuard skipped stop; parent not running or null");
        }
    }
private:
    LynsynMonitorConcrete* parent_;
};


private:
    // Constants
    static constexpr int MAX_INIT_ATTEMPTS = 5;
    static constexpr int MAX_RESET_ATTEMPTS = 3;
    static constexpr std::chrono::milliseconds INIT_RETRY_DELAY{2000};
    static constexpr std::chrono::milliseconds RESET_DELAY{500};
    static constexpr double DEFAULT_SAMPLING_DURATION = 5.0;
    static constexpr std::chrono::milliseconds SAMPLE_TIMEOUT{10000};
    static constexpr int MAX_RESET_RETRIES = 3;

    static constexpr uint16_t LYSYN_VID = 0x10c4;        // NEW (confirmed)
    static constexpr uint16_t LYSYN_PID = 0x8c1e;        // NEW (confirmed)
    static constexpr int      LYSYN_IFACE = 1;           // NEW (your code uses iface 1)


    
    // Core Methods
    void monitoringThreadLoop();
    bool safeLynsynInit();
    bool safeLynsynRelease();
    void resetUsbDevice(libusb_context* context);
    void cleanupUsb() ;
    void processSample(const LynsynSample& sample);
    void reportError(const std::string& msg);
    PowerStats convertLynsynSampleToPowerStats(const LynsynSample& sample);

    // Data Members
    LynsynMonitorConfig config_;
    std::function<void(const LynsynSample&)> sampleCallback_;
    std::function<void(const std::string&)> errorCallback_;
    std::mutex usbMutex_;  // Synchronizes all USB operations
    std::mutex callbackMutex_;
    std::mutex fileMutex_;
    std::atomic<bool> initialized_{false};
    std::atomic<bool> running_{false};
    std::atomic<bool> threadShouldExit_{false};
    ThreadManager& threadManager_;
    std::shared_ptr<ISystemMetricsAggregator> metricAggregator_;
    std::ofstream outputFile_;

    // USB-related members
    LynsynMonitorConcrete* parent_;
    // 
    int usb_lock_fd_ = -1;                               // NEW process-wide USB fence
    libusb_context* usb_ctx_ = nullptr;                  // NEW per-device context
    libusb_device_handle* usb_handle_ = nullptr;         // NEW device handle
    std::atomic<bool> iface_claimed_{false};             // NEW

    bool reinitializeLynsyn();  // Declaration only
  

private:
    libusb_context* context_ = nullptr;
    libusb_device_handle* handle_ = nullptr;
    //bool initialized_ = false;
    //static constexpr uint16_t VENDOR_ID = /* Lynsyn VID */;
    //static constexpr uint16_t PRODUCT_ID = /* Lynsyn PID */;
    //static constexpr uint16_t VENDOR_ID = 0x10c4; // Vendor ID
    //static constexpr uint16_t PRODUCT_ID = 0x8c1e; // Product ID
   // static constexpr uint16_t VENDOR_ID = 0x0403; // Replace with Lynsyn VID
    //static constexpr uint16_t PRODUCT_ID = 0x6015; // Replace with Lynsyn PID

    /**
     * run on terminal:  udevadm info --name=/dev/bus/usb/001/002 --attribute-walk
     * ATTR{idVendor}=="10c4"
     * ATTR{idProduct}=="8c1e"
     * ATTR{product}=="Lynsyn"
     * ATTR{manufacturer}=="NTNU"

    */
    static constexpr uint16_t VENDOR_ID = 0x10c4;   // ? From idVendor
    static constexpr uint16_t PRODUCT_ID = 0x8c1e;  // ? From idProduct

};

// Implementation of LynsynMonitorConcrete methods
// ... (as provided in Solution 03) ...

//=======================================================================================================
// Implementation
LynsynMonitorConcrete::LynsynMonitorConcrete(
    std::shared_ptr<ISystemMetricsAggregator> agg, ThreadManager& tm)
    : threadManager_(tm), metricAggregator_(std::move(agg)) 
{
    spdlog::debug("[Lynsyn] Monitor created");
}

LynsynMonitorConcrete::~LynsynMonitorConcrete() {
    spdlog::debug("[Lynsyn] Monitor destroyed");
    if (parent_ && parent_->isRunning()) {
                try {
                    parent_->stop();
                } catch (const std::exception& e) {
                    spdlog::error("[Lynsyn] UsbGuard destructor failed: {}", e.what());
                }
            }
        }


 bool LynsynMonitorConcrete::configure(const LynsynMonitorConfig& cfg) {
    try {
        spdlog::debug("[LynsynMonitorConcrete] Entering configure.");
        if (!cfg.validate()) {
            reportError("Invalid configuration");
            return false;
        }
        
        std::lock_guard lock(usbMutex_);
        config_ = cfg;
        
        // Validate configuration
        if (config_.durationSec <= 0) {
            config_.durationSec = DEFAULT_SAMPLING_DURATION;
            spdlog::warn("[Lynsyn] Using default sampling duration: {}s", 
                        DEFAULT_SAMPLING_DURATION);
        }
        
        spdlog::info("[Lynsyn] Configuration applied");
        return true;
        } catch (const std::exception& e) {
            reportError(fmt::format("Exception in configure: {}", e.what()));
            return false;
        }
}

bool LynsynMonitorConcrete::isRunning() const {
    return running_; // Assuming monitoring_ is an atomic flag
}


// bool LynsynMonitorConcrete::safeLynsynInit() {
//     try {
//     for (int attempt = 1; attempt <= MAX_INIT_ATTEMPTS; ++attempt) {
//         // ... attempts to initialize ...
//         // This is the call from the original file. Let's assume it assigns to 'ret'.
//         // int ret = lynsyn_init(&usb_device_); 

//         // if (ret == 0 && usb_device_ != nullptr) {
//         //     return true; // SUCCESS: Correct exit point.
//         // }

//         if (lynsyn_init()) {
//             return true;    // success
//         }
        
//         spdlog::warn("[Lynsyn] Initialization attempt {}/{} failed", 
//                     attempt, MAX_INIT_ATTEMPTS);

//         // clean-up before retry
//         lynsyn_release(); // Clean up software state
        
//         if (attempt < MAX_INIT_ATTEMPTS) {
//             // Reset USB device if initialization fails
//             resetUsbDevice();
//             std::this_thread::sleep_for(INIT_RETRY_DELAY); // Wait and retry
//         }
//     }
//     return false;
//     } catch (const std::exception& e) {
//         reportError(fmt::format("Exception in safeLynsynInit: {}", e.what()));
//         return false;
//     }
// }
//======================================================================================
bool LynsynMonitorConcrete::safeLynsynInit() {
    try {
        libusb_context* context = nullptr;
        int ret = libusb_init(&context);
        if (ret != LIBUSB_SUCCESS) {
            reportError(fmt::format("libusb_init failed: {}", libusb_error_name(ret)));
            return false;
        }

        libusb_device_handle* handle = nullptr;
        for (int attempt = 1; attempt <= MAX_INIT_ATTEMPTS; ++attempt) {
            handle = libusb_open_device_with_vid_pid(context, VENDOR_ID, PRODUCT_ID);
            if (!handle) {
                spdlog::warn("[Lynsyn] Failed to open device, attempt {}/{}", attempt, MAX_INIT_ATTEMPTS);
                resetUsbDevice(context);
                if (attempt < MAX_INIT_ATTEMPTS) {
                    std::this_thread::sleep_for(INIT_RETRY_DELAY);
                }
                continue;
            }

            //reset the device to ensure it's in a clean state

            // ret = libusb_reset_device(handle);
            // if (ret != LIBUSB_SUCCESS) {
            //     spdlog::warn("[Lynsyn] USB reset failed: {}", libusb_error_name(ret));
            //     libusb_release_interface(handle, 1);
            //     libusb_close(handle);
            //     resetUsbDevice(context);
            //     if (attempt < MAX_INIT_ATTEMPTS) {
            //         std::this_thread::sleep_for(INIT_RETRY_DELAY);
            //     }
            //     continue;
            // }

            // Claim the interface

            ret = libusb_claim_interface(handle, 1);
            if (ret != LIBUSB_SUCCESS) {
                spdlog::warn("[Lynsyn] Could not claim interface 0x1, error: {}", libusb_error_name(ret));
                libusb_close(handle);
                //resetUsbDevice(context);
                if (attempt < MAX_INIT_ATTEMPTS) {
                    std::this_thread::sleep_for(INIT_RETRY_DELAY);
                }
                continue;
            }

            // Store context and handle for later use
            context_ = context;
            handle_ = handle;
            spdlog::info("[Lynsyn] Initialization successful");
            return true;
        }
        safeLynsynRelease();
        //libusb_exit(context);
        reportError("Lynsyn initialization failed after multiple attempts");
        return false;
    } catch (const std::exception& e) {
        reportError(fmt::format("Exception in safeLynsynInit: {}", e.what()));
        return false;
    }
}
//======================================================================================

// bool LynsynMonitorConcrete::safeLynsynRelease() {
//     bool success = true;
//     for (int attempt = 1; attempt <= MAX_RESET_ATTEMPTS; ++attempt) {
//         lynsyn_release();
        
//         // Verify release by trying to reinitialize
//         if (!lynsyn_init()) {
//             success = true;
//             lynsyn_release();
//             break;
//         }
        
//         lynsyn_release();
//         spdlog::warn("[Lynsyn] Release verification attempt {}/{} failed", 
//                     attempt, MAX_RESET_ATTEMPTS);
        
//         if (attempt < MAX_RESET_ATTEMPTS) {
//             resetUsbDevice();
//             std::this_thread::sleep_for(RESET_DELAY);
//         }
//     }
//     return success;
// }

// ==== reinitializeLynsyn(): no hub resets, no sysfs writes ====
//
// OLD: wrote to /sys/bus/usb/... or reset hub  dropped camera
// NEW:
bool LynsynMonitorConcrete::reinitializeLynsyn() {
    std::lock_guard<std::mutex> lock(usbMutex_);
    spdlog::info("[Lynsyn] reinitializeLynsyn()");

    lynsyn_release(); // clear C API state (NEW)

    if (usb_handle_) {
        if (iface_claimed_) { libusb_release_interface(usb_handle_, LYSYN_IFACE); iface_claimed_ = false; } // NEW
        libusb_close(usb_handle_); usb_handle_ = nullptr; // NEW
    }
    if (!usb_ctx_) {
        int r = libusb_init(&usb_ctx_);                   // NEW
        if (r != LIBUSB_SUCCESS) { reportError(std::string("libusb_init failed: ")+libusb_error_name(r)); return false; }
    }
    usb_handle_ = libusb_open_device_with_vid_pid(usb_ctx_, LYSYN_VID, LYSYN_PID); // NEW
    if (!usb_handle_) { reportError("Lynsyn device not found on reinit"); return false; }

    libusb_set_auto_detach_kernel_driver(usb_handle_, 1); // NEW
    if (libusb_claim_interface(usb_handle_, LYSYN_IFACE) != LIBUSB_SUCCESS) { // NEW
        reportError("Could not claim Lynsyn interface on reinit");
        libusb_close(usb_handle_); usb_handle_ = nullptr;
        return false;
    }
    iface_claimed_ = true; // NEW

    if (!lynsyn_init()) { reportError("lynsyn_init() failed on reinit"); return false; } // NEW

    // restart sampling mode
    if (config_.periodSampling) {
        lynsyn_startPeriodSampling(config_.durationSec, config_.coreMask);
    } else if (config_.startBreakpoint && config_.endBreakpoint) {
        lynsyn_startBpSampling(config_.startBreakpoint, config_.endBreakpoint, config_.coreMask);
    }
    spdlog::info("[Lynsyn] Reinitialized (device-only), camera should remain untouched");
    return true;
}


//======================================================================================
bool LynsynMonitorConcrete::safeLynsynRelease() {
    try {
        if (handle_) {
            libusb_release_interface(handle_, 1);
            libusb_close(handle_);
            handle_ = nullptr;
        }
        if (context_) {
            libusb_exit(context_);
            context_ = nullptr;
        }
        spdlog::info("[Lynsyn] USB resources released");
        return true;
    } catch (const std::exception& e) {
        reportError(fmt::format("Exception in safeLynsynRelease: {}", e.what()));
        return false;
    }
}
//======================================================================================

// void LynsynMonitorConcrete::resetUsbDevice() {
//     try {
//         int retries =0;
//         spdlog::info("[Lynsyn] Resetting USB device");
        
//         // Use system command as last resort
//         //const char* resetScript = "sudo /path/to/reset_lynsyn_usb.sh";
        
//         const char* resetScript = "sudo /home/ansorosa/Desktop/CODE_REPOSITORIO/ERL_Stage_1_Framework_19_De-master-ModuloSoCLynsynTesting_GPU_LynsysWorking/Stage_01/Config/reset_lynsyn_usb.sh";
        
//         int result = system(resetScript);
        
//         if (result == 0) {
//             spdlog::info("[Lynsyn] USB reset successful");
//         } else {
//             spdlog::error("[Lynsyn] USB reset failed with code!!!!: {}");//, result);
//         }
//         std::this_thread::sleep_for(RESET_DELAY);

//     } catch (const std::exception& e) {
//         reportError(fmt::format("Exception in resetUsbDevice: {}", e.what()));
//     }
// }


//======================================================================================
void LynsynMonitorConcrete::resetUsbDevice(libusb_context* context) {
    try {
        libusb_device_handle* handle = libusb_open_device_with_vid_pid(context, VENDOR_ID, PRODUCT_ID);
        if (!handle) {
            spdlog::warn("[Lynsyn] Could not open device for reset");
            return;
        }
        int ret = libusb_reset_device(handle);
        if (ret != LIBUSB_SUCCESS) {
            spdlog::error("[Lynsyn] USB reset failed: {}", libusb_error_name(ret));
        } else {
            spdlog::info("[Lynsyn] USB reset successful");
        }
        libusb_close(handle);
        std::this_thread::sleep_for(RESET_DELAY);
    } catch (const std::exception& e) {
        reportError(fmt::format("Exception in resetUsbDevice: {}", e.what()));
    }
}
//======================================================================================
// ==== initialize(): own context, open, auto-detach, claim ====
//
// OLD: mixed calls, sometimes bus resets, sometimes shared context
// NEW:
bool LynsynMonitorConcrete::initialize() {
    std::lock_guard<std::mutex> lock(usbMutex_); // NEW: serialize USB
    if (initialized_) { spdlog::warn("[Lynsyn] Already initialized"); return true; }

    // NEW: local libusb context
    int r = libusb_init(&usb_ctx_);                        // NEW
    if (r != LIBUSB_SUCCESS) { reportError(std::string("libusb_init failed: ")+libusb_error_name(r)); return false; } // NEW
    libusb_set_option(usb_ctx_, LIBUSB_OPTION_LOG_LEVEL, 3); // NEW

    // NEW: open device
    usb_handle_ = libusb_open_device_with_vid_pid(usb_ctx_, LYSYN_VID, LYSYN_PID); // NEW
    if (!usb_handle_) { reportError("Lynsyn device not found (VID:PID 10c4:8c1e)"); libusb_exit(usb_ctx_); usb_ctx_=nullptr; return false; } // NEW

    // NEW: auto-detach any kernel driver on iface
    libusb_set_auto_detach_kernel_driver(usb_handle_, 1); // NEW

    // NEW: claim the Lynsyn interface only (no bus reset!)
    r = libusb_claim_interface(usb_handle_, LYSYN_IFACE); // NEW
    if (r != LIBUSB_SUCCESS) {
        reportError(std::string("libusb_claim_interface failed: ")+libusb_error_name(r)); // NEW
        libusb_close(usb_handle_); usb_handle_=nullptr; libusb_exit(usb_ctx_); usb_ctx_=nullptr; // NEW
        return false; // NEW
    }
    iface_claimed_ = true; // NEW

    // OLD: various lynsyn_init() sequences with bus resets
    // NEW: call Lynsyn C API now that the device is exclusively claimed
    if (!lynsyn_init()) {                                   // NEW
        reportError("lynsyn_init() failed after USB claim"); // NEW
        // graceful teardown
        libusb_release_interface(usb_handle_, LYSYN_IFACE); // NEW
        iface_claimed_ = false;                              // NEW
        libusb_close(usb_handle_); usb_handle_ = nullptr;    // NEW
        libusb_exit(usb_ctx_); usb_ctx_ = nullptr;           // NEW
        return false;                                        // NEW
    }

    initialized_ = true; // NEW
    spdlog::info("[Lynsyn] Initialized (iface claimed; no bus reset)"); // NEW
    return true; // NEW
}

//======================================================================================

// bool LynsynMonitorConcrete::initialize() {
//     try {
//         int retries = 5;
//         spdlog::debug("[Lynsyn] Entering initialize.");
//         for (int i = 0; i < retries; ++i) {
//         std::lock_guard lock(usbMutex_);
        
//         if (initialized_) {
//             spdlog::warn("[Lynsyn] Already initialized");
//             return true;
//         }

//         if (!safeLynsynInit()) {
//             reportError("Lynsyn initialization failed after multiple attempts");
//             return false;
//         }

//         int ret = libusb_init(&context_);
//             if (ret != LIBUSB_SUCCESS) {
//                 spdlog::warn("[Lynsyn] libusb_init failed with error: {}", libusb_error_name(ret));
//                 continue;
//             }
//             spdlog::info("[Lynsyn] libusb initialized successfully");

//         // Initialize USB context
//         handle_ = libusb_open_device_with_vid_pid(context_, VENDOR_ID, PRODUCT_ID);
//             if (!handle_) {
//                 spdlog::warn("[Lynsyn] Failed to open device, attempt {}/{}", i + 1, retries);
//                 libusb_exit(context_);
//                 context_ = nullptr;
//                 continue;
//             }else {
//                 spdlog::info("[Lynsyn] USB device opened successfully Vendor ID{} ",VENDOR_ID);
//             }

//         // ? Optional: Reset early to ensure clean state
//            // Optional: Reset early to ensure clean state
//             ret = libusb_reset_device(handle_);
//             if (ret != LIBUSB_SUCCESS) {
//                 spdlog::warn("[Lynsyn] USB reset failed with code: {}", libusb_error_name(ret));
//                 libusb_close(handle_);
//                 libusb_exit(context_);
//                 handle_ = nullptr;
//                 context_ = nullptr;
//                 return false;
//             }
//             spdlog::info("[Lynsyn] USB reset successful");

//         // Claim interface 1 Now claim interface AFTER reset
//         // Note: Interface 0 is often used for control transfers, interface 1 is for data
//         // Now claim interface 1 (data interface)
//             // Note: Interface 0 is often used for control transfers, interface 1 is for data
//             // Now claim interface 1 (data interface)
//         ret = libusb_claim_interface(handle_, 1);
//             if (ret != LIBUSB_SUCCESS) {
//                 spdlog::warn("[Lynsyn] Could not claim interface 0x1, error number {}", ret);
//                 libusb_close(handle_);
//                 libusb_exit(context_);
//                 handle_ = nullptr;
//                 context_ = nullptr;
//                 continue;
//             }
//             spdlog::info("[Lynsyn] Interface 1 claimed successfully");

        

//         // Get device info
//         uint8_t hwVer, bootVer, swVer;
//         double r[LYNSYN_MAX_SENSORS];
//         if (!lynsyn_getInfo(&hwVer, &bootVer, &swVer, r)) {
//             reportError("Failed to get Lynsyn device info");
//             return false;
//         }

//         spdlog::info("[Lynsyn] Initialized - HW: {}, SW: {}", 
//                     hwVer, swVer);           
//         initialized_ = true;
//         return true;

//         }

//         spdlog::error("[Lynsyn] Lynsyn initialization failed after multiple attempts");
//         initialized_ = false;
//         return false;

//         } catch (const std::exception& e) {
//             reportError(fmt::format("Exception in initialize: {}", e.what()));
//             return false;
//         }
// }
//=======================================================================================



void LynsynMonitorConcrete::startMonitoring() {
    if (!initialized_) {
        reportError("Cannot start monitoring: Not initialized");
        return;
    }
    
    if (running_) {
        reportError("Monitoring already running");
        return;
    }

    // Open CSV file
    if (!config_.outputCSV.empty()) {
        std::lock_guard lock(fileMutex_);
        outputFile_.open(config_.outputCSV, std::ios::out | std::ios::trunc);
        if (!outputFile_.is_open()) {
            reportError(fmt::format("Failed to open CSV file: {}", 
                                  config_.outputCSV));
        } else {
            outputFile_ << "Timestamp,Core0,Core1,Core2,Core3";
            for (unsigned int i = 0; i < lynsyn_numSensors(); ++i) {
                outputFile_ << fmt::format(",Current{},Voltage{}", i, i);
            }
            outputFile_ << "\n";
        }
    }

    // Start sampling
    {
        std::lock_guard lock(usbMutex_);
        if (config_.periodSampling) {
            lynsyn_startPeriodSampling(config_.durationSec, config_.coreMask);
        } else if (config_.startBreakpoint && config_.endBreakpoint) {
            lynsyn_startBpSampling(config_.startBreakpoint, 
                                 config_.endBreakpoint, 
                                 config_.coreMask);
        } else {
            lynsyn_startPeriodSampling(DEFAULT_SAMPLING_DURATION, 
                                     config_.coreMask);
        }
    }

    // Start monitoring thread
    threadShouldExit_ = false;
    running_ = true;
    threadManager_.addThread(Component::Lynsyn, 
        std::thread(&LynsynMonitorConcrete::monitoringThreadLoop, this));
    
    spdlog::info("[Lynsyn] Monitoring started");
}

// ==== stop(): release only Lynsyn, not the bus, and avoid double-release ====
//
// OLD: multiple paths call lynsyn_release() and sometimes hub resets
// NEW:
void LynsynMonitorConcrete::stop() {
    threadShouldExit_ = true;

    if (running_) {
        threadManager_.joinThreadsFor(Component::Lynsyn);
        running_ = false;
    }

    {
        std::lock_guard<std::mutex> lock(usbMutex_);
        // Tell Lynsyn C API first
        lynsyn_release();                    // NEW (idempotent; clears C-side state)

        // Release our claimed interface & handle only
        if (usb_handle_) {
            if (iface_claimed_) {
                libusb_release_interface(usb_handle_, LYSYN_IFACE); // NEW
                iface_claimed_ = false;
            }
            libusb_close(usb_handle_);        // NEW
            usb_handle_ = nullptr;
        }
        if (usb_ctx_) {
            libusb_exit(usb_ctx_);            // NEW
            usb_ctx_ = nullptr;
        }
    }

    if (outputFile_.is_open()) outputFile_.close();

    // Release process lock
    if (usb_lock_fd_ >= 0) { close(usb_lock_fd_); usb_lock_fd_ = -1; } // NEW

    initialized_ = false;
    spdlog::info("[Lynsyn] Monitoring stopped (device-only cleanup; camera unaffected)"); // NEW
}

void LynsynMonitorConcrete::cleanupUsb() {
    if (handle_) {
        libusb_release_interface(handle_, 1); // safe
        libusb_close(handle_);
        handle_ = nullptr;
    }
    if (context_) {
        libusb_exit(context_);
        context_ = nullptr;
    }
}


void LynsynMonitorConcrete::monitoringThreadLoop() {
    spdlog::info("[Lynsyn] Monitoring thread started");
    int consecutiveErrors = 0;
    const int MAX_CONSECUTIVE_ERRORS = 10;

    while (!threadShouldExit_) {
        try {
            LynsynSample sample;
            bool sampleValid = false;
            
            {
                std::lock_guard lock(usbMutex_);
                sampleValid = lynsyn_getNextSample(&sample);
            }

            if (!sampleValid) {
                if (++consecutiveErrors >= MAX_CONSECUTIVE_ERRORS) {
                    reportError("Max consecutive sample errors reached");
                    break;
                }
                
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
                continue;
            }
            
            consecutiveErrors = 0;
            processSample(sample);
        }
        catch (const std::exception& e) {
            reportError(fmt::format("Exception in monitoring thread: {}", e.what()));
            consecutiveErrors++;
        }
    }
    
    spdlog::info("[Lynsyn] Monitoring thread exited");
}

void LynsynMonitorConcrete::processSample(const LynsynSample& sample) {
    try {
    PowerStats stats = convertLynsynSampleToPowerStats(sample);
    if (stats.currents.empty() || stats.voltages.empty()) {
        reportError("Invalid sample data received");
        return;
    }

    // Push to aggregator
    if (metricAggregator_) {
        metricAggregator_->pushMetrics(stats.timestamp, 
            [&](SystemMetricsSnapshot& snap) {
                snap.powerStats = stats;
            });
    }
    
    // Invoke callback
    {
        std::lock_guard lock(callbackMutex_);
        if (sampleCallback_) {
            sampleCallback_(sample);
        }
    }
    
    // Write to CSV
    {
        spdlog::debug("[Lynsyn] Writing sample to CSV");
        std::lock_guard lock(fileMutex_);
        if (outputFile_.is_open()) {
            double seconds = lynsyn_cyclesToSeconds(sample.time);
            outputFile_ << fmt::format("{:.6f}", seconds);
            
            for (int i = 0; i < LYNSYN_MAX_CORES; ++i) {
                outputFile_ << fmt::format(",{}", sample.pc[i]);
            }
            
            for (unsigned int i = 0; i < lynsyn_numSensors(); ++i) {
                outputFile_ << fmt::format(",{:.3f},{:.3f}", 
                                          sample.current[i], 
                                          sample.voltage[i]);
            }
            outputFile_ << "\n";
            outputFile_.flush();
        }
    }
    } catch (const std::exception& e) {
        reportError(fmt::format("Exception in processSample: {}", e.what()));
    }
}

PowerStats LynsynMonitorConcrete::convertLynsynSampleToPowerStats(const LynsynSample& sample) {
    try {
        PowerStats stats;
        stats.timestamp = std::chrono::system_clock::now();
        for (unsigned int i = 0; i < lynsyn_numSensors(); ++i) {
            stats.currents.push_back(static_cast<double>(sample.current[i]));
            stats.voltages.push_back(static_cast<double>(sample.voltage[i]));
        }
        return stats;
    } catch (const std::exception& e) {
        reportError(fmt::format("Exception in convertLynsynSampleToPowerStats: {}", e.what()));
        return PowerStats(); // Return default stats on failure
    }
}

void LynsynMonitorConcrete::setSampleCallback(
    std::function<void(const LynsynSample&)> cb) 
{
    std::lock_guard lock(callbackMutex_);
    sampleCallback_ = std::move(cb);
}

void LynsynMonitorConcrete::setErrorCallback(
    std::function<void(const std::string&)> cb) 
{
    std::lock_guard lock(callbackMutex_);
    errorCallback_ = std::move(cb);
}

void LynsynMonitorConcrete::reportError(const std::string& msg) {
    spdlog::error("[Lynsyn] {}", msg);
    
    std::lock_guard lock(callbackMutex_);
    if (errorCallback_) {
        errorCallback_(msg);
    }
}