
// PerformanceLogger.h

/*
Create a “PerformanceLogger” or “GlobalPerformanceAggregator”
Push Model: 

Then each component calls performanceLogger->logCameraStats(0, lastFps, queueSize);
At intervals, PerformanceLogger::flushToCSV() merges them with the current timestamp.


*/
// PerformanceLogger.h
#pragma once

#include <mutex>
#include <string>
#include <vector>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <sstream>


#include "../../Stage_01/Concretes/SoCConcrete_new.h"
#include "../../Stage_01/Interfaces/IPerformance.h"



// Structure to store performance data from various components.
struct PerformanceData {
    
    JetsonNanoInfo socInfo;
    
    // Converts the performance data into a CSV-compatible string format for logging.
    std::string toCSVRow() const {
        std::ostringstream oss;
        auto time = std::chrono::system_clock::to_time_t(timestamp);
        oss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S") << ","
            << socInfo.RAM_In_Use_MB << "," << socInfo.Total_RAM_MB << ","
            << socInfo.LFB_Size << "," << socInfo.Block_Max_MB << ","
            << socInfo.SWAP_In_Use_MB << "," << socInfo.Total_SWAP_MB << ","
            << socInfo.Cached_MB << "," << socInfo.used_IRAM_kB << "," << socInfo.total_IRAM_kB << ","
            << socInfo.lfb_kB << ","
            << socInfo.CPU1_Utilization_Percent << "," << socInfo.CPU1_Frequency_MHz << ","
            << socInfo.CPU2_Utilization_Percent << "," << socInfo.CPU2_Frequency_MHz << ","
            << socInfo.CPU3_Utilization_Percent << "," << socInfo.CPU3_Frequency_MHz << ","
            << socInfo.CPU4_Utilization_Percent << "," << socInfo.CPU4_Frequency_MHz << ","
            << socInfo.EMC_Frequency_Percent << "," << socInfo.GR3D_Frequency_Percent << ","
            << socInfo.PLL_Temperature_C << "," << socInfo.CPU_Temperature_C << ","
            << socInfo.PMIC_Temperature_C << "," << socInfo.GPU_Temperature_C << ","
            << socInfo.AO_Temperature_C << "," << socInfo.Thermal_Temperature_C<< ","
            << cameraFps[0] << "," << cameraFps[1] << "," << cameraQueueSize[0] << "," << cameraQueueSize[1] << ","
            << algoFps << "," << averageProcTimeMs;
        return oss.str();
    }
    // Camera stats
    double cameraFps[2] = {0.0, 0.0};
    int cameraQueueSize[2] = {0, 0};

    // Algorithm stats
    double algoFps = 0.0;
    double averageProcTimeMs = 0.0;

    // Timestamp
    std::chrono::system_clock::time_point timestamp;

   
   
};

// Singleton class for logging performance metrics from multiple sources into a centralized CSV file.
class PerformanceLogger :public IPerformance {
public:
    PerformanceLogger() = default;
    ~PerformanceLogger() = default;

    PerformanceLogger(const PerformanceLogger&) = delete;
    PerformanceLogger& operator=(const PerformanceLogger&) = delete;
    
    // Provides access to the singleton instance of PerformanceLogger.
    static PerformanceLogger& getInstance();

     // Logs SoC-related metrics.
    void pushSoCStats(const JetsonNanoInfo& socInfo);

    // Logs camera-related metrics, including FPS and queue size for a given camera index.
    void pushCameraStats(int cameraIndex, double fps, int queueSize);

    // Logs algorithm performance metrics, such as FPS and average processing time.
    void pushAlgorithmStats(double fps, double avgProcTime);

    // Writes the collected performance data to a CSV file.
    void flushToCSV(const std::string& filepath);

private:


    std::mutex mutex_; // Ensures thread-safe access to shared data.
    PerformanceData currentData_; // Holds the most recent performance data.
    std::vector<PerformanceData> buffer_; // Buffers performance data for batch writing.
};


//------------------------------------------------
// Implementation of PerformanceLogger
//------------------------------------------------

PerformanceLogger& PerformanceLogger::getInstance() {
    static PerformanceLogger instance;
    return instance;
}

void PerformanceLogger::pushSoCStats(const JetsonNanoInfo& socInfo) {
    std::lock_guard<std::mutex> lock(mutex_);
    currentData_.socInfo = socInfo;
    currentData_.timestamp = std::chrono::system_clock::now();
}


void PerformanceLogger::pushCameraStats(int cameraIndex, double fps, int queueSize) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (cameraIndex >= 0 && cameraIndex < 2) {
        currentData_.cameraFps[cameraIndex] = fps;
        currentData_.cameraQueueSize[cameraIndex] = queueSize;
    }
}

void PerformanceLogger::pushAlgorithmStats(double fps, double avgProcTime) {
    std::lock_guard<std::mutex> lock(mutex_);
    currentData_.algoFps = fps;
    currentData_.averageProcTimeMs = avgProcTime;
}

void PerformanceLogger::flushToCSV(const std::string& filepath) {
    std::lock_guard<std::mutex> lock(mutex_);
    currentData_.timestamp = std::chrono::system_clock::now();
    buffer_.push_back(currentData_);

    std::ofstream file(filepath, std::ios::app);

    if (file.tellp() == 0) {
        // Write CSV header if file is new.
               file << "Timestamp,RAM_In_Use_MB,Total_RAM_MB," 
             << "LFB_Size,Block_Max_MB,SWAP_In_Use_MB,Total_SWAP_MB,Cached_MB," 
             << "used_IRAM_kB,total_IRAM_kB,lfb_kB," 
             << "CPU1_Utilization_Percent,CPU1_Frequency_MHz,CPU2_Utilization_Percent,CPU2_Frequency_MHz," 
             << "CPU3_Utilization_Percent,CPU3_Frequency_MHz,CPU4_Utilization_Percent,CPU4_Frequency_MHz," 
             << "EMC_Frequency_Percent,GR3D_Frequency_Percent," 
             << "PLL_Temperature_C,CPU_Temperature_C,PMIC_Temperature_C,GPU_Temperature_C,AO_Temperature_C,Thermal_Temperature_C,"
             << "Camera0_FPS,Camera1_FPS,Camera0_Queue,Camera1_Queue," 
             << "Algo_FPS,Algo_ProcTimeMS\n";
    }

    for (const auto& data : buffer_) {
        file << data.toCSVRow() << "\n";
    }

    buffer_.clear();
}
