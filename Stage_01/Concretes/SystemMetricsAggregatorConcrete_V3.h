//SystemMetricsAggregatorConcrete_v3.h
// #pragma once

// #include <unordered_map>
// #include <fstream>
// #include <mutex>
// #include <iomanip>
// #include <sstream>
// #include "../Interfaces/ISystemMetricsAggregator.h"
// #include "../SharedStructures/allModulesStatcs.h"
// #include "../nlohmann/json.hpp"
// #include <spdlog/spdlog.h>

// using json = nlohmann::json;

// /**
//  * @class SystemMetricsAggregatorConcreteV2
//  * @brief Frame-centric metrics aggregator with thread-safe operations and CSV/JSON export.
//  * Camera thread calls beginFrame, algorithm thread calls mergeAlgorithm, and display thread
//  * calls mergeDisplay to flush a complete snapshot. SoC and power threads push data
//  * independently, with the latest values attached to each frame.
//  */
// class SystemMetricsAggregatorConcreteV2 : public ISystemMetricsAggregator {
// public:
//     // Constructor with configuration
//     explicit SystemMetricsAggregatorConcreteV2(const json& config)
//         : csvPath_(config.value("metrics_csv", "realtime_metrics_01.csv")),
//           jsonPath_(config.value("metrics_json", "realtime_metrics.ndjson")),
//           retentionWindow_(std::chrono::seconds(config.value("retention_window_sec", 120))) {}

//     // Frame-centric API
//     void beginFrame(uint64_t frameId, const CameraStats& stats) override;
//     void mergeAlgorithm(uint64_t frameId, const AlgorithmStats& stats) override;
//     void mergeDisplay(uint64_t frameId, const DisplayStats& stats) override;

//     // SoC and power updates
//     void pushPowerStats(const PowerStats& stats) override;
//     void pushSoCStats(const JetsonNanoInfo& stats) override;

//     // Generic metrics push (unused, stubbed)
//     void pushMetrics(
//         const std::chrono::system_clock::time_point&,
//         std::function<void(SystemMetricsSnapshot&)>) override {}

//     // Legacy interface stubs
//     void pushCameraStats(const CameraStats&) override {}
//     void pushAlgorithmStats(const AlgorithmStats&) override {}
//     void pushDisplayStats(const DisplayStats&) override {}

//     // Snapshot accessors
//     SystemMetricsSnapshot getLatestSnapshot() const override;
//     std::vector<SystemMetricsSnapshot> getAllSnapshots() const override;
//     SystemMetricsSnapshot getAggregatedAt(std::chrono::system_clock::time_point) const override {
//         return {};
//     }

//     // Export methods
//     void exportToCSV(const std::string& filePath) override;
//     void exportToJSON(const std::string& filePath) override;

//     // Configuration
//     void setCsvPath(const std::string& p) { csvPath_ = p; }
//     void setJsonPath(const std::string& p) { jsonPath_ = p; }
//     void setRetentionWindow(std::chrono::seconds window) { retentionWindow_ = window; }

// private:
//     struct PartialFrame {
//         CameraStats cam;
//         bool hasCam = false;
//         AlgorithmStats alg;
//         bool hasAlg = false;
//         DisplayStats disp;
//         bool hasDisp = false;
//     };

//     void finalizeFrame(uint64_t frameId, PartialFrame&& pf);
//     void appendSnapshotToCSV(const SystemMetricsSnapshot& snap);
//     void appendSnapshotToJSON(const SystemMetricsSnapshot& snap);
//     std::string formatTimestamp(const std::chrono::system_clock::time_point& tp) const;
//     void enforceRetentionPolicy();

//     mutable std::mutex mutex_;
//     std::unordered_map<uint64_t, PartialFrame> pending_;
//     std::vector<SystemMetricsSnapshot> history_;
//     PowerStats latestPower_;
//     JetsonNanoInfo latestSoC_;
//     std::string csvPath_;
//     std::string jsonPath_;
//     std::chrono::seconds retentionWindow_;
// };

// // Implementation
// inline void SystemMetricsAggregatorConcreteV2::beginFrame(uint64_t id, const CameraStats& s) {
//     if (!s.isValid()) {
//         spdlog::warn("[Aggregator] beginFrame({}): invalid CameraStats", id);
//         return;
//     }
//     std::lock_guard<std::mutex> lock(mutex_);
//     auto& pf = pending_[id];
//     pf.cam = s;
//     pf.hasCam = true;
// }

// inline void SystemMetricsAggregatorConcreteV2::mergeAlgorithm(uint64_t id, const AlgorithmStats& s) {
//     if (!s.isValid()) {
//         spdlog::warn("[Aggregator] mergeAlgorithm({}): invalid AlgorithmStats", id);
//         return;
//     }
//     std::lock_guard<std::mutex> lock(mutex_);
//     auto it = pending_.find(id);
//     if (it == pending_.end()) {
//         spdlog::warn("[Aggregator] mergeAlgorithm: frame {} not begun", id);
//         return;
//     }
//     it->second.alg = s;
//     it->second.hasAlg = true;
// }

// inline void SystemMetricsAggregatorConcreteV2::mergeDisplay(uint64_t id, const DisplayStats& s) {
//     if (!s.isValid()) {
//         spdlog::warn("[Aggregator] mergeDisplay({}): invalid DisplayStats", id);
//         return;
//     }
//     PartialFrame pf;
//     {
//         std::lock_guard<std::mutex> lock(mutex_);
//         auto it = pending_.find(id);
//         if (it == pending_.end()) {
//             spdlog::warn("[Aggregator] mergeDisplay: frame {} not begun", id);
//             return;
//         }
//         pf = std::move(it->second);
//         pf.disp = s;
//         pf.hasDisp = true;
//         pending_.erase(it);
//     }
//     finalizeFrame(id, std::move(pf));
// }

// inline void SystemMetricsAggregatorConcreteV2::pushPowerStats(const PowerStats& s) {
//     if (!s.isValid()) {
//         spdlog::warn("[Aggregator] pushPowerStats: invalid PowerStats");
//         return;
//     }
//     std::lock_guard<std::mutex> lock(mutex_);
//     latestPower_ = s;
// }

// inline void SystemMetricsAggregatorConcreteV2::pushSoCStats(const JetsonNanoInfo& s) {
//     if (!s.isValid()) {
//         spdlog::warn("[Aggregator] pushSoCStats: invalid JetsonNanoInfo");
//         return;
//     }
//     std::lock_guard<std::mutex> lock(mutex_);
//     latestSoC_ = s;
// }

// inline void SystemMetricsAggregatorConcreteV2::finalizeFrame(uint64_t id, PartialFrame&& pf) {
//     if (!(pf.hasCam && pf.hasAlg && pf.hasDisp)) {
//         spdlog::warn("[Aggregator] finalizeFrame({}): incomplete data (cam:{} alg:{} disp:{})",
//                      id, pf.hasCam, pf.hasAlg, pf.hasDisp);
//         return;
//     }
//     if (pf.cam.timestamp > pf.disp.timestamp || pf.alg.timestamp > pf.disp.timestamp) {
//         spdlog::warn("[Aggregator] Timestamp mismatch for frame {} (cam:{}, alg:{}, disp:{})",
//                      id, formatTimestamp(pf.cam.timestamp), formatTimestamp(pf.alg.timestamp),
//                      formatTimestamp(pf.disp.timestamp));
//         return;
//     }

//     SystemMetricsSnapshot snap(pf.cam.timestamp);
//     snap.frameId = pf.cam.frameNumber;
//     snap.cameraStats = pf.cam;
//     snap.algorithmStats = pf.alg;
//     snap.displayStats = pf.disp;
//     snap.socInfo = latestSoC_;
//     snap.powerStats = latestPower_;
//     snap.processingLatencyMs = pf.alg.inferenceTimeMs;
//     snap.displayLatencyMs = pf.disp.renderTimeMs;
//     snap.endToEndLatencyMs = std::chrono::duration<double, std::milli>(
//         pf.disp.timestamp - pf.cam.timestamp).count();
//     snap.joulesPerFrame = latestPower_.totalPower() * (pf.cam.fps > 0.0 ? 1.0 / pf.cam.fps : 0.0);

//     if (!snap.isValid()) {
//         spdlog::warn("[Aggregator] Invalid snapshot for frame {}", id);
//         return;
//     }

//     {
//         std::lock_guard<std::mutex> lock(mutex_);
//         history_.push_back(snap);
//         enforceRetentionPolicy();
//     }
//     appendSnapshotToCSV(snap);
//     appendSnapshotToJSON(snap);
// }

// inline void SystemMetricsAggregatorConcreteV2::appendSnapshotToCSV(const SystemMetricsSnapshot& snap) {
//     std::ofstream file(csvPath_, std::ios::app);
//     if (!file) {
//         spdlog::error("[Aggregator] Cannot open {}", csvPath_);
//         return;
//     }
//     static bool headerWritten = false;
//     if (!headerWritten) {
//         file << "Timestamp,FrameId,FrameNumber,FPS,FrameWidth,FrameHeight,FrameSize,"
//              << "InferenceTimeMs,ConfidenceScore,AlgorithmFPS,AvgProcTimeMs,TotalProcTimeMs,GPUFreeMemoryMB,GPUTotalMemoryMB,CudaKernelTimeMs,"
//              << "DisplayLatencyMs,DroppedFrames,RenderTimeMs,ProcessingLatencyMs,DisplayLatencyMs,EndToEndLatencyMs,JoulesPerFrame,"
//              << "RAM_In_Use_MB,Total_RAM_MB,LFB_Size_MB,Block_Max_MB,SWAP_In_Use_MB,Total_SWAP_MB,Cached_MB,"
//              << "used_IRAM_kB,total_IRAM_kB,lfb_kB,"
//              << "CPU1_Utilization_Percent,CPU1_Frequency_MHz,CPU2_Utilization_Percent,CPU2_Frequency_MHz,"
//              << "CPU3_Utilization_Percent,CPU3_Frequency_MHz,CPU4_Utilization_Percent,CPU4_Frequency_MHz,"
//              << "EMC_Frequency_Percent,GR3D_Frequency_Percent,"
//              << "PLL_Temperature_C,CPU_Temperature_C,PMIC_Temperature_C,GPU_Temperature_C,AO_Temperature_C,Thermal_Temperature_C,"
//              << "PowerTotalW,PowerAverageW,PowerSensor0W,PowerSensor0V,PowerSensor0A,PowerSensor1W,PowerSensor1V,PowerSensor1A,"
//              << "PowerSensor2W,PowerSensor2V,PowerSensor2A,PowerSensor3W,PowerSensor3V,PowerSensor3A\n";
//         headerWritten = true;
//     }
//     file << formatTimestamp(snap.timestamp) << "," << snap.frameId << ","
//          << snap.cameraStats.frameNumber << "," << snap.cameraStats.fps << ","
//          << snap.cameraStats.frameWidth << "," << snap.cameraStats.frameHeight << ","
//          << snap.cameraStats.frameSize << ","
//          << snap.algorithmStats.inferenceTimeMs << "," << snap.algorithmStats.confidenceScore << ","
//          << snap.algorithmStats.fps << "," << snap.algorithmStats.avgProcTimeMs << ","
//          << snap.algorithmStats.totalProcTimeMs << ","
//          << snap.algorithmStats.gpuFreeMemory / (1024.0 * 1024.0) << ","
//          << snap.algorithmStats.gpuTotalMemory / (1024.0 * 1024.0) << ","
//          << snap.algorithmStats.cudaKernelTimeMs << ","
//          << snap.displayStats.latencyMs << "," << snap.displayStats.droppedFrames << ","
//          << snap.displayStats.renderTimeMs << "," << snap.processingLatencyMs << ","
//          << snap.displayLatencyMs << "," << snap.endToEndLatencyMs << "," << snap.joulesPerFrame << ","
//          << snap.socInfo.RAM_In_Use_MB << "," << snap.socInfo.Total_RAM_MB << ","
//          << snap.socInfo.LFB_Size_MB << "," << snap.socInfo.Block_Max_MB << ","
//          << snap.socInfo.SWAP_In_Use_MB << "," << snap.socInfo.Total_SWAP_MB << ","
//          << snap.socInfo.Cached_MB << ","
//          << snap.socInfo.used_IRAM_kB << "," << snap.socInfo.total_IRAM_kB << "," << snap.socInfo.lfb_kB << ","
//          << snap.socInfo.CPU1_Utilization_Percent << "," << snap.socInfo.CPU1_Frequency_MHz << ","
//          << snap.socInfo.CPU2_Utilization_Percent << "," << snap.socInfo.CPU2_Frequency_MHz << ","
//          << snap.socInfo.CPU3_Utilization_Percent << "," << snap.socInfo.CPU3_Frequency_MHz << ","
//          << snap.socInfo.CPU4_Utilization_Percent << "," << snap.socInfo.CPU4_Frequency_MHz << ","
//          << snap.socInfo.EMC_Frequency_Percent << "," << snap.socInfo.GR3D_Frequency_Percent << ","
//          << snap.socInfo.PLL_Temperature_C << "," << snap.socInfo.CPU_Temperature_C << ","
//          << snap.socInfo.PMIC_Temperature_C << "," << snap.socInfo.GPU_Temperature_C << ","
//          << snap.socInfo.AO_Temperature_C << "," << snap.socInfo.Thermal_Temperature_C << ","
//          << snap.powerStats.totalPower() << "," << snap.powerStats.averagePower() << ","
//          << snap.powerStats.sensorPower(0) << "," << (snap.powerStats.sensorCount() > 0 ? snap.powerStats.voltages[0] : 0.0) << ","
//          << (snap.powerStats.sensorCount() > 0 ? snap.powerStats.currents[0] : 0.0) << ","
//          << snap.powerStats.sensorPower(1) << "," << (snap.powerStats.sensorCount() > 1 ? snap.powerStats.voltages[1] : 0.0) << ","
//          << (snap.powerStats.sensorCount() > 1 ? snap.powerStats.currents[1] : 0.0) << ","
//          << snap.powerStats.sensorPower(2) << "," << (snap.powerStats.sensorCount() > 2 ? snap.powerStats.voltages[2] : 0.0) << ","
//          << (snap.powerStats.sensorCount() > 2 ? snap.powerStats.currents[2] : 0.0) << ","
//          << snap.powerStats.sensorPower(3) << "," << (snap.powerStats.sensorCount() > 3 ? snap.powerStats.voltages[3] : 0.0) << ","
//          << (snap.powerStats.sensorCount() > 3 ? snap.powerStats.currents[3] : 0.0) << "\n";
// }

// inline void SystemMetricsAggregatorConcreteV2::appendSnapshotToJSON(const SystemMetricsSnapshot& snap) {
//     std::ofstream file(jsonPath_, std::ios::app);
//     if (!file) {
//         spdlog::error("[Aggregator] Cannot open {}", jsonPath_);
//         return;
//     }
//     file << snap.toJson().dump() << "\n";
// }

// inline std::string SystemMetricsAggregatorConcreteV2::formatTimestamp(
//     const std::chrono::system_clock::time_point& tp) const {
//     auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(tp.time_since_epoch()) % 1000;
//     auto timeT = std::chrono::system_clock::to_time_t(tp);
//     std::ostringstream ss;
//     {
//         std::lock_guard<std::mutex> lock(mutex_);
//         ss << std::put_time(std::localtime(&timeT), "%Y-%m-%d %H:%M:%S") << "."
//            << std::setfill('0') << std::setw(3) << ms.count();
//     }
//     return ss.str();
// }

// inline void SystemMetricsAggregatorConcreteV2::enforceRetentionPolicy() {
//     if (retentionWindow_ <= std::chrono::seconds(0)) return;
//     auto cutoff = std::chrono::system_clock::now() - retentionWindow_;
//     history_.erase(
//         std::remove_if(history_.begin(), history_.end(),
//                        [&cutoff](const auto& snap) { return snap.timestamp < cutoff; }),
//         history_.end());
// }

// inline void SystemMetricsAggregatorConcreteV2::exportToCSV(const std::string& filePath) {
//     std::vector<SystemMetricsSnapshot> copy;
//     {
//         std::lock_guard<std::mutex> lock(mutex_);
//         copy = history_;
//     }
//     try {
//         std::ofstream file(filePath);
//         if (!file) throw std::runtime_error("Failed to open CSV file: " + filePath);
//         file << "Timestamp,FrameId,FrameNumber,FPS,FrameWidth,FrameHeight,FrameSize,"
//              << "InferenceTimeMs,ConfidenceScore,AlgorithmFPS,AvgProcTimeMs,TotalProcTimeMs,GPUFreeMemoryMB,GPUTotalMemoryMB,CudaKernelTimeMs,"
//              << "DisplayLatencyMs,DroppedFrames,RenderTimeMs,ProcessingLatencyMs,DisplayLatencyMs,EndToEndLatencyMs,JoulesPerFrame,"
//              << "RAM_In_Use_MB,Total_RAM_MB,LFB_Size_MB,Block_Max_MB,SWAP_In_Use_MB,Total_SWAP_MB,Cached_MB,"
//              << "used_IRAM_kB,total_IRAM_kB,lfb_kB,"
//              << "CPU1_Utilization_Percent,CPU1_Frequency_MHz,CPU2_Utilization_Percent,CPU2_Frequency_MHz,"
//              << "CPU3_Utilization_Percent,CPU3_Frequency_MHz,CPU4_Utilization_Percent,CPU4_Frequency_MHz,"
//              << "EMC_Frequency_Percent,GR3D_Frequency_Percent,"
//              << "PLL_Temperature_C,CPU_Temperature_C,PMIC_Temperature_C,GPU_Temperature_C,AO_Temperature_C,Thermal_Temperature_C,"
//              << "PowerTotalW,PowerAverageW,PowerSensor0W,PowerSensor0V,PowerSensor0A,PowerSensor1W,PowerSensor1V,PowerSensor1A,"
//              << "PowerSensor2W,PowerSensor2V,PowerSensor2A,PowerSensor3W,PowerSensor3V,PowerSensor3A\n";
//         for (const auto& snap : copy) {
//             file << formatTimestamp(snap.timestamp) << "," << snap.frameId << ","
//                  << snap.cameraStats.frameNumber << "," << snap.cameraStats.fps << ","
//                  << snap.cameraStats.frameWidth << "," << snap.cameraStats.frameHeight << ","
//                  << snap.cameraStats.frameSize << ","
//                  << snap.algorithmStats.inferenceTimeMs << "," << snap.algorithmStats.confidenceScore << ","
//                  << snap.algorithmStats.fps << "," << snap.algorithmStats.avgProcTimeMs << ","
//                  << snap.algorithmStats.totalProcTimeMs << ","
//                  << snap.algorithmStats.gpuFreeMemory / (1024.0 * 1024.0) << ","
//                  << snap.algorithmStats.gpuTotalMemory / (1024.0 * 1024.0) << ","
//                  << snap.algorithmStats.cudaKernelTimeMs << ","
//                  << snap.displayStats.latencyMs << "," << snap.displayStats.droppedFrames << ","
//                  << snap.displayStats.renderTimeMs << "," << snap.processingLatencyMs << ","
//                  << snap.displayLatencyMs << "," << snap.endToEndLatencyMs << "," << snap.joulesPerFrame << ","
//                  << snap.socInfo.RAM_In_Use_MB << "," << snap.socInfo.Total_RAM_MB << ","
//                  << snap.socInfo.LFB_Size_MB << "," << snap.socInfo.Block_Max_MB << ","
//                  << snap.socInfo.SWAP_In_Use_MB << "," << snap.socInfo.Total_SWAP_MB << ","
//                  << snap.socInfo.Cached_MB << ","
//                  << snap.socInfo.used_IRAM_kB << "," << snap.socInfo.total_IRAM_kB << "," << snap.socInfo.lfb_kB << ","
//                  << snap.socInfo.CPU1_Utilization_Percent << "," << snap.socInfo.CPU1_Frequency_MHz << ","
//                  << snap.socInfo.CPU2_Utilization_Percent << "," << snap.socInfo.CPU2_Frequency_MHz << ","
//                  << snap.socInfo.CPU3_Utilization_Percent << "," << snap.socInfo.CPU3_Frequency_MHz << ","
//                  << snap.socInfo.CPU4_Utilization_Percent << "," << snap.socInfo.CPU4_Frequency_MHz << ","
//                  << snap.socInfo.EMC_Frequency_Percent << "," << snap.socInfo.GR3D_Frequency_Percent << ","
//                  << snap.socInfo.PLL_Temperature_C << "," << snap.socInfo.CPU_Temperature_C << ","
//                  << snap.socInfo.PMIC_Temperature_C << "," << snap.socInfo.GPU_Temperature_C << ","
//                  << snap.socInfo.AO_Temperature_C << "," << snap.socInfo.Thermal_Temperature_C << ","
//                  << snap.powerStats.totalPower() << "," << snap.powerStats.averagePower() << ","
//                  << snap.powerStats.sensorPower(0) << "," << (snap.powerStats.sensorCount() > 0 ? snap.powerStats.voltages[0] : 0.0) << ","
//                  << (snap.powerStats.sensorCount() > 0 ? snap.powerStats.currents[0] : 0.0) << ","
//                  << snap.powerStats.sensorPower(1) << "," << (snap.powerStats.sensorCount() > 1 ? snap.powerStats.voltages[1] : 0.0) << ","
//                  << (snap.powerStats.sensorCount() > 1 ? snap.powerStats.currents[1] : 0.0) << ","
//                  << snap.powerStats.sensorPower(2) << "," << (snap.powerStats.sensorCount() > 2 ? snap.powerStats.voltages[2] : 0.0) << ","
//                  << (snap.powerStats.sensorCount() > 2 ? snap.powerStats.currents[2] : 0.0) << ","
//                  << snap.powerStats.sensorPower(3) << "," << (snap.powerStats.sensorCount() > 3 ? snap.powerStats.voltages[3] : 0.0) << ","
//                  << (snap.powerStats.sensorCount() > 3 ? snap.powerStats.currents[3] : 0.0) << "\n";
//         }
//     } catch (const std::exception& e) {
//         spdlog::error("CSV export failed: {}", e.what());
//         throw;
//     }
// }

// inline void SystemMetricsAggregatorConcreteV2::exportToJSON(const std::string& filePath) {
//     std::vector<SystemMetricsSnapshot> copy;
//     {
//         std::lock_guard<std::mutex> lock(mutex_);
//         copy = history_;
//     }
//     try {
//         json j = json::array();
//         for (const auto& snap : copy) {
//             j.push_back(snap.toJson());
//         }
//         std::ofstream file(filePath);
//         if (!file) throw std::runtime_error("Failed to open JSON file: " + filePath);
//         file << j.dump(4);
//     } catch (const std::exception& e) {
//         spdlog::error("JSON export failed: {}", e.what());
//         throw;
//     }
// }

// inline SystemMetricsSnapshot SystemMetricsAggregatorConcreteV2::getLatestSnapshot() const {
//     std::lock_guard<std::mutex> lock(mutex_);
//     return history_.empty() ? SystemMetricsSnapshot(std::chrono::system_clock::now()) : history_.back();
// }

// inline std::vector<SystemMetricsSnapshot> SystemMetricsAggregatorConcreteV2::getAllSnapshots() const {
//     std::lock_guard<std::mutex> lock(mutex_);
//     return history_;
// }

// //#endif // SYSTEM_METRICS_AGGREGATOR_CONCRETE_V3_H

//====================================================================================================================
//SystemMetricsAggregatorConcrete_v3.h - Final Version Tested
//========================================================================================================
#pragma 
// Set the active level to debug before including spdlog
#define SPDLOG_ACTIVE_LEVEL SPDLOG_LEVEL_DEBUG

#include <unordered_map>
#include <fstream>
#include <mutex>
#include <iomanip>
#include <sstream>
#include <condition_variable>
#include "../Interfaces/ISystemMetricsAggregator.h"
#include "../SharedStructures/allModulesStatcs.h"
#include "../SharedStructures/AggregatorConfig.h"
#include "../nlohmann/json.hpp"
#include <spdlog/spdlog.h>

using json = nlohmann::json;

/**
 * @class SystemMetricsAggregatorConcreteV2
 * @brief Frame-centric metrics aggregator with thread-safe operations and CSV/JSON export.
 * Camera thread calls beginFrame, algorithm thread calls mergeAlgorithm, and display thread
 * calls mergeDisplay to flush a complete snapshot. SoC and power threads push data
 * independently, with the latest values attached to each frame.
 */
class SystemMetricsAggregatorConcreteV2 : public ISystemMetricsAggregator {
private:
     struct PendingFrame {
        CameraStats cam;
        AlgorithmStats alg;
        DisplayStats disp;
        JetsonNanoInfo soc;
        PowerStats power;
        bool hasCam = false;
        bool hasAlg = false;
        bool hasDisp = false;
        bool hasSoC = false;
        bool hasPower = false;
    };
public:
    // Constructor with configuration
    explicit SystemMetricsAggregatorConcreteV2(const json& config)
        : csvPath_(config.value("metrics_csv", "realtime_metrics_01.csv")),
          jsonPath_(config.value("metrics_json", "realtime_metrics.ndjson")),
          retentionWindow_(std::chrono::seconds(config.value("retention_window_sec", 120))) 
          {
            config_.expectsPower = config.value("expectsPower", false);
            spdlog::debug("[Aggregator Constructor] expectsPower={}", config_.expectsPower);
    
          }

    ~SystemMetricsAggregatorConcreteV2() {
            forceFlushBatch(); // Ensure all snapshots are flushed on shutdown
        }
    // Frame-centric API
    void beginFrame(uint64_t frameId, const CameraStats& stats) override;
    void mergeAlgorithm(uint64_t frameId, const AlgorithmStats& stats) override;
    void mergeDisplay(uint64_t frameId, const DisplayStats& stats) override;

    // New methods for SoC and power updates
    void mergeSoC       (uint64_t frameId, const JetsonNanoInfo& stats) override;
    void mergePower     (uint64_t frameId, const PowerStats& stats) override;

    void finalizeFrame(uint64_t id, PendingFrame&& pf); // Updated to take PendingFrame
    


    // To be Removed
    //void mergeSoC(uint64_t id, const JetsonNanoInfo& s) override;
    //void mergePower(uint64_t id, const PowerStats& s) override;
    
    void logFrame(uint64_t id);


    // SoC and power updates
    void pushPowerStats(const PowerStats& stats) override;
    void pushSoCStats(const JetsonNanoInfo& stats) override;

    // Generic metrics push (unused, stubbed)
    void pushMetrics(
        const std::chrono::system_clock::time_point&,
        std::function<void(SystemMetricsSnapshot&)>) override {}

    // Legacy interface stubs
    void pushCameraStats(const CameraStats&) override {}
    void pushAlgorithmStats(const AlgorithmStats&) override {}
    void pushDisplayStats(const DisplayStats&) override {}

    // Snapshot accessors
    SystemMetricsSnapshot getLatestSnapshot() const override;
    std::vector<SystemMetricsSnapshot> getAllSnapshots() const override;
    SystemMetricsSnapshot getAggregatedAt(std::chrono::system_clock::time_point) const override {
        return {};
    }

    // Export methods
    void exportToCSV(const std::string& filePath) override;
    void exportToJSON(const std::string& filePath) override;

    // Configuration
    void setCsvPath(const std::string& p) { csvPath_ = p; }
    void setJsonPath(const std::string& p) { jsonPath_ = p; }
    void setRetentionWindow(std::chrono::seconds window) { retentionWindow_ = window; }

     // Optional: Call this to force flush (e.g., on shutdown)
    void forceFlushBatch() {
        flushBatchBuffer();
    }

private:

    //void finalizeFrame(uint64_t frameId, PendingFrame&& pf);
    void appendSnapshotToCSV(const SystemMetricsSnapshot& snap);
    void appendSnapshotToJSON(const SystemMetricsSnapshot& snap);
    std::string formatTimestamp(const std::chrono::system_clock::time_point& tp) const;
    void enforceRetentionPolicy();

    mutable std::mutex mutex_;
    std::mutex cvMutex_;
    std::condition_variable cv_;
    
    std::unordered_map<uint64_t, PendingFrame> pending_; // Use PendingFrame
    std::unordered_map<uint64_t, bool> frameStarted_;
    std::vector<SystemMetricsSnapshot> history_;

    std::vector<SystemMetricsSnapshot> batchBuffer_; // Batch buffer for snapshots
    std::mutex batchMutex_; // Protects batchBuffer_

    PowerStats latestPower_;
    JetsonNanoInfo latestSoC_;
    std::string csvPath_;
    std::string jsonPath_;
    std::chrono::seconds retentionWindow_;


    AggregatorConfig config_;
    std::ofstream ofs_;

    

   static constexpr size_t BATCH_SIZE_LIMIT = 100; // Flush after 100 snapshots

// Helper function to flush batch buffer
   // Helper function to flush batch buffer
    void flushBatchBuffer() {
        std::vector<SystemMetricsSnapshot> snapshots;
        {
            std::lock_guard<std::mutex> batchLock(batchMutex_);
            if (batchBuffer_.empty()) {
                return;
            }
            snapshots = std::move(batchBuffer_);
            batchBuffer_.clear();
        }

        {
            std::lock_guard<std::mutex> lock(mutex_);
            history_.insert(history_.end(), 
                          std::make_move_iterator(snapshots.begin()),
                          std::make_move_iterator(snapshots.end()));
            enforceRetentionPolicy();
        }

        for (auto& snap : snapshots) {
            appendSnapshotToCSV(snap);
            appendSnapshotToJSON(snap);
        }
        spdlog::debug("[Aggregator] Flushed {} batched snapshots", snapshots.size());
    }



};

//====================================================================================================
// // Implementation
// inline void SystemMetricsAggregatorConcreteV2::beginFrame(uint64_t id, const CameraStats& s) {
//     if (!s.isValid()) {
//         // Log a warning if the CameraStats is invalid
//               spdlog::warn("[Aggregator] beginFrame({}): invalid CameraStats (fps={}, timestamp={})", 
//                      id, s.fps, formatTimestamp(s.timestamp));

//         // spdlog::warn("[Aggregator] beginFrame({}): invalid CameraStats (fps={}, timestamp={})",
//         //      id, s.fps, formatTimestamp(s.timestamp));

//        // return;
//     }
   
//     // Optional: log only for first few frames
//     if (id < 2 || s.fps < 1.0) {
//         spdlog::debug("[Aggregator] beginFrame({}): first frame or low FPS accepted. ts={}", id, formatTimestamp(s.timestamp));
//     }


    
//     //auto now = s.timestamp; // ? Use the real captureTime
//     // spdlog::info("[DataConcrete] Camera metrics collection for frame {} at {}.",
//     //                       s.frameNumber, formatTimestamp(now));
            
                  
//     std::lock_guard<std::mutex> lock(mutex_);
//     auto& pf = pending_[id]; // Creates or accesses PendingFrame
//     pf.cam = s;
//     pf.hasCam = true;
//     {
//         std::lock_guard<std::mutex> cvLock(cvMutex_);
//         frameStarted_[id] = true;
//     }
//     cv_.notify_all();

//     // Prune old frames to prevent memory growth
//     {
//         std::lock_guard<std::mutex> lock(mutex_); // Already locked, but explicit for clarity
//         std::lock_guard<std::mutex> cvLock(cvMutex_);
//         auto now = std::chrono::system_clock::now();
//         constexpr std::chrono::seconds maxAge(5); // 5 seconds
//         constexpr size_t maxPendingFrames = 2000; // Size limit

//         // Iterate over pending_ to remove stale frames
//         for (auto it = pending_.begin(); it != pending_.end();) {
//             if (it->second.hasCam && 
//                 std::chrono::duration_cast<std::chrono::seconds>(now - it->second.cam.timestamp).count() > maxAge.count()) {
//                 spdlog::debug("[Aggregator] Pruned stale frame {} (age > {}s)", it->first, maxAge.count());
//                 frameStarted_.erase(it->first); // Remove from frameStarted_
//                 it = pending_.erase(it); // Remove from pending_ and advance iterator
//             } else {
//                 ++it; // Move to next frame
//             }
//         }

//         // Enforce size limit if still too many frames
//         while (pending_.size() > maxPendingFrames) {
//             auto oldest = pending_.begin();
//             spdlog::debug("[Aggregator] Pruned oldest frame {} (size limit exceeded: {} > {})", 
//                           oldest->first, pending_.size(), maxPendingFrames);
//             frameStarted_.erase(oldest->first);
//             pending_.erase(oldest);
//         }
//     }
// }
//==================================================================================================================
// In SystemMetricsAggregatorConcrete_V3.h, replace the beginFrame method:
inline void SystemMetricsAggregatorConcreteV2::beginFrame(uint64_t id, const CameraStats& s) {
    if (!s.isValid()) {
        spdlog::warn("[Aggregator] beginFrame({}): invalid CameraStats (fps={}, timestamp={})", 
                     id, s.fps, formatTimestamp(s.timestamp));
        return;
    }
    
    // Optional: log only for first few frames
    if (id < 2 || s.fps < 1.0) {
        spdlog::debug("[Aggregator] beginFrame({}): first frame or low FPS accepted. ts={}", 
                     id, formatTimestamp(s.timestamp));
    }

    std::unique_lock<std::mutex> lock(mutex_);
    auto& pf = pending_[id]; // Creates or accesses PendingFrame
    pf.cam = s;
    pf.hasCam = true;
    
    {
        std::lock_guard<std::mutex> cvLock(cvMutex_);
        frameStarted_[id] = true;
    }
    cv_.notify_all();
    lock.unlock(); // Release lock early

    // Prune old frames to prevent memory growth
    auto now = std::chrono::system_clock::now();
    constexpr std::chrono::seconds maxAge(5); // 5 seconds
    constexpr size_t maxPendingFrames = 2000; // Size limit

    std::unique_lock<std::mutex> pruneLock(mutex_);
    std::lock_guard<std::mutex> cvLock(cvMutex_);
    
    // Iterate over pending_ to remove stale frames
    for (auto it = pending_.begin(); it != pending_.end();) {
        if (it->second.hasCam && 
            std::chrono::duration_cast<std::chrono::seconds>(now - it->second.cam.timestamp).count() > maxAge.count()) {
            spdlog::debug("[Aggregator] Pruned stale frame {} (age > {}s)", it->first, maxAge.count());
            frameStarted_.erase(it->first); // Remove from frameStarted_
            it = pending_.erase(it); // Remove from pending_ and advance iterator
        } else {
            ++it; // Move to next frame
        }
    }

    // Enforce size limit if still too many frames
    while (pending_.size() > maxPendingFrames) {
        auto oldest = pending_.begin();
        spdlog::debug("[Aggregator] Pruned oldest frame {} (size limit exceeded: {} > {})", 
                      oldest->first, pending_.size(), maxPendingFrames);
        frameStarted_.erase(oldest->first);
        pending_.erase(oldest);
    }
}
//==================================================================================================================




// Implementation
inline void SystemMetricsAggregatorConcreteV2::mergeAlgorithm(uint64_t id, const AlgorithmStats& s) {

    if (!s.isValid()) {
        spdlog::warn("[Aggregator] mergeAlgorithm({}): invalid AlgorithmStats (timestamp={}, inferenceTimeMs={:.2f}, fps={:.2f})",
                     id, s.timestamp.time_since_epoch().count(), s.inferenceTimeMs, s.fps);
        //return;
    }
    std::unique_lock<std::mutex> cvLock(cvMutex_);
 //   cv_.wait_for(cvLock, std::chrono::milliseconds(1000), [this, id] { return frameStarted_.count(id) > 0 && frameStarted_[id]; });



    if (!cv_.wait_for(cvLock, std::chrono::milliseconds(1000), [this, id] { return frameStarted_.count(id) > 0 && frameStarted_[id]; })) {
            spdlog::warn("[Aggregator] mergeAlgorithm({}): beginFrame not yet called", id);
            return;
        }


    // if (!frameStarted_[id]) {
    //     spdlog::warn("[Aggregator] mergeAlgorithm({}): frame not begun", id);
    //     return;
    // }

    std::unique_lock<std::mutex> lock(mutex_);
    auto it = pending_.find(id);
    if (it == pending_.end()) {
        spdlog::warn("[Aggregator] mergeAlgorithm({}): frame not found in pending_", id);
        return;
    }

    
    //     // Optionally store partial data
    //     it->second.alg = s;
    //     it->second.hasAlg = true;
    //     spdlog::debug("[Aggregator] mergeAlgorithm({}): stored partial AlgorithmStats despite invalidity", id);
    //     return;
    // }

    it->second.alg = s;
    it->second.hasAlg = true;
    spdlog::debug("[Aggregator] mergeAlgorithm({}): merged, valid={}", id, s.isValid());
    spdlog::debug("[Aggregator] mergeAlgorithm({}): successfully merged AlgorithmStats", id);
}


inline void SystemMetricsAggregatorConcreteV2::mergeDisplay(uint64_t id, const DisplayStats& s) {
    if (!s.isValid()) {
        spdlog::warn("[Aggregator] mergeDisplay({}): invalid DisplayStats (latencyMs={:.2f}, renderTimeMs={:.2f})",
                     id, s.latencyMs, s.renderTimeMs);
        spdlog::warn("[Aggregator] mergeDisplay({}): invalid DisplayStats", id);
        //return;
    }

    std::unique_lock<std::mutex> cvLock(cvMutex_);
     if (!cv_.wait_for(cvLock, std::chrono::milliseconds(1000), [this, id] {
                return frameStarted_.count(id) > 0 && frameStarted_[id];
            })) {
            spdlog::warn("[Aggregator] mergeDisplay({}): beginFrame not yet called", id);
            return;
        }

    

    std::unique_lock<std::mutex> lock(mutex_);
    auto it = pending_.find(id);
    if (it == pending_.end()) {
        spdlog::warn("[Aggregator] mergeDisplay({}): frame not found in pending_", id);
        return;
    }
    
        it->second.disp = s;
    it->second.hasDisp = true;
    spdlog::debug("[Aggregator] mergeDisplay({}): display stats updated", id);
    spdlog::debug("[Aggregator] mergeDisplay({}): successfully merged DisplayStats (valid={})", id, s.isValid());
}



inline void SystemMetricsAggregatorConcreteV2::mergeSoC(uint64_t id, const JetsonNanoInfo& s) {
    if (!s.isValid()) {
        spdlog::warn("[Aggregator] mergeSoC({}): invalid SoCStats (cpuUsage={})", id, s.CPU1_Utilization_Percent);
        //return;
    }
    std::unique_lock<std::mutex> cvLock(cvMutex_);
    cv_.wait_for(cvLock, std::chrono::milliseconds(1000), [this, id] { return frameStarted_[id]; });
    if (!frameStarted_[id]) {
        spdlog::warn("[Aggregator] mergeSoC({}): frame not begun", id);
        return;
    }

    std::unique_lock<std::mutex> lock(mutex_);
    auto it = pending_.find(id);
    if (it == pending_.end()) {
        spdlog::warn("[Aggregator] mergeSoC: frame {} not begun", id);
        return;
    }
    if (it->second.hasSoC) {
        spdlog::warn("[Aggregator] mergeSoC: frame {} already has SoC data", id);
        return;
    }
    it->second.soc = s;
    it->second.hasSoC = true;
    spdlog::debug("[Aggregator] mergeSoC({}): merged SoCStats (cpuUsage={:.2f}, gpuUsage={:.2f})",
                  id, s.CPU1_Utilization_Percent, s.GR3D_Frequency_Percent);
}


inline void SystemMetricsAggregatorConcreteV2::mergePower(uint64_t id, const PowerStats& s) {
    if (!s.isValid() || !config_.expectsPower) {
        spdlog::warn("[Aggregator] mergePower({}): invalid PowerStats or power not expected (powerWatts={:.2f})",
                     id, s.totalPower());
       // return;
    }

    std::unique_lock<std::mutex> cvLock(cvMutex_);
    cv_.wait_for(cvLock, std::chrono::milliseconds(1000), [this, id] { return frameStarted_[id]; });
    if (!frameStarted_[id]) {
        spdlog::warn("[Aggregator] mergePower({}): frame not begun", id);
        return;
    }

    std::unique_lock<std::mutex> lock(mutex_);
    auto it = pending_.find(id);
    if (it == pending_.end()) {
        spdlog::warn("[Aggregator] mergePower({}): frame not found in pending_", id);
        return;
    }

    it->second.power = s;
    it->second.hasPower = true;
    spdlog::debug("[Aggregator] mergePower({}): merged PowerStats (totalPower={:.2f}, sensorCount={})",
                  id, s.totalPower(), s.sensorCount());

    // Move frame out of pending_ and finalize
    PendingFrame pf = std::move(it->second);
    pending_.erase(it);
    frameStarted_.erase(id);
    cv_.notify_all();
    finalizeFrame(id, std::move(pf));
}


inline void SystemMetricsAggregatorConcreteV2::finalizeFrame(uint64_t id, PendingFrame&& pf) {
    if (!(pf.hasCam || pf.hasAlg || pf.hasDisp || pf.hasSoC || pf.hasPower)) {
        spdlog::warn("[Aggregator] finalizeFrame({}): no valid data (cam:{} alg:{} disp:{} soc:{} power:{})",
                     id, pf.hasCam, pf.hasAlg, pf.hasDisp, pf.hasSoC, pf.hasPower);
        return;
    }

    SystemMetricsSnapshot snap(pf.hasCam ? pf.cam.timestamp : std::chrono::system_clock::now());
    snap.frameId = pf.hasCam ? pf.cam.frameNumber : 0;
    if (pf.hasCam) snap.cameraStats = pf.cam;
    if (pf.hasAlg) snap.algorithmStats = pf.alg;
    if (pf.hasDisp) snap.displayStats = pf.disp;
    if (pf.hasSoC) snap.socInfo = pf.soc;
    if (pf.hasPower) snap.powerStats = pf.power;
    if (pf.hasCam && pf.hasAlg) snap.processingLatencyMs = pf.alg.inferenceTimeMs;
    if (pf.hasDisp) snap.displayLatencyMs = pf.disp.renderTimeMs;
    if (pf.hasCam && pf.hasDisp) snap.endToEndLatencyMs = std::chrono::duration<double, std::milli>(pf.disp.timestamp - pf.cam.timestamp).count();
    if (pf.hasCam && pf.hasPower) snap.joulesPerFrame = pf.power.totalPower() * (pf.cam.fps > 0.0 ? 1.0 / pf.cam.fps : 0.0);

    if (!snap.isValid()) {
        spdlog::warn("[Aggregator] finalizeFrame({}): invalid snapshot, partial data (cam:{} alg:{} disp:{} soc:{} power:{})",
                     id, pf.hasCam, pf.hasAlg, pf.hasDisp, pf.hasSoC, pf.hasPower);
        return;
    }

    {
        std::lock_guard<std::mutex> batchLock(batchMutex_);
        batchBuffer_.push_back(std::move(snap));
        spdlog::debug("[Aggregator] finalizeFrame({}): added snapshot to batch (buffer size: {})", id, batchBuffer_.size());
        if (batchBuffer_.size() >= BATCH_SIZE_LIMIT) {
            flushBatchBuffer();
        }
    }
}

inline void SystemMetricsAggregatorConcreteV2::logFrame(uint64_t id) {
    std::lock_guard<std::mutex> lock(mutex_);
    std::lock_guard<std::mutex> cvLock(cvMutex_);
    auto it = pending_.find(id);
    if (it == pending_.end()) {
        spdlog::warn("[Aggregator] logFrame({}): frame not found", id);
        return;
    }
    auto& pf = it->second;

    std::stringstream ss;
    auto timestamp = std::chrono::duration_cast<std::chrono::microseconds>(
        pf.cam.timestamp.time_since_epoch()).count();
    ss << timestamp << "," << id << ",";
    ss << (pf.hasCam ? std::to_string(pf.cam.fps) : "N/A") << ",";
    ss << (pf.hasAlg ? std::to_string(pf.alg.fps) : "N/A") << ",";
    ss << (pf.hasAlg ? std::to_string(pf.alg.inferenceTimeMs) : "N/A") << ",";

    // ss << (pf.hasAlg ? pf.alg.mode : "N/A") << ",";
    // ss << (pf.hasDisp ? std::to_string(pf.disp.renderTimeMs) : "N/A") << ",";
    // ss << (pf.hasSoC ? std::to_string(pf.soc.cpuUsage) : "N/A") << ",";
    // ss << (pf.hasSoC ? std::to_string(pf.soc.gpuUsage) : "N/A") << ",";
    // ss << (pf.hasPower ? std::to_string(pf.power.powerWatts) : "N/A") << "\n";

    if (ofs_.is_open()) {
        ofs_ << ss.str() << "\n"; // Added newline for CSV format
        ofs_.flush();
        spdlog::debug("[Aggregator] Logged frame {} to CSV", id);
    } else {
        spdlog::warn("[Aggregator] CSV file not open, skipping log for frame {}", id);
    }
}

// Legacy interface stubs
inline void SystemMetricsAggregatorConcreteV2::pushPowerStats(const PowerStats& s) {
    if (!s.isValid()) {
        spdlog::warn("[Aggregator] pushPowerStats: invalid PowerStats (totalPower={})", s.totalPower());
        return;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    latestPower_ = s;
}

inline void SystemMetricsAggregatorConcreteV2::pushSoCStats(const JetsonNanoInfo& s) {
    if (!s.isValid()) {
        spdlog::warn("[Aggregator] pushSoCStats: invalid JetsonNanoInfo (RAM_In_Use_MB={})", s.RAM_In_Use_MB);
        return;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    latestSoC_ = s;
}



inline void SystemMetricsAggregatorConcreteV2::appendSnapshotToCSV(const SystemMetricsSnapshot& snap) {
    std::ofstream file(csvPath_, std::ios::app);
    if (!file) {
        spdlog::error("[Aggregator] Cannot open {}", csvPath_);
        return;
    }
    static bool headerWritten = false;
    if (!headerWritten) {
        file << "Timestamp,FrameId,FrameNumber,FPS,FrameWidth,FrameHeight,FrameSize,"
             << "InferenceTimeMs,ConfidenceScore,AlgorithmFPS,AvgProcTimeMs,TotalProcTimeMs,GPUFreeMemoryMB,GPUTotalMemoryMB,CudaKernelTimeMs,"
             << "DisplayLatencyMs,DroppedFrames,RenderTimeMs,ProcessingLatencyMs,DisplayLatencyMs,EndToEndLatencyMs,JoulesPerFrame,"
             << "RAM_In_Use_MB,Total_RAM_MB,LFB_Size_MB,Block_Max_MB,SWAP_In_Use_MB,Total_SWAP_MB,Cached_MB,"
             << "used_IRAM_kB,total_IRAM_kB,lfb_kB,"
             << "CPU1_Utilization_Percent,CPU1_Frequency_MHz,CPU2_Utilization_Percent,CPU2_Frequency_MHz,"
             << "CPU3_Utilization_Percent,CPU3_Frequency_MHz,CPU4_Utilization_Percent,CPU4_Frequency_MHz,"
             << "EMC_Frequency_Percent,GR3D_Frequency_Percent,"
             << "PLL_Temperature_C,CPU_Temperature_C,PMIC_Temperature_C,GPU_Temperature_C,AO_Temperature_C,Thermal_Temperature_C,"
             << "PowerTotalW,PowerAverageW,PowerSensor0W,PowerSensor0V,PowerSensor0A,PowerSensor1W,PowerSensor1V,PowerSensor1A,"
             << "PowerSensor2W,PowerSensor2V,PowerSensor2A,PowerSensor3W,PowerSensor3V,PowerSensor3A\n";
        headerWritten = true;
    }
    file << formatTimestamp(snap.timestamp) << "," << snap.frameId << ","
         << snap.cameraStats.frameNumber << "," << snap.cameraStats.fps << ","
         << snap.cameraStats.frameWidth << "," << snap.cameraStats.frameHeight << ","
         << snap.cameraStats.frameSize << ","
         << snap.algorithmStats.inferenceTimeMs << "," << snap.algorithmStats.confidenceScore << ","
         << snap.algorithmStats.fps << "," << snap.algorithmStats.avgProcTimeMs << ","
         << snap.algorithmStats.totalProcTimeMs << ","
         << snap.algorithmStats.gpuFreeMemory / (1024.0 * 1024.0) << ","
         << snap.algorithmStats.gpuTotalMemory / (1024.0 * 1024.0) << ","
         << snap.algorithmStats.cudaKernelTimeMs << ","
         << snap.displayStats.latencyMs << "," << snap.displayStats.droppedFrames << ","
         << snap.displayStats.renderTimeMs << "," << snap.processingLatencyMs << ","
         << snap.displayLatencyMs << "," << snap.endToEndLatencyMs << "," << snap.joulesPerFrame << ","
         << snap.socInfo.RAM_In_Use_MB << "," << snap.socInfo.Total_RAM_MB << ","
         << snap.socInfo.LFB_Size_MB << "," << snap.socInfo.Block_Max_MB << ","
         << snap.socInfo.SWAP_In_Use_MB << "," << snap.socInfo.Total_SWAP_MB << ","
         << snap.socInfo.Cached_MB << ","
         << snap.socInfo.used_IRAM_kB << "," << snap.socInfo.total_IRAM_kB << "," << snap.socInfo.lfb_kB << ","
         << snap.socInfo.CPU1_Utilization_Percent << "," << snap.socInfo.CPU1_Frequency_MHz << ","
         << snap.socInfo.CPU2_Utilization_Percent << "," << snap.socInfo.CPU2_Frequency_MHz << ","
         << snap.socInfo.CPU3_Utilization_Percent << "," << snap.socInfo.CPU3_Frequency_MHz << ","
         << snap.socInfo.CPU4_Utilization_Percent << "," << snap.socInfo.CPU4_Frequency_MHz << ","
         << snap.socInfo.EMC_Frequency_Percent << "," << snap.socInfo.GR3D_Frequency_Percent << ","
         << snap.socInfo.PLL_Temperature_C << "," << snap.socInfo.CPU_Temperature_C << ","
         << snap.socInfo.PMIC_Temperature_C << "," << snap.socInfo.GPU_Temperature_C << ","
         << snap.socInfo.AO_Temperature_C << "," << snap.socInfo.Thermal_Temperature_C << ","
         << snap.powerStats.totalPower() << "," << snap.powerStats.averagePower() << ","
         << snap.powerStats.sensorPower(0) << "," << (snap.powerStats.sensorCount() > 0 ? snap.powerStats.voltages[0] : 0.0) << ","
         << (snap.powerStats.sensorCount() > 0 ? snap.powerStats.currents[0] : 0.0) << ","
         << snap.powerStats.sensorPower(1) << "," << (snap.powerStats.sensorCount() > 1 ? snap.powerStats.voltages[1] : 0.0) << ","
         << (snap.powerStats.sensorCount() > 1 ? snap.powerStats.currents[1] : 0.0) << ","
         << snap.powerStats.sensorPower(2) << "," << (snap.powerStats.sensorCount() > 2 ? snap.powerStats.voltages[2] : 0.0) << ","
         << (snap.powerStats.sensorCount() > 2 ? snap.powerStats.currents[2] : 0.0) << ","
         << snap.powerStats.sensorPower(3) << "," << (snap.powerStats.sensorCount() > 3 ? snap.powerStats.voltages[3] : 0.0) << ","
         << (snap.powerStats.sensorCount() > 3 ? snap.powerStats.currents[3] : 0.0) << "\n";
}

inline void SystemMetricsAggregatorConcreteV2::appendSnapshotToJSON(const SystemMetricsSnapshot& snap) {
    std::ofstream file(jsonPath_, std::ios::app);
    if (!file) {
        spdlog::error("[Aggregator] Cannot open {}", jsonPath_);
        return;
    }
    file << snap.toJson().dump() << "\n";
}

inline std::string SystemMetricsAggregatorConcreteV2::formatTimestamp(
    const std::chrono::system_clock::time_point& tp) const {
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(tp.time_since_epoch()) % 1000;
    auto timeT = std::chrono::system_clock::to_time_t(tp);
    std::ostringstream ss;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        ss << std::put_time(std::localtime(&timeT), "%Y-%m-%d %H:%M:%S") << "."
           << std::setfill('0') << std::setw(3) << ms.count();
    }
    return ss.str();
}

inline void SystemMetricsAggregatorConcreteV2::enforceRetentionPolicy() {
    if (retentionWindow_ <= std::chrono::seconds(0)) return;
    auto cutoff = std::chrono::system_clock::now() - retentionWindow_;
    history_.erase(
        std::remove_if(history_.begin(), history_.end(),
                       [&cutoff](const auto& snap) { return snap.timestamp < cutoff; }),
        history_.end());
}

inline void SystemMetricsAggregatorConcreteV2::exportToCSV(const std::string& filePath) {
    std::vector<SystemMetricsSnapshot> copy;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        copy = history_;
    }
    try {
        std::ofstream file(filePath);
        if (!file) throw std::runtime_error("Failed to open CSV file: " + filePath);
        file << "Timestamp,FrameId,FrameNumber,FPS,FrameWidth,FrameHeight,FrameSize,"
             << "InferenceTimeMs,ConfidenceScore,AlgorithmFPS,AvgProcTimeMs,TotalProcTimeMs,GPUFreeMemoryMB,GPUTotalMemoryMB,CudaKernelTimeMs,"
             << "DisplayLatencyMs,DroppedFrames,RenderTimeMs,ProcessingLatencyMs,DisplayLatencyMs,EndToEndLatencyMs,JoulesPerFrame,"
             << "RAM_In_Use_MB,Total_RAM_MB,LFB_Size_MB,Block_Max_MB,SWAP_In_Use_MB,Total_SWAP_MB,Cached_MB,"
             << "used_IRAM_kB,total_IRAM_kB,lfb_kB,"
             << "CPU1_Utilization_Percent,CPU1_Frequency_MHz,CPU2_Utilization_Percent,CPU2_Frequency_MHz,"
             << "CPU3_Utilization_Percent,CPU3_Frequency_MHz,CPU4_Utilization_Percent,CPU4_Frequency_MHz,"
             << "EMC_Frequency_Percent,GR3D_Frequency_Percent,"
             << "PLL_Temperature_C,CPU_Temperature_C,PMIC_Temperature_C,GPU_Temperature_C,AO_Temperature_C,Thermal_Temperature_C,"
             << "PowerTotalW,PowerAverageW,PowerSensor0W,PowerSensor0V,PowerSensor0A,PowerSensor1W,PowerSensor1V,PowerSensor1A,"
             << "PowerSensor2W,PowerSensor2V,PowerSensor2A,PowerSensor3W,PowerSensor3V,PowerSensor3A\n";
        for (const auto& snap : copy) {
            file << formatTimestamp(snap.timestamp) << "," << snap.frameId << ","
                 << snap.cameraStats.frameNumber << "," << snap.cameraStats.fps << ","
                 << snap.cameraStats.frameWidth << "," << snap.cameraStats.frameHeight << ","
                 << snap.cameraStats.frameSize << ","
                 << snap.algorithmStats.inferenceTimeMs << "," << snap.algorithmStats.confidenceScore << ","
                 << snap.algorithmStats.fps << "," << snap.algorithmStats.avgProcTimeMs << ","
                 << snap.algorithmStats.totalProcTimeMs << ","
                 << snap.algorithmStats.gpuFreeMemory / (1024.0 * 1024.0) << ","
                 << snap.algorithmStats.gpuTotalMemory / (1024.0 * 1024.0) << ","
                 << snap.algorithmStats.cudaKernelTimeMs << ","
                 << snap.displayStats.latencyMs << "," << snap.displayStats.droppedFrames << ","
                 << snap.displayStats.renderTimeMs << "," << snap.processingLatencyMs << ","
                 << snap.displayLatencyMs << "," << snap.endToEndLatencyMs << "," << snap.joulesPerFrame << ","
                 << snap.socInfo.RAM_In_Use_MB << "," << snap.socInfo.Total_RAM_MB << ","
                 << snap.socInfo.LFB_Size_MB << "," << snap.socInfo.Block_Max_MB << ","
                 << snap.socInfo.SWAP_In_Use_MB << "," << snap.socInfo.Total_SWAP_MB << ","
                 << snap.socInfo.Cached_MB << ","
                 << snap.socInfo.used_IRAM_kB << "," << snap.socInfo.total_IRAM_kB << "," << snap.socInfo.lfb_kB << ","
                 << snap.socInfo.CPU1_Utilization_Percent << "," << snap.socInfo.CPU1_Frequency_MHz << ","
                 << snap.socInfo.CPU2_Utilization_Percent << "," << snap.socInfo.CPU2_Frequency_MHz << ","
                 << snap.socInfo.CPU3_Utilization_Percent << "," << snap.socInfo.CPU3_Frequency_MHz << ","
                 << snap.socInfo.CPU4_Utilization_Percent << "," << snap.socInfo.CPU4_Frequency_MHz << ","
                 << snap.socInfo.EMC_Frequency_Percent << "," << snap.socInfo.GR3D_Frequency_Percent << ","
                 << snap.socInfo.PLL_Temperature_C << "," << snap.socInfo.CPU_Temperature_C << ","
                 << snap.socInfo.PMIC_Temperature_C << "," << snap.socInfo.GPU_Temperature_C << ","
                 << snap.socInfo.AO_Temperature_C << "," << snap.socInfo.Thermal_Temperature_C << ","
                 << snap.powerStats.totalPower() << "," << snap.powerStats.averagePower() << ","
                 << snap.powerStats.sensorPower(0) << "," << (snap.powerStats.sensorCount() > 0 ? snap.powerStats.voltages[0] : 0.0) << ","
                 << (snap.powerStats.sensorCount() > 0 ? snap.powerStats.currents[0] : 0.0) << ","
                 << snap.powerStats.sensorPower(1) << "," << (snap.powerStats.sensorCount() > 1 ? snap.powerStats.voltages[1] : 0.0) << ","
                 << (snap.powerStats.sensorCount() > 1 ? snap.powerStats.currents[1] : 0.0) << ","
                 << snap.powerStats.sensorPower(2) << "," << (snap.powerStats.sensorCount() > 2 ? snap.powerStats.voltages[2] : 0.0) << ","
                 << (snap.powerStats.sensorCount() > 2 ? snap.powerStats.currents[2] : 0.0) << ","
                 << snap.powerStats.sensorPower(3) << "," << (snap.powerStats.sensorCount() > 3 ? snap.powerStats.voltages[3] : 0.0) << ","
                 << (snap.powerStats.sensorCount() > 3 ? snap.powerStats.currents[3] : 0.0) << "\n";
        }
    } catch (const std::exception& e) {
        spdlog::error("CSV export failed: {}", e.what());
        throw;
    }
}

inline void SystemMetricsAggregatorConcreteV2::exportToJSON(const std::string& filePath) {
    std::vector<SystemMetricsSnapshot> copy;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        copy = history_;
    }
    try {
        json j = json::array();
        for (const auto& snap : copy) {
            j.push_back(snap.toJson());
        }
        std::ofstream file(filePath);
        if (!file) throw std::runtime_error("Failed to open JSON file: " + filePath);
        file << j.dump(4);
    } catch (const std::exception& e) {
        spdlog::error("JSON export failed: {}", e.what());
        throw;
    }
}

inline SystemMetricsSnapshot SystemMetricsAggregatorConcreteV2::getLatestSnapshot() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return history_.empty() ? SystemMetricsSnapshot(std::chrono::system_clock::now()) : history_.back();
}

inline std::vector<SystemMetricsSnapshot> SystemMetricsAggregatorConcreteV2::getAllSnapshots() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return history_;
}

    

//#endif // SYSTEM_METRICS_AGGREGATOR_CONCRETE_V3_H
//=========================================================


// //=================================   08-07-2025 Version ===================================================


// //===========================================================================================================


// // V2 Aggregator API:

// //  This code is part of a camera data processing system that interfaces with V4L2 devices.
// // V2 Aggregator API Description
// // The V2 Aggregator API, implemented via ISystemMetricsAggregator, provides a structured way to aggregate metrics for each frame in a multi-component pipeline. The API includes:

// // beginFrame(uint64_t id, const CameraStats& s):
// // Initiates a new frame with the given id (frame number) and CameraStats.
// // Validates CameraStats using isValid().
// // Stores the stats in pending_[id] and sets frameStarted_[id] = true, notifying waiting threads.
// // mergeAlgorithm(uint64_t id, const AlgorithmStats& s):
// // Merges AlgorithmStats for frame id.
// // Waits (with timeout) for the frame to be started by beginFrame.
// // Validates AlgorithmStats and stores it in pending_[id].
// // mergeDisplay(uint64_t id, const DisplayStats& s):
// // Merges DisplayStats for frame id, with similar validation and synchronization.
// // mergeSoC(uint64_t id, const SoCStats& s):
// // Merges SoCStats for frame id, with validation and synchronization.
// // mergePower(uint64_t id, const PowerStats& s):
// // Merges PowerStats for frame id, only if config_.expectsPower is true.
// // logFrame(uint64_t id):
// // Logs all metrics for frame id to metrics.csv.
// // Removes the frame from pending_ and frameStarted_ after logging.
// // Key Features:

// // Frame Synchronization: Ensures all components report metrics for the same frame number, using condition variables to wait for beginFrame.
// // Configurability: Respects AggregatorConfig to enable/disable components (e.g., expectsPower).
// // Robustness: Handles invalid stats and missing frames gracefully, with detailed logging via spdlog.



// #pragma once

// #include "../SharedStructures/AggregatorConfig.h"
// #include "../SharedStructures/CameraStats.h"
// #include "../SharedStructures/AlgorithmStats.h"
// #include "../SharedStructures/DisplayStats.h"
// #include "../SharedStructures/SoCStats.h"
// #include "../SharedStructures/PowerStats.h"
// #include "../Interfaces/ISystemMetricsAggregator.h"


// #include "../Interfaces/ISystemMetricsAggregator.h" // For system metrics aggregation.

// #include <map>
// #include <mutex>
// #include <condition_variable>
// #include <fstream>
// #include <sstream>
// #include <chrono>
// #include <spdlog/spdlog.h>
// #include <fmt/format.h>

// class SystemMetricsAggregatorConcreteV2 : public ISystemMetricsAggregator {
// public:
//     explicit SystemMetricsAggregatorConcreteV2(const AggregatorConfig& config)
//         : config_(config), ofs_("metrics.csv", std::ofstream::out | std::ofstream::app) {
//         if (ofs_.is_open()) {
//             ofs_ << "Timestamp,FrameNumber,CameraFPS,AlgorithmFPS,AlgorithmTimeMs,AlgorithmMode,"
//                  << "DisplayRenderTimeMs,SoC_CPU,SoC_GPU,PowerWatts\n";
//             spdlog::info("[Aggregator] CSV file opened: metrics.csv");
//         } else {
//             spdlog::warn("[Aggregator] Failed to open CSV file: metrics.csv");
//         }
//     }

//     ~SystemMetricsAggregatorConcreteV2() override {
//         if (ofs_.is_open()) {
//             ofs_.close();
//             spdlog::info("[Aggregator] CSV file closed");
//         }
//     }

//     void beginFrame(uint64_t id, const CameraStats& s) override {
//         if (!s.isValid()) {
//             spdlog::warn("[Aggregator] beginFrame({}): invalid CameraStats (fps={}, timestamp={})",
//                          id, s.fps, formatTimestamp(s.timestamp));
//             std::lock_guard<std::mutex> lock(mutex_);
//             pending_[id] = PendingFrame(); // Initialize empty frame to avoid repeated warnings
//             return;
//         }
//         std::lock_guard<std::mutex> lock(mutex_);
//         auto& pf = pending_[id];
//         pf.cam = s;
//         pf.hasCam = true;
//         {
//             std::lock_guard<std::mutex> cvLock(cvMutex_);
//             frameStarted_[id] = true;
//         }
//         cv_.notify_all();
//         spdlog::debug("[Aggregator] Frame {} begun with valid CameraStats", id);
//     }

//     void mergeAlgorithm(uint64_t id, const AlgorithmStats& s) override {
//         if (!s.isValid()) {
//             spdlog::warn("[Aggregator] mergeAlgorithm({}): invalid AlgorithmStats (inferenceTimeMs={}, fps={})",
//                          id, s.inferenceTimeMs, s.fps);
//             return;
//         }
//         std::unique_lock<std::mutex> cvLock(cvMutex_);
//         if (!cv_.wait_for(cvLock, std::chrono::milliseconds(1000), [this, id] { return frameStarted_[id]; })) {
//             spdlog::warn("[Aggregator] mergeAlgorithm({}): timeout waiting for frame to start", id);
//             return;
//         }
//         std::lock_guard<std::mutex> lock(mutex_, std::adopt_lock);
//         auto it = pending_.find(id);
//         if (it == pending_.end()) {
//             spdlog::warn("[Aggregator] mergeAlgorithm: frame {} not begun", id);
//             return;
//         }
//         it->second.alg = s;
//         it->second.hasAlg = true;
//         spdlog::debug("[Aggregator] Merged AlgorithmStats for frame {}", id);
//     }

//     void mergeDisplay(uint64_t id, const DisplayStats& s) override {
//         if (!s.isValid()) {
//             spdlog::warn("[Aggregator] mergeDisplay({}): invalid DisplayStats (renderTimeMs={})",
//                          id, s.renderTimeMs);
//             return;
//         }
//         std::unique_lock<std::mutex> cvLock(cvMutex_);
//         if (!cv_.wait_for(cvLock, std::chrono::milliseconds(1000), [this, id] { return frameStarted_[id]; })) {
//             spdlog::warn("[Aggregator] mergeDisplay({}): timeout waiting for frame to start", id);
//             return;
//         }
//         std::lock_guard<std::mutex> lock(mutex_, std::adopt_lock);
//         auto it = pending_.find(id);
//         if (it == pending_.end()) {
//             spdlog::warn("[Aggregator] mergeDisplay: frame {} not begun", id);
//             return;
//         }
//         it->second.disp = s;
//         it->second.hasDisp = true13
//         spdlog::debug("[Aggregator] Merged DisplayStats for frame {}", id);
//     }

//     void mergeSoC(uint64_t id, const SoCStats& s) override {
//         if (!s.isValid()) {
//             spdlog::warn("[Aggregator] mergeSoC({}): invalid SoCStats (cpuUsage={})", id, s.cpuUsage);
//             return;
//         }
//         std::unique_lock<std::mutex> cvLock(cvMutex_);
//         if (!cv_.wait_for(cvLock, std::chrono::milliseconds(1000), [this, id] { return frameStarted_[id]; })) {
//             spdlog::warn("[Aggregator] mergeSoC({}): timeout waiting for frame to start", id);
//             return;
//         }
//         std::lock_guard<std::mutex> lock(mutex_, std::adopt_lock);
//         auto it = pending_.find(id);
//         if (it == pending_.end()) {
//             spdlog::warn("[Aggregator] mergeSoC: frame {} not begun", id);
//             return;
//         }
//         it->second.soc = s;
//         it->second.hasSoC = true;
//         spdlog::debug("[Aggregator] Merged SoCStats for frame {}", id);
//     }

//     void mergePower(uint64_t id, const PowerStats& s) override {
//         if (!s.isValid() || !config_.expectsPower) {
//             spdlog::warn("[Aggregator] mergePower({}): invalid PowerStats or power not expected (powerWatts={})",
//                          id, s.powerWatts);
//             return;
//         }
//         std::unique_lock<std::mutex> cvLock(cvMutex_);
//         if (!cv_.wait_for(cvLock, std::chrono::milliseconds(1000), [this, id] { return frameStarted_[id]; })) {
//             spdlog::warn("[Aggregator] mergePower({}): timeout waiting for frame to start", id);
//             return;
//         }
//         std::lock_guard<std::mutex> lock(mutex_, std::adopt_lock);
//         auto it = pending_.find(id);
//         if (it == pending_.end()) {
//             spdlog::warn("[Aggregator] mergePower: frame {} not begun", id);
//             return;
//         }
//         it->second.power = s;
//         it->second.hasPower = true;
//         spdlog::debug("[Aggregator] Merged PowerStats for frame {}", id);
//     }

//     void logFrame(uint64_t id) {
//         std::lock_guard<std::mutex> lock(mutex_);
//         auto it = pending_.find(id);
//         if (it == pending_.end()) {
//             spdlog::warn("[Aggregator] logFrame({}): frame not found", id);
//             return;
//         }
//         auto& pf = it->second;

//         std::stringstream ss;
//         auto timestamp = std::chrono::duration_cast<std::chrono::microseconds>(
//             pf.cam.timestamp.time_since_epoch()).count();
//         ss << timestamp << "," << id << ",";
//         ss << (pf.hasCam ? std::to_string(pf.cam.fps) : "N/A") << ",";
//         ss << (pf.hasAlg ? std::to_string(pf.alg.fps) : "N/A") << ",";
//         ss << (pf.hasAlg ? std::to_string(pf.alg.inferenceTimeMs) : "N/A") << ",";
//         ss << (pf.hasAlg ? pf.alg.mode : "N/A") << ",";
//         ss << (pf.hasDisp ? std::to_string(pf.disp.renderTimeMs) : "N/A") << ",";
//         ss << (pf.hasSoC ? std::to_string(pf.soc.cpuUsage) : "N/A") << ",";
//         ss << (pf.hasSoC ? std::to_string(pf.soc.gpuUsage) : "N/A") << ",";
//         ss << (pf.hasPower ? std::to_string(pf.power.powerWatts) : "N/A") << "\n";

//         if (ofs_.is_open()) {
//             ofs_ << ss.str();
//             ofs_.flush();
//             spdlog::debug("[Aggregator] Logged frame {} to CSV", id);
//         } else {
//             spdlog::warn("[Aggregator] CSV file not open, skipping log for frame {}", id);
//         }

//         // Prune old frames to prevent memory growth
//         pending_.erase(it);
//         frameStarted_.erase(id);
//         if (pending_.size() > 1000) { // Prevent excessive memory usage
//             auto oldest = pending_.begin();
//             frameStarted_.erase(oldest->first);
//             pending_.erase(oldest);
//             spdlog::debug("[Aggregator] Pruned old frame {}", oldest->first);
//         }
//     }

// private:
//     struct PendingFrame {
//         CameraStats cam;
//         AlgorithmStats alg;
//         DisplayStats disp;
//         SoCStats soc;
//         PowerStats power;
//         bool hasCam = false;
//         bool hasAlg = false;
//         bool hasDisp = false;
//         bool hasSoC = false;
//         bool hasPower = false;
//     };

//     std::string formatTimestamp(const std::chrono::system_clock::time_point& tp) {
//         auto tt = std::chrono::system_clock::to_time_t(tp);
//         std::stringstream ss;
//         ss << std::ctime(&tt);
//         return ss.str();
//     }

//     AggregatorConfig config_;
//     std::ofstream ofs_;
//     std::mutex mutex_;
//     std::condition_variable cv_;
//     std::mutex cvMutex_;
//     std::map<uint64_t, PendingFrame> pending_;
//     std::map<uint64_t, bool> frameStarted_;
// };

// //===========================================================================================================

// //=================================   08-07-2025 Version ===================================================


// //===========================================================================================================


// // V2 Aggregator API:

// //  This code is part of a camera data processing system that interfaces with V4L2 devices.
// // V2 Aggregator API Description
// // The V2 Aggregator API, implemented via ISystemMetricsAggregator, provides a structured way to aggregate metrics for each frame in a multi-component pipeline. The API includes:

// // beginFrame(uint64_t id, const CameraStats& s):
// // Initiates a new frame with the given id (frame number) and CameraStats.
// // Validates CameraStats using isValid().
// // Stores the stats in pending_[id] and sets frameStarted_[id] = true, notifying waiting threads.
// // mergeAlgorithm(uint64_t id, const AlgorithmStats& s):
// // Merges AlgorithmStats for frame id.
// // Waits (with timeout) for the frame to be started by beginFrame.
// // Validates AlgorithmStats and stores it in pending_[id].
// // mergeDisplay(uint64_t id, const DisplayStats& s):
// // Merges DisplayStats for frame id, with similar validation and synchronization.
// // mergeSoC(uint64_t id, const SoCStats& s):
// // Merges SoCStats for frame id, with validation and synchronization.
// // mergePower(uint64_t id, const PowerStats& s):
// // Merges PowerStats for frame id, only if config_.expectsPower is true.
// // logFrame(uint64_t id):
// // Logs all metrics for frame id to metrics.csv.
// // Removes the frame from pending_ and frameStarted_ after logging.
// // Key Features:

// // Frame Synchronization: Ensures all components report metrics for the same frame number, using condition variables to wait for beginFrame.
// // Configurability: Respects AggregatorConfig to enable/disable components (e.g., expectsPower).
// // Robustness: Handles invalid stats and missing frames gracefully, with detailed logging via spdlog.

