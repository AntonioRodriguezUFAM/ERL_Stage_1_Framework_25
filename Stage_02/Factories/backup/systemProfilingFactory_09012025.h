
// SystemProfilingFactory.h

#pragma once

#include <thread>
#include <atomic>
#include <memory>
#include <chrono>
#include <mutex>
#include <fstream>

#include <vector>
#include <string>


// Integration with SystemProfilingFactory
#include "../Logger/PerformanceLogger.h"
#include "../../Stage_01/Concretes/SoCConcrete.h"
#include "../../Stage_01/Concretes/DataConcrete.h"
#include "../../Stage_01/Concretes/AlgorithmConcrete.h"


class SystemProfilingFactory {
public:
    SystemProfilingFactory(SystemCaptureFactory& captureFactory) : captureFactory_(captureFactory) {}

    SystemProfilingFactory(
        std::shared_ptr<SoCConcrete> soc,
        std::shared_ptr<AlgorithmConcrete> algo,
        std::shared_ptr<DataConcrete> camera0,
        std::shared_ptr<DataConcrete> camera1
    );

    ~SystemProfilingFactory();

    // Start the profiling system
    // void startProfiling();

    // Start profiling and log to CSV
    void startProfiling(const std::string& csvFilePath);

    // Stop the profiling system
    void stopProfiling();

    // Optionally collect metrics for feeding into the next framework stage
    std::vector<std::string> getLatestMetrics() const;


private:
    // Core loop for collecting metrics
    void profilingLoop();

    // Methods to
    void pushMetricsToLogger();

    // Methods to push metrics from components to the logger
    void pushSoCStats();
    void pushAlgorithmMetrics();
    void pushCameraMetrics(int cameraIndex, std::shared_ptr<DataConcrete> camera);

    // Thread safety and lifecycle management
    std::atomic<bool> running_;
    std::thread profilingThread_;
    std::ofstream csvFile_;

    // Component references
    std::shared_ptr<SoCConcrete> soc_;
    std::shared_ptr<AlgorithmConcrete> algo_;
    std::shared_ptr<DataConcrete> camera0_;
    std::shared_ptr<DataConcrete> camera1_;

    // Metrics storage
    mutable std::mutex metricsMutex_;
    std::vector<std::string> latestMetrics_;

    // Integration with SystemCaptureFactory
    SystemCaptureFactory& captureFactory_;

    
};

// ==============================================
// SystemProfilingFactory integration
// ==============================================

SystemProfilingFactory::SystemProfilingFactory(
    std::shared_ptr<SoCConcrete> soc,
    std::shared_ptr<AlgorithmConcrete> algo,
    std::shared_ptr<DataConcrete> camera0,
    std::shared_ptr<DataConcrete> camera1
)
    : running_(false),
      soc_(std::move(soc)),
      algo_(std::move(algo)),
      camera0_(std::move(camera0)),
      camera1_(std::move(camera1)) {}

SystemProfilingFactory::~SystemProfilingFactory() {
    stopProfiling();
}


void SystemProfilingFactory::startProfiling(const std::string& csvFilePath) {
    csvFile_.open(csvFilePath, std::ios::out | std::ios::app);
    if (csvFile_.tellp() == 0) {
        // Write CSV header if the file is new
        csvFile_ << "Timestamp,RAM_In_Use_MB,Total_RAM_MB,CPU1_Util,CPU1_Freq,"
                 << "Camera0_FPS,Camera1_FPS,Algo_FPS,Algo_ProcTime\n";
    }

    running_ = true;
    profilingThread_ = std::thread(&SystemProfilingFactory::profilingLoop, this);
    spdlog::info("[SystemProfilingFactory] Profiling initialized.");
}

void SystemProfilingFactory::stopProfiling() {
    if (!running_) return;

    running_ = false;
    if (profilingThread_.joinable()) {
        profilingThread_.join();
    }
    spdlog::info("[SystemProfilingFactory] Profiling stopped.");

    if (csvFile_.is_open()) {
        csvFile_.close();
    }
}


void SystemProfilingFactory::profilingLoop() {
    try {
        while (running_) {
            // Collect and log metrics every second
            std::this_thread::sleep_for(std::chrono::seconds(1));
            
              // Push metrics to the logger
            pushSoCStats();
            pushAlgorithmMetrics();
            pushCameraMetrics(0, camera0_);
            pushCameraMetrics(1, camera1_);

             // Collect metrics
        auto socStats = soc_->getPerformance();
        double camera0Fps = camera0_->getLastFPS();
        double camera1Fps = camera1_->getLastFPS();
        double algoFps = algo_->getFps();
        double algoProcTime = algo_->getAverageProcTime();

        // Aggregate metrics
        auto now = std::chrono::system_clock::now();
        auto now_c = std::chrono::system_clock::to_time_t(now);
        std::stringstream timestamp;
        timestamp << std::put_time(std::localtime(&now_c), "%Y-%m-%d %H:%M:%S");

        std::stringstream metrics;
        metrics << timestamp.str() << ","
                << socStats.RAM_In_Use_MB << "," << socStats.Total_RAM_MB << ","
                << socStats.CPU1_Utilization_Percent << "," << socStats.CPU1_Frequency_MHz << ","
                << camera0Fps << "," << camera1Fps << ","
                << algoFps << "," << algoProcTime;

        { 
      

        
        {
            std::lock_guard<std::mutex> lock(metricsMutex_);
            latestMetrics_.push_back(metrics.str());
        }

          // Log to CSV
        // Flush aggregated data to CSV
        PerformanceLogger::getInstance().flushToCSV("GlobalPerformance_01.csv");

        // Log to CSV
        if (csvFile_.is_open()) {
            csvFile_ << metrics.str() << "\n";
            csvFile_.flush();
        }


        }
    } catch (const std::exception& ex) {
        spdlog::error("[SystemProfilingFactory] Monitoring loop encountered an error: {}", ex.what());
    }
}
}
void SystemProfilingFactory::pushMetricsToLogger() {
    while (running_) {
        std::this_thread::sleep_for(std::chrono::seconds(1));

        // Push SoC stats
        PerformanceLogger::getInstance().pushSoCStats(soc_->getPerformance());

        // Push camera stats for both cameras
        PerformanceLogger::getInstance().pushCameraStats(0, camera0_->getLastFPS(), camera0_->getQueueSize());
        PerformanceLogger::getInstance().pushCameraStats(1, camera1_->getLastFPS(), camera1_->getQueueSize());

        // Push algorithm stats
        PerformanceLogger::getInstance().pushAlgorithmStats(algo_->getFps(), algo_->getAverageProcTime());

        // Flush to CSV periodically
        PerformanceLogger::getInstance().flushToCSV("GlobalPerformance_02.csv");
    }
}


void SystemProfilingFactory::pushSoCStats() {
    auto socStats = soc_->getPerformance();
    PerformanceLogger::getInstance().pushSoCStats(socStats);
}

void SystemProfilingFactory::pushAlgorithmMetrics() {
    double algoFps = algo_->getFps();
    double avgProcTime = algo_->getAverageProcTime();
    PerformanceLogger::getInstance().pushAlgorithmStats(algoFps, avgProcTime);
}

void SystemProfilingFactory::pushCameraMetrics(int cameraIndex, std::shared_ptr<DataConcrete> camera) {
    double fps = camera->getLastFPS();
    int queueSize = camera->getQueueSize();
    PerformanceLogger::getInstance().pushCameraStats(cameraIndex, fps, queueSize);
}

std::vector<std::string> SystemProfilingFactory::getLatestMetrics() const {
    std::lock_guard<std::mutex> lock(metricsMutex_);
    return latestMetrics_;
}