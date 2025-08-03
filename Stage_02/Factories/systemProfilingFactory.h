// systemProfilingFactory.h

#pragma once

#include <thread>
#include <atomic>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <chrono>
#include <string>
#include <spdlog/spdlog.h>

#include "../../Stage_01/Interfaces/ISystemProfiling.h"
#include "../Stage_01/Factories/SystemCaptureFactory.h"
#include "../Stage_01/Concretes/SystemProfilingConcrete.h" // Include SystemProfilingConcrete
#include "../SharedStructures/jetsonNanoInfo.h"

/**
 * @class SystemProfilingFactory
 * @brief Periodically queries SoC, camera, and algorithm metrics from an ISystemProfiling source 
 *        and logs them to CSV.
 *
 * Each second (by default), it calls getSoCMetrics(), getCameraMetrics(), getAlgorithmMetrics(),
 * and writes the results.
 */
class SystemProfilingFactory {
public:
    // Constructor using SystemProfilingConcrete directly
    explicit SystemProfilingFactory(SystemProfilingConcrete& metricsSource) 
        : metricsSource_(metricsSource), running_(false) {} 

    explicit SystemProfilingFactory(SystemProfilingConcrete& metricsSource, int cameraCount = 1)
  : metricsSource_(metricsSource), running_(false), cameraCount_(cameraCount)
{}


    // Start CSV logging
    void startProfiling(const std::string& csvFilePath) {
        spdlog::info("[SystemProfilingFactory] Start System profiling.");
        csvFile_.open(csvFilePath, std::ios::out | std::ios::app);
        if (!csvFile_.is_open()) {
            throw std::runtime_error("[SystemProfilingFactory] Unable to open CSV file for profiling.");
        }

        if (csvFile_.tellp() == 0) {
            // Write CSV header if file is empty
            csvFile_ << "Timestamp,"
                     << "RAM_In_Use_MB,Total_RAM_MB,"
                     << "CPU1_Util,CPU1_Freq,CPU2_Util,CPU2_Freq,"
                     << "CPU_Temp,GPU_Temp,"
                     << "Camera0_FPS,Camera0_Queue,"
                     << "Camera1_FPS,Camera1_Queue,"
                     << "Algorithm_FPS,Algorithm_ProcTime\n";
        }

        running_ = true;
        profilingThread_ = std::thread(&SystemProfilingFactory::profilingLoop, this);
    }

    // Stop profiling
    void stopProfiling() {
        running_ = false;
        if (profilingThread_.joinable()) {
            profilingThread_.join();
        }
        if (csvFile_.is_open()) {
            csvFile_.close();
        }
    }

private:
    void profilingLoop() {
        spdlog::info("[SystemProfilingFactory] Start System profiling Loop.");
        while (running_) {
            std::this_thread::sleep_for(std::chrono::milliseconds(500)); // Adjust sleep interval as needed

            // 1) SoC metrics
            auto SoCMetrics = metricsSource_.getSoCMetrics();

            // 2) Camera metrics (camera0 always)
            auto [cam0Fps, cam0Queue] = metricsSource_.getCameraMetrics(0);

            // 3) If we have camera1 seconf camera 1 !!!
            double cam1Fps = 0.0;
            int cam1Queue = 0;
            if (cameraCount_ > 1) {
                std::tie(cam1Fps, cam1Queue) = metricsSource_.getCameraMetrics(1);
            }

            // 4) Algorithm metrics
            auto [algoFPS, algoProcTime] = metricsSource_.getAlgorithmMetrics();

            // 5) Log everything
            logMetrics(SoCMetrics, cam0Fps, cam0Queue, cam1Fps, cam1Queue, algoFPS, algoProcTime);
        }
    }

    void logMetrics(const JetsonNanoInfo& socInfo,
                    double camera0FPS, int camera0Queue,
                    double camera1FPS, int camera1Queue,
                    double algoFPS, double algoProcTime)
    {
        auto now  = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);

        csvFile_ << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S") << ","
                 << socInfo.RAM_In_Use_MB << "," 
                 << socInfo.Total_RAM_MB << ","
                 << socInfo.CPU1_Utilization_Percent << "," 
                 << socInfo.CPU1_Frequency_MHz << ","
                 << socInfo.CPU2_Utilization_Percent << "," 
                 << socInfo.CPU2_Frequency_MHz << ","
                 << socInfo.CPU_Temperature_C << "," 
                 << socInfo.GPU_Temperature_C << ","
                 << camera0FPS << "," << camera0Queue << ","
                 << camera1FPS << "," << camera1Queue << ","
                 << algoFPS << "," << algoProcTime
                 << "\n";
    }

private:
    SystemProfilingConcrete& metricsSource_;
    std::atomic<bool> running_;
    std::thread       profilingThread_;
    std::ofstream     csvFile_;
    int               cameraCount_;

};





// #pragma once

// #include <thread>
// #include <atomic>
// #include <fstream>
// #include <iostream>
// #include <iomanip>
// #include <chrono>
// #include <string>
// #include <spdlog/spdlog.h>

// #include "../../Stage_01/Interfaces/ISystemProfiling.h"
// #include "../Stage_01/Factories/SystemCaptureFactory.h"
// #include "../Stage_01/Concretes/SystemProfilingConcrete.h" // Include SystemProfilingConcrete
// #include "../SharedStructures/jetsonNanoInfo.h"

// /**
//  * @class SystemProfilingFactory
//  * @brief Periodically queries SoC, camera, and algorithm metrics from an ISystemProfiling source 
//  *        and logs them to CSV.
//  *
//  * Each second (by default), it calls getSoCMetrics(), getCameraMetrics(), getAlgorithmMetrics(),
//  * and writes the results.
//  */
// class SystemProfilingFactory {
// public:

//      // Constructor using SystemProfilingConcrete directly
//     explicit SystemProfilingFactory(SystemProfilingConcrete& metricsSource) 
//         : metricsSource_(metricsSource), running_(false) {} 

//     // Constructor using SystemCaptureFactory 
//     explicit SystemProfilingFactory(SystemCaptureFactory& captureFactory) 
//         : metricsSource_(captureFactory), running_(false) {} 
  
//     // Start CSV logging
//     void startProfiling(const std::string& csvFilePath) {
//         spdlog::info("[SystemProfilingFactory] Start System profiling.");
//         csvFile_.open(csvFilePath, std::ios::out | std::ios::app);
//         if (!csvFile_.is_open()) {
//             throw std::runtime_error("[SystemProfilingFactory] Unable to open CSV file for profiling.");
//         }

//         if (csvFile_.tellp() == 0) {
//             // Write CSV header if file is empty
//             csvFile_ << "Timestamp,"
//                      << "RAM_In_Use_MB,Total_RAM_MB,"
//                      << "CPU1_Util,CPU1_Freq,CPU2_Util,CPU2_Freq,"
//                      << "CPU_Temp,GPU_Temp,"
//                      << "Camera0_FPS,Camera0_Queue,"
//                      << "Camera1_FPS,Camera1_Queue,"
//                      << "Algorithm_FPS,Algorithm_ProcTime\n";
//         }

//         running_ = true;
//         profilingThread_ = std::thread(&SystemProfilingFactory::profilingLoop, this);
//     }

//     // Stop profiling
//     void stopProfiling() {
//         running_ = false;
//         if (profilingThread_.joinable()) {
//             profilingThread_.join();
//         }
//         if (csvFile_.is_open()) {
//             csvFile_.close();
//         }
//     }

// private:
//     void profilingLoop() {
//         spdlog::info("[SystemProfilingFactory] Start System profiling Loop.");
//         while (running_) {
//             std::this_thread::sleep_for(std::chrono::milliseconds(500)); // Adjust sleep interval as needed

//             // 1) SoC metrics
//             auto SoCMetrics = metricsSource_.getSoCMetrics();

//             // 2) Camera metrics (camera0 always)
//             auto [cam0Fps, cam0Queue] = metricsSource_.getCameraMetrics(0);

//             // 3) If we have camera1 seconf camera 1 !!!
//             double cam1Fps = 0.0;
//             int cam1Queue = 0;
//             if (cameraCount_ > 1) {
//                 std::tie(cam1Fps, cam1Queue) = metricsSource_.getCameraMetrics(1);
//             }

//             // 4) Algorithm metrics
//             auto [algoFPS, algoProcTime] = metricsSource_.getAlgorithmMetrics();

//             // 5) Log everything
//             logMetrics(SoCMetrics, cam0Fps, cam0Queue, cam1Fps, cam1Queue, algoFPS, algoProcTime);
//         }
//     }

//     void logMetrics(const JetsonNanoInfo& socInfo,
//                     double camera0FPS, int camera0Queue,
//                     double camera1FPS, int camera1Queue,
//                     double algoFPS, double algoProcTime)
//     {
//         auto now  = std::chrono::system_clock::now();
//         auto time = std::chrono::system_clock::to_time_t(now);

//         csvFile_ << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S") << ","
//                  << socInfo.RAM_In_Use_MB << "," 
//                  << socInfo.Total_RAM_MB << ","
//                  << socInfo.CPU1_Utilization_Percent << "," 
//                  << socInfo.CPU1_Frequency_MHz << ","
//                  << socInfo.CPU2_Utilization_Percent << "," 
//                  << socInfo.CPU2_Frequency_MHz << ","
//                  << socInfo.CPU_Temperature_C << "," 
//                  << socInfo.GPU_Temperature_C << ","
//                  << camera0FPS << "," << camera0Queue << ","
//                  << camera1FPS << "," << camera1Queue << ","
//                  << algoFPS << "," << algoProcTime
//                  << "\n";
//     }

// private:
//     SystemProfilingConcrete& metricsSource_;

//     std::atomic<bool> running_;
//     std::thread       profilingThread_;
//     std::ofstream     csvFile_;
//     int               cameraCount_;

// };




//==================================================================

// #pragma once

// #include <thread>
// #include <atomic>
// #include <fstream>
// #include <iostream>
// #include <iomanip>
// #include <chrono>
// #include <vector>
// #include <string>
// #include <mutex>
// #include <condition_variable>
// #include "../SharedStructures/jetsonNanoInfo.h"
// #include "../../Stage_01/Interfaces/ISystemProfiling.h"

// #include <spdlog/spdlog.h>

// /**
//  * @class SystemProfilingFactory
//  * @brief Consumes metrics from an ISystemProfiling source (e.g. SystemCaptureFactory)
//  *        and logs them to CSV without adding extra computing load to the system.
//  *
//  * Architecture:
//  *  - A background thread periodically (e.g. once per second) queries the SoC, camera, 
//  *    and algorithm metrics from the metricsSource_.
//  *  - Writes these metrics to a CSV file.
//  */
// class SystemProfilingFactory {
// public:
//     /**
//      * @brief Constructor taking a reference to any ISystemProfiling implementer (like SystemCaptureFactory).
//      * @param metricsSource The source for SoC, camera, and algorithm metrics.
//      */
//    // Constructor that also takes how many cameras are in the system
//     explicit SystemProfilingFactory(ISystemProfiling& metricsSource, int cameraCount = 1)
//         : metricsSource_(metricsSource)
//         , running_(false)
//         , cameraCount_(cameraCount)
//     {}

//     /**
//      * @brief Starts profiling by opening a CSV file and launching the profiling thread.
//      * @param csvFilePath The path where metrics will be logged.
//      */
//     void startProfiling(const std::string& csvFilePath) {
//          spdlog::info("[SystemProfilingFactory] Start System profiling.");
//         csvFile_.open(csvFilePath, std::ios::out | std::ios::app);
//         if (!csvFile_.is_open()) {
//             throw std::runtime_error("[SystemProfilingFactory] Unable to open CSV file for profiling.");
//         }

//         // If file is empty, write the header
//         if (csvFile_.tellp() == 0) {
//             csvFile_ << "Timestamp,"
//                      << "RAM_In_Use_MB,Total_RAM_MB,"
//                      << "CPU1_Util,CPU1_Freq,CPU2_Util,CPU2_Freq,"
//                      // Add more CPU cores if needed...
//                      << "CPU_Temp,GPU_Temp,"
//                      << "Camera0_FPS,Camera0_Queue,"
//                      << "Camera1_FPS,Camera1_Queue,"
//                      << "Algorithm_FPS,Algorithm_ProcTime\n";
//         }

//         running_ = true;
//         profilingThread_ = std::thread(&SystemProfilingFactory::profilingLoop, this);
//     }

//     /**
//      * @brief Stops profiling, joins the thread, and closes the CSV file.
//      */
//     void stopProfiling() {
//         running_ = false;
//         if (profilingThread_.joinable()) {
//             profilingThread_.join();
//         }
//         if (csvFile_.is_open()) {
//             csvFile_.close();
//         }
//     }

// private:
//     /**
//      * @brief The background thread routine that periodically queries metrics and logs them.
//      */
//     void profilingLoop() {
//     spdlog::info("[SystemProfilingFactory] Start System profiling Loop.");
//     while (running_) {
//         std::this_thread::sleep_for(std::chrono::seconds(1));

//         // SoC metrics
//         auto SoCMetrics = metricsSource_.getSoCMetrics();

//         // Always query camera 0
//         auto [camera0FPS, camera0Queue] = metricsSource_.getCameraMetrics(0);

//         // Conditionally query camera 1
//         double camera1FPS = 0.0;
//         int camera1Queue  = 0;
//         if (cameraCount_ > 1) {
//             std::tie(camera1FPS, camera1Queue) = metricsSource_.getCameraMetrics(1);
//         }

//         // Algorithm metrics
//         auto [algoFPS, algoProcTime] = metricsSource_.getAlgorithmMetrics();

//         // Log them
//         logMetrics(SoCMetrics, camera0FPS, camera0Queue,
//                    camera1FPS, camera1Queue,
//                    algoFPS, algoProcTime);
//     }
// }


//     /**
//      * @brief Logs one line of metrics to the CSV file.
//      */
//     void logMetrics(const JetsonNanoInfo& socInfo,
//                     double camera0FPS, int camera0Queue,
//                     double camera1FPS, int camera1Queue,
//                     double algoFPS, double algoProcTime)
//     {
//         auto now = std::chrono::system_clock::now();
//         auto time = std::chrono::system_clock::to_time_t(now);

//         csvFile_ << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S") << ","
//                  // Example SoC fields
//                  << socInfo.RAM_In_Use_MB << "," << socInfo.Total_RAM_MB << ","
//                  << socInfo.CPU1_Utilization_Percent << "," << socInfo.CPU1_Frequency_MHz << ","
//                  << socInfo.CPU2_Utilization_Percent << "," << socInfo.CPU2_Frequency_MHz << ","
//                  << socInfo.CPU_Temperature_C << "," << socInfo.GPU_Temperature_C << ","
//                  // Cameras
//                  << camera0FPS << "," << camera0Queue << ","
//                  << camera1FPS << "," << camera1Queue << ","
//                  // Algorithm
//                  << algoFPS << "," << algoProcTime
//                  << "\n";
//     }

// private:
//     ISystemProfiling& metricsSource_;  ///< Source of metrics (likely a SystemCaptureFactory)
//     std::atomic<bool> running_;        ///< Control flag for the profiling thread
//     std::thread profilingThread_;      ///< Background thread for CSV logging
//     std::ofstream csvFile_;            ///< CSV file stream
//     int cameraCount_;
// };
