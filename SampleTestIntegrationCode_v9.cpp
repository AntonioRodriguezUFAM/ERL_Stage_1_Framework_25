// SampleTestIntegrationCode_v9.cpp

#include "Stage_01/Concretes/SystemMetricsAggregatorConcrete_V3.h"
#include "Stage_01/Concretes/DataConcrete_new.h"
#include "Stage_01/Concretes/AlgorithmConcrete_new.h"
#include "Stage_01/Concretes/SdlDisplayConcrete_new.h"
#include "Stage_01/Concretes/SoCConcrete_new.h"
#include "Stage_01/Concretes/LynsynMonitorConcrete_new.h"

#include "Stage_01/SharedStructures/CameraConfig.h"
#include "Stage_01/SharedStructures/DisplayConfig.h"
#include "Stage_01/SharedStructures/AlgorithmConfig.h"
#include "Stage_01/SharedStructures/SoCConfig.h"
#include "Stage_01/SharedStructures/LynsynMonitorConfig.h"
#include "Stage_01/SharedStructures/ThreadManager.h"
#include "Stage_01/SharedStructures/SharedQueue.h"
#include "Stage_01/SharedStructures/ZeroCopyFrameData.h"
#include "Stage_01/SharedStructures/allModulesStatcs.h"

#include <cuda_runtime.h>

#include "../nlohmann/json.hpp"

// Set the active level to debug before including spdlog
#define SPDLOG_ACTIVE_LEVEL SPDLOG_LEVEL_DEBUG

#include <spdlog/spdlog.h>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <fstream>
#include <thread>
#include <chrono>
#include <atomic>
#include <filesystem>
#include <stdexcept>
#include <SDL2/SDL.h>
#include <unistd.h>
#include <map>
#include <csignal>
#include <fmt/format.h>

#include <experimental/filesystem>



extern "C" {
    //#include "../Includes/lynsyn.h"
    #include "../../build/lynsyn-host-software/liblynsyn/lynsyn.h"
    //#include "/home/ansorosa/Desktop/CODE_REPOSITORIO/ERL_Stage_1_Framework_17_De-master-ModuloSoCLynsynTesting_GPU/build/lynsyn-host-software/liblynsyn/lynsyn.h"
}

namespace fs = std::experimental::filesystem;
using json = nlohmann::json;

// Utility function for timestamp formatting
// formatTimestamp
/**
 * @brief //allModulesStatcs.h
 * @brief Utility function to format timestamp as a string.
 * @param tp Timestamp to format.
 * @return Formatted string (YYYY-MM-DD HH:MM:SS.mmm).
 */

// Pixel format string to enum conversion
PixelFormat stringToPixelFormat(const std::string& format) {
    spdlog::debug("[Utility] Converting pixel format string: {}", format);
    if (format == "YUYV") return PixelFormat::YUYV;
    if (format == "MJPG") return PixelFormat::MJPG;
    throw std::invalid_argument("Unsupported pixel format: " + format);
}

// Algorithm type string to enum conversion
AlgorithmType stringToAlgorithmType(const std::string& type) {
    spdlog::debug("[Utility] Converting algorithm type string: {}", type);
    static const std::map<std::string, AlgorithmType> typeMap = {
        {"Invert", AlgorithmType::Invert},
        {"Grayscale", AlgorithmType::Grayscale},
        {"EdgeDetection", AlgorithmType::EdgeDetection},
        {"PasswordHash", AlgorithmType::PasswordHash},
        {"MultiPipeline", AlgorithmType::MultiPipeline},
        {"MultiThreadedInvert", AlgorithmType::MultiThreadedInvert},
        {"GaussianBlur", AlgorithmType::GaussianBlur},
        {"OpticalFlow_LucasKanade", AlgorithmType::OpticalFlow_LucasKanade},
        {"MatrixMultiply", AlgorithmType::MatrixMultiply},
        {"Mandelbrot", AlgorithmType::Mandelbrot},
        {"GPUMatrixMultiply", AlgorithmType::GPUMatrixMultiply},
        {"SobelEdge", AlgorithmType::SobelEdge},
        {"MedianFilter", AlgorithmType::MedianFilter},
        {"HistogramEqualization", AlgorithmType::HistogramEqualization},
        {"HeterogeneousGaussianBlur", AlgorithmType::HeterogeneousGaussianBlur}
    };
    auto it = typeMap.find(type);
    if (it == typeMap.end()) {
        throw std::invalid_argument("Unsupported algorithm type: " + type);
    }
    return it->second;
}




// Validation helper functions
namespace Validation {
    bool validateCameraConfig(json& cfg) {
        spdlog::debug(" [Validation::CameraConfig] Validating CameraConfig");
        if (!cfg.contains("width")) {
            spdlog::warn("[Validation::CameraConfig] Missing width, defaulting to 640");
            cfg["width"] = 640;
        } else if (!cfg["width"].is_number_integer() || cfg["width"] <= 0 || cfg["width"] > 1920) {
            spdlog::error("[Validation::CameraConfig] Invalid width");
            return false;
        }
        if (!cfg.contains("height")) {
            spdlog::warn("[Validation::CameraConfig] Missing height, defaulting to 480");
            cfg["height"] = 480;
        } else if (!cfg["height"].is_number_integer() || cfg["height"] <= 0 || cfg["height"] > 1080) {
            spdlog::error("[Validation::CameraConfig] Invalid height");
            return false;
        }
        if (!cfg.contains("fps")) {
            spdlog::warn("[Validation::CameraConfig] Missing fps, defaulting to 30");
            cfg["fps"] = 30;
        } else if (!cfg["fps"].is_number_integer() || cfg["fps"] <= 0 || cfg["fps"] > 60) {
            spdlog::error("[Validation::CameraConfig]Invalid fps");
            return false;
        }
        if (!cfg.contains("pixelFormat")) {
            spdlog::warn("[Validation::CameraConfig]Missing pixelFormat, defaulting to YUYV");
            cfg["pixelFormat"] = "YUYV";
        } else if (!cfg["pixelFormat"].is_string() || (cfg["pixelFormat"] != "YUYV" && cfg["pixelFormat"] != "MJPG")) {
            spdlog::error("[Validation::CameraConfig]Invalid pixelFormat");
            return false;
        }
        if (access("/dev/video0", F_OK) != 0) {
            spdlog::error("[Validation::CameraConfig] Camera device /dev/video0 not found");
            return false;
        }
        return true;
    }

    bool validateDisplayConfig(json& cfg, json& cameraCfg) {
        spdlog::debug("Validating DisplayConfig");
        if (!cfg.contains("width")) {
            spdlog::warn("Missing width, defaulting to camera width {}", cameraCfg.value("width", 640));
            cfg["width"] = cameraCfg.value("width", 640);
        } else if (!cfg["width"].is_number_integer() || cfg["width"] <= 0 || cfg["width"] != cameraCfg.value("width", 0)) {
            spdlog::error("Invalid or mismatched display width");
            return false;
        }
        if (!cfg.contains("height")) {
            spdlog::warn("Missing height, defaulting to camera height {}", cameraCfg.value("height", 480));
            cfg["height"] = cameraCfg.value("height", 480);
        } else if (!cfg["height"].is_number_integer() || cfg["height"] <= 0 || cfg["height"] != cameraCfg.value("height", 0)) {
            spdlog::error("Invalid or mismatched display height");
            return false;
        }
        if (!cfg.contains("fullscreen")) {
            spdlog::warn("Missing fullscreen, defaulting to false");
            cfg["fullscreen"] = false;
        } else if (!cfg["fullscreen"].is_boolean()) {
            spdlog::error("Invalid fullscreen");
            return false;
        }
        if (!cfg.contains("vsync")) {
            spdlog::warn("Missing vsync, defaulting to true");
            cfg["vsync"] = true;
        } else if (!cfg["vsync"].is_boolean()) {
            spdlog::error("Invalid vsync");
            return false;
        }
        return true;
    }

    bool validateAlgorithmConfig(json& cfg) {
        spdlog::debug("Validating AlgorithmConfig");
        if (!cfg.contains("algorithmType")) {
            spdlog::warn("Missing algorithmType, defaulting to Invert");
            cfg["algorithmType"] = "Invert";
        } else if (!cfg["algorithmType"].is_string()) {
            spdlog::error("Invalid algorithmType");
            return false;
        }
        auto type = cfg["algorithmType"].get<std::string>();
        try {
            stringToAlgorithmType(type);
        } catch (const std::invalid_argument& e) {
            spdlog::error("{}", e.what());
            return false;
        }
        if (type == "MultiThreadedInvert") {
            if (!cfg.contains("concurrencyLevel")) {
                spdlog::warn("Missing concurrencyLevel, defaulting to 4");
                cfg["concurrencyLevel"] = 4;
            } else if (!cfg["concurrencyLevel"].is_number_integer() || cfg["concurrencyLevel"] <= 0) {
                spdlog::error("Invalid concurrencyLevel");
                return false;
            }
        } else if (type == "GaussianBlur") {
            if (!cfg.contains("blurRadius")) {
                spdlog::warn("Missing blurRadius, defaulting to 5");
                cfg["blurRadius"] = 5;
            } else if (!cfg["blurRadius"].is_number_integer() || cfg["blurRadius"] <= 0) {
                spdlog::error("Invalid blurRadius");
                return false;
            }
        }
        if (!cfg.contains("useGPU")) {
            spdlog::warn("Missing useGPU, defaulting to false");
            cfg["useGPU"] = false;
        } else if (!cfg["useGPU"].is_boolean()) {
            spdlog::error("Invalid useGPU");
            return false;
        }
        if (cfg["useGPU"].get<bool>()) {
            int deviceCount;
            cudaError_t err = cudaGetDeviceCount(&deviceCount);
            if (err != cudaSuccess || deviceCount == 0) {
                spdlog::error("No CUDA-capable device found");
                return false;
            }
        }
        return true;
    }

    bool validateLynsynConfig(json& cfg) {

        spdlog::debug("Validating LynsynConfig");
        if (!cfg.contains("coreMask")) {
            spdlog::warn("Missing coreMask, defaulting to 15");
            cfg["coreMask"] = 15;
        } else if (!cfg["coreMask"].is_number_integer() || cfg["coreMask"] < 0 || cfg["coreMask"] > 15) {
            spdlog::error("Invalid coreMask");
            return false;
        }
        if (!cfg.contains("outputCSV")) {
            spdlog::warn("Missing outputCSV, defaulting to /tmp/lynsyn_output.csv");
            cfg["outputCSV"] = "/tmp/lynsyn_output.csv";
        } else if (!cfg["outputCSV"].is_string()) {
            spdlog::error("Invalid outputCSV");
            return false;
        }
        fs::path path(cfg["outputCSV"].get<std::string>());
        if (!fs::exists(path.parent_path())) {
            spdlog::error("OutputCSV directory does not exist");
            return false;
        }

        if (!cfg.contains("periodSampling")) {
            spdlog::warn("Missing periodSampling, defaulting to true");
            cfg["periodSampling"] =true;
        } else if (!cfg["periodSampling"].is_boolean()) {
            spdlog::error("Invalid periodSampling");
            return false;
        }
        if (!cfg.contains("durationSec")) {
            spdlog::warn("Missing durationSec, defaulting to 5.0");
            cfg["durationSec"] = 15.0;
        } else if (!cfg["durationSec"].is_number() || cfg["durationSec"] <= 0) {
            spdlog::error("Invalid durationSec");
            return false;
        }
        // Check USB device availability
        if (access("/dev/bus/usb/001/002", F_OK) != 0) {
            spdlog::error("Lynsyn USB device /dev/bus/usb/001/002 not found");
            return false;
        }
        if (access("/dev/bus/usb/001/002", W_OK) != 0) {
            spdlog::error("No write permissions for Lynsyn USB device /dev/bus/usb/001/002");
            return false;
        }
        return true;
    }


bool validateSoCConfig(json& cfg) {
    spdlog::debug("Validating SoCConfig");
    
    // Handle pollIntervalMs
    if (!cfg.contains("pollIntervalMs")) {
        spdlog::warn("Missing pollIntervalMs, defaulting to 1000");
        cfg["pollIntervalMs"] = 1000;
    } else if (!cfg["pollIntervalMs"].is_number_integer() || cfg["pollIntervalMs"] <= 0) {
        spdlog::error("Invalid pollIntervalMs");
        return false;
    }

    // Handle customCommand
    if (!cfg.contains("customCommand")) {
        spdlog::warn("Missing customCommand, defaulting to tegrastats --interval 1000");
        cfg["customCommand"] = "tegrastats --interval 1000";
    } else if (!cfg["customCommand"].is_string()) {
        spdlog::error("Invalid customCommand");
        return false;
    }

    // Handle CSV export if enabled
    if (cfg.value("exportCSV", false)) {
        if (!cfg.contains("csvPath") || !cfg["csvPath"].is_string()) {
            spdlog::warn("Missing or invalid csvPath, defaulting to /tmp/soc_metrics.csv");
            cfg["csvPath"] = "/tmp/soc_metrics.csv";
        }

        std::string csvPath = cfg["csvPath"].get<std::string>();
        if (csvPath.empty()) {
            spdlog::error("CSV path is empty");
            return false;
        }

        fs::path path(csvPath);
        fs::path parent = path.parent_path();
        
        if (!parent.empty() && !fs::exists(parent)) {
            try {
                // Use absolute path for safety
                fs::path absParent = fs::absolute(parent);
                
                // Validate path contains no invalid characters
                if (absParent.string().find_first_of("\0") != std::string::npos) {
                    spdlog::error("Invalid characters in path: {}", absParent.string());
                    return false;
                }

                fs::create_directories(absParent);
                spdlog::info("Created directory: {}", absParent.string());
            } catch (const std::exception& e) {
                spdlog::error("Failed to create directory {}: {}", parent.string(), e.what());
                // Don't fail completely - application can still run without CSV export
            }
        }
    }

    return true;
}


    bool validateMetricsConfig(json& cfg) {
        
         spdlog::debug("Validating MetricsConfig");
        for (const auto& key : {"metrics_csv", "metrics_json"}) {
            if (!cfg.contains(key)) {
                spdlog::warn("Missing {}, defaulting to /tmp/build/realtime_metrics_011.csv or /tmp/build/realtime_metrics011.ndjson", key);
                cfg[key] = (key == std::string("metrics_csv")) ? "/tmp/build/realtime_metrics_011.csv" : "/tmp/build/realtime_metrics011.ndjson";
            } else if (!cfg[key].is_string()) {
                spdlog::error("Invalid or missing {}", key);
                return false;
            }
            fs::path path(cfg[key].get<std::string>());
            if (!fs::exists(path.parent_path())) {
                // Create the directory if it doesn't exist
                try {
                    fs::create_directories(path.parent_path());
                    spdlog::info("Created directory: {}", path.parent_path().string());
                } catch (const std::exception& e) {
                    spdlog::error("Failed to create directory {}: {}", path.parent_path().string(), e.what());
                    return false;
                }
            }
        }
        if (!cfg.contains("retention_window_sec")) {
            spdlog::warn("Missing retention_window_sec, defaulting to 120");
            cfg["retention_window_sec"] = 120;
        } else if (!cfg["retention_window_sec"].is_number_integer() || cfg["retention_window_sec"] <= 0) {
            spdlog::error("Invalid retention_window_sec");
            return false;
        }
        return true;
    }

    
    bool validateProfilingConfig(json& cfg) {
    spdlog::debug("Validating ProfilingConfig");
    
    // Handle metricsOutputFile
    if (!cfg.contains("metricsOutputFile") || !cfg["metricsOutputFile"].is_string()) {
        spdlog::warn("Missing or invalid metricsOutputFile, defaulting to /tmp/PerformanceMetrics.csv");
        cfg["metricsOutputFile"] = "/tmp/PerformanceMetrics.csv";
    }

    std::string outputPath = cfg["metricsOutputFile"].get<std::string>();
    if (outputPath.empty()) {
        spdlog::error("Output path is empty");
        return false;
    }

    fs::path path(outputPath);
    fs::path parent = path.parent_path();
    
    // Only attempt to create parent directory if it exists and is not empty
    if (!parent.empty() && !fs::exists(parent)) {
        try {
            // For safety, use an absolute path if relative
            if (parent.is_relative()) {
                parent = fs::absolute(parent);
            }
            
            // Verify the parent path is valid before creating
            if (parent.string().find_first_of("\0") != std::string::npos) {
                spdlog::error("Invalid characters in parent path: {}", parent.string());
                return false;
            }
            
            fs::create_directories(parent);
            spdlog::info("Created directory: {}", parent.string());
        } catch (const std::exception& e) {
            spdlog::error("Failed to create directory {}: {}", parent.string(), e.what());
            // Don't fail validation just because we couldn't create the directory
            // The application can still run, it just won't be able to write the file
        }
    }

    // Handle samplingIntervalMs
    if (!cfg.contains("samplingIntervalMs")) {
        spdlog::warn("Missing samplingIntervalMs, defaulting to 1000");
        cfg["samplingIntervalMs"] = 1000;
    } else if (!cfg["samplingIntervalMs"].is_number_integer() || cfg["samplingIntervalMs"] <= 0) {
        spdlog::error("Invalid samplingIntervalMs");
        return false;
    }

    return true;
}

    bool validateSystemBehavior(json& cfg) {
        spdlog::debug("Validating SystemBehavior");
        if (!cfg.contains("autoRunDurationSec")) {
            spdlog::warn("Missing autoRunDurationSec, defaulting to 60");
            cfg["autoRunDurationSec"] = 120;
        } else if (!cfg["autoRunDurationSec"].is_number() || cfg["autoRunDurationSec"] <= 0) {
            spdlog::error("Invalid or missing autoRunDurationSec");
            return false;
        }
        if (!cfg.contains("pauseDurationSec")) {
            spdlog::warn("Missing pauseDurationSec, defaulting to 5");
            cfg["pauseDurationSec"] = 5;
        } else if (!cfg["pauseDurationSec"].is_number() || cfg["pauseDurationSec"] <= 0) {
            spdlog::error("Invalid or missing pauseDurationSec");
            return false;
        }
        if (!cfg.contains("targetFPS")) {
            spdlog::warn("Missing targetFPS, defaulting to 60");
            cfg["targetFPS"] = 60;
        } else if (!cfg["targetFPS"].is_number() || cfg["targetFPS"] <= 0) {
            spdlog::error("Invalid targetFPS");
            return false;
        }
        return true;
    }

    bool validateQueueCapacity(size_t capacity, int fps) {
        spdlog::debug("Validating queue capacity for {} FPS", fps);
        size_t minCapacity = fps * 2;
        if (capacity < minCapacity) {
            spdlog::warn("Queue capacity {} is low for {} FPS, minimum recommended: {}", capacity, fps, minCapacity);
        }
        return true;
    }
}

// Log profiling data
void logProfiling(json& cfg, double fps, size_t cam2AlgSize, size_t alg2DispSize, size_t cam2DispSize) {
    spdlog::debug("Logging profiling data to {}", cfg["Profiling"]["metricsOutputFile"].get<std::string>());
    std::ofstream file(cfg["Profiling"]["metricsOutputFile"].get<std::string>(), std::ios::app);
    file << fmt::format("{},{:.2f},{},{},{}\n", formatTimestamp(std::chrono::system_clock::now()),
                        fps, cam2AlgSize, alg2DispSize, cam2DispSize);
}

// Global shutdown flag
std::atomic<bool> g_shutdown_flag{false};
// Initialize frame counter for synchronization
std::atomic<uint64_t> globalFrameNumber{0};

// Signal handler
void signal_handler(int signum) {
    spdlog::info("Caught signal {}, releasing Lynsyn resources...", signum);
    {
        //LynsynMonitorConcrete::UsbGuard guard(nullptr); // Nullptr as a fallback, assuming no instance available
        lynsyn_prerelease();
        lynsyn_release();
    }
    spdlog::info("Lynsyn resources released. Stopping camera capture and shutting down...");
    //resources.camera-> forceStopCapture();
    //resources.camera-> stopCapture();
    g_shutdown_flag = true;
}

// // Signal handler
// void signal_handler(int signum) {
//     try{
//     // NEW: async-signal-safe  just request shutdown
//     // OLD: called C++ destructors and libusb via UsbGuard (unsafe in signal handlers)
//     spdlog::info("Caught signal {}  requesting shutdown", signum); // NEW
//     g_shutdown_flag = true;                                         // NEW
// }
// // @@
// // -            // Check if power Monitor is running (only if it was initialized)
// // -            if (lynsynInitialized && resources.powerMon && !resources.powerMon->isRunning()) {
// // -                spdlog::warn("[Main] Lynsyn monitor stopped unexpectedly.");
// // -                lynsynInitialized = false; // Prevent this warning from repeating
// // -            }
//             // NEW: removed call to powerMon->isRunning() (method not guaranteed to exist)
//             // OLD:
//             // if (lynsynInitialized && resources.powerMon && !resources.powerMon->isRunning()) {
//             //     spdlog::warn("[Main] Lynsyn monitor stopped unexpectedly.");
//             //     lynsynInitialized = false;
//             // }
// //@@
//   } catch (const std::exception& e) {
//          spdlog::error("Fatal error: {}", e.what());
//          if (resources.powerMon) resources.powerMon->stop();
//          if (resources.tm) resources.tm->shutdown();
// //-        {
// //-            LynsynMonitorConcrete::UsbGuard guard(nullptr); // Fallback USB cleanup
// //-        }
//         // NEW: removed LynsynMonitorConcrete::UsbGuard usage (not visible/needed)
//          return 1;
//      }
// }

// formatTimestamp function implementation

//==================================================================================================
//==================================================================================================
int main(int argc, char* argv[]) {
    // Register signal handlers
    signal(SIGSEGV, signal_handler);
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    // Initialize spdlog
    // Set global log level to debug
    //spdlog::set_level(spdlog::level::debug);
    #ifdef FORCE_DEBUG_LOG
    spdlog::set_level(spdlog::level::debug); // Set to debug if flag is present
    #else
    spdlog::set_level(spdlog::level::debug);  // Otherwise, use the default
    #endif

    // Optional: make logs more readable
    spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%^%l%$] %v");

    spdlog::info("Debug logging enabled");


    spdlog::info("Starting ZeroCopy Pipeline Test at {}", formatTimestamp(std::chrono::system_clock::now()));
    double runSeconds = argc > 1 ? std::stod(argv[1]) : 15.0;

    struct PipelineResources {
        std::unique_ptr<ThreadManager> tm;
        std::unique_ptr<DataConcrete> camera;
        std::unique_ptr<AlgorithmConcrete> algorithm;
        std::unique_ptr<SdlDisplayConcrete> display;
        std::unique_ptr<LynsynMonitorConcrete> powerMon;
        std::unique_ptr<SoCConcrete> soc;
        // ~PipelineResources() {
        //     if (powerMon) powerMon->stop();
        //     if (tm) tm->shutdown();
        // }
        // In PipelineResources destructor
        ~PipelineResources() {
            try {
                if (powerMon) powerMon->stop();
                if (camera) camera->stopCapture();
                if (algorithm) algorithm->stopAlgorithm();
                if (display) display->closeDisplay();
                if (tm) tm->shutdown();
            } catch (...) {
                // Log but don't let exceptions escape from destructor
                spdlog::error("Error during resource cleanup");
            }
}
    } resources;

    json config;
    try {
        if (fs::exists("config.json")) {
            std::ifstream configFile("config.json");
            config = json::parse(configFile);
            spdlog::info("Loaded configuration from config.json");
        } else {
            spdlog::warn("config.json not found. Using defaults.");
        }
    } catch (const std::exception& e) {
        spdlog::error("Failed to parse config.json: {}", e.what());
        return 1;
    }

    // Validate configurations
    spdlog::info("Validating configurations...");
    try {
        // spdlog::debug("Parsed config: {}", config.dump(4));
        if (!Validation::validateMetricsConfig(config)) {
            throw std::runtime_error("Metrics config validation failed");
        }
        spdlog::info("Metrics config validation Passed.");

        if (!Validation::validateCameraConfig(config["CameraConfig"])) {
            throw std::runtime_error("Camera config validation failed");
        }
        spdlog::info("Camera config validation Passed.");

        if (!Validation::validateDisplayConfig(config["DisplayConfig"], config["CameraConfig"])) {
            throw std::runtime_error("Display config validation failed");
        }
        spdlog::info("Display config validation Passed.");

        if (!Validation::validateAlgorithmConfig(config["AlgorithmConfig"])) {
            throw std::runtime_error("Algorithm config validation failed");
        }
        spdlog::info("Algorithm config validation Passed.");

        if (!Validation::validateLynsynConfig(config["LynsynMonitorConfig"])) {
            throw std::runtime_error("Lynsyn config validation failed");
        }
        spdlog::info("Lynsyn config validation Passed.");

        if (!Validation::validateSoCConfig(config["SoCConfig"])) {
            throw std::runtime_error("SoC config validation failed");
        }
        spdlog::info("SoC config validation Passed.");

        if (!Validation::validateProfilingConfig(config["Profiling"])) {
            throw std::runtime_error("Profiling config validation failed");
        }
        spdlog::info("Profiling config validation Passed.");

        if (!Validation::validateSystemBehavior(config["SystemBehavior"])) {
            throw std::runtime_error("System behavior validation failed");
        }
        spdlog::info("System behavior validation Passed.");

    } catch (const std::exception& e) {
        spdlog::error("Configuration validation failed: {}", e.what());
        return 1;
    }
    if (argc <= 1 && config.contains("SystemBehavior")) {
        runSeconds = config["SystemBehavior"].value("autoRunDurationSec", runSeconds);
    }

    spdlog::info("Run duration set to {} seconds", runSeconds);

try {
        auto agg = std::make_shared<SystemMetricsAggregatorConcreteV2>(json{
            {"metrics_csv", config.value("metrics_csv", "/tmp/build/realtime_metrics_0111.csv")},
            {"metrics_json", config.value("metrics_json", "/tmp/build/realtime_metrics0111.ndjson")},
            {"retention_window_sec", config.value("retention_window_sec", 120)}});
            
        spdlog::info("SystemMetricsAggregator initialized. Pass.");
        
        // Initialize shared queues
        spdlog::info("Initializing SharedQueues...");
        auto cam2Alg = std::make_shared<SharedQueue<std::shared_ptr<ZeroCopyFrameData>>>(100);
        auto cam2Disp = std::make_shared<SharedQueue<std::shared_ptr<ZeroCopyFrameData>>>(100);
        auto alg2Disp = std::make_shared<SharedQueue<std::shared_ptr<ZeroCopyFrameData>>>(200);
        spdlog::info("SharedQueues initialized. Pass.");

        int cameraFps = config["CameraConfig"].value("fps", 30);
        Validation::validateQueueCapacity(cam2Alg->capacity(), cameraFps);
        spdlog::info("Queues initialized with capacities: cam2Alg={}/{}, cam2Disp={}/{}, alg2Disp={}/{}",
                     cam2Alg->size(), cam2Alg->capacity(), cam2Disp->size(), cam2Disp->capacity(),
                     alg2Disp->size(), alg2Disp->capacity());
        spdlog::info("Queue capacity validated. Pass.");


        // Initialize aggregator components
        resources.tm = std::make_unique<ThreadManager>();
        spdlog::info("ThreadManager initialized. Pass.");

        resources.soc = std::make_unique<SoCConcrete>(agg);
        SoCConfig socCfg{
            config["SoCConfig"].value("pollIntervalMs", 1000),
            config["SoCConfig"].value("customCommand", "tegrastats --interval 1000"),
            config["SoCConfig"].value("exportCSV", false),
            config["SoCConfig"].value("csvPath", "")
        };
        if (!resources.soc->initializeSoC()) {
            throw std::runtime_error("SoC initialization failed");
        }
        spdlog::info("SoC initialized. Pass.");


//================================================================================================
//                 power monitor
//=======================================================================================================
        spdlog::info("Power monitor Stating.");
        resources.powerMon = std::make_unique<LynsynMonitorConcrete>(agg, *resources.tm);
        spdlog::info("Power monitor Lynsysn Configure.");
        LynsynMonitorConfig lynCfg{
            config["LynsynMonitorConfig"].value("outputCSV", "/tmp/lynsyn_output.csv"),
            config["LynsynMonitorConfig"].value("periodSampling", true),
            config["LynsynMonitorConfig"].value("durationSec", 20.0),
            config["LynsynMonitorConfig"].value("coreMask", static_cast<uint32_t>(15)),
            config["LynsynMonitorConfig"].value("startBreakpoint", 0ULL),
            config["LynsynMonitorConfig"].value("endBreakpoint", 0ULL)
        };
       spdlog::debug("[LynsynMonitorConfig] Lynsyn Monitor Config: {{PASS !!}}"
              "\n outputCSV: {}"
              "\n periodSampling: {}"
              "\n durationSec: {}"
              "\n coreMask: {}"
              "\n startBreakpoint: {}"
              "\n endBreakpoint: {}",
              lynCfg.outputCSV, lynCfg.periodSampling, lynCfg.durationSec,
              lynCfg.coreMask, lynCfg.startBreakpoint, lynCfg.endBreakpoint);

        // ====================================================================================
        // MODIFICATION: Explicitly handle Lynsyn initialization failure and allow continuation
        // ====================================================================================

        // LynsynMonitor initialization
        spdlog::info("[LynsynMonitorConfig] Power monitor Lynsyn Monitor Starting.");
        
        bool lynsynInitialized = false; // Flag to track initialization status

        if (!resources.powerMon->configure(lynCfg) || !resources.powerMon->initialize()) {
            spdlog::warn("[LynsynMonitorConfig] Lynsyn initialization failed - continuing without power monitoring");
            
        } else {
            lynsynInitialized = true;
            resources.powerMon->setErrorCallback([](const std::string& msg) {
                spdlog::error("[Lynsyn Error] {}", msg);
            });
            resources.powerMon->startMonitoring();
            spdlog::info("LynsynMonitor initialized and started. Pass.");
           
        }
        if (!lynsynInitialized) {
            spdlog::warn("Lynsyn initialization failed after multiple attempts. The application will continue without power monitoring.");
        }
         // ... Camera initialization follows ...
        // Camera initialization
        spdlog::info("[DataConcrete] Camera initialization.");
        resources.camera = std::make_unique<DataConcrete>(cam2Alg, cam2Disp, agg);
        spdlog::info("[DataConcrete] Camera Configure.");
        CameraConfig camCfg{
            config["CameraConfig"].value("width", 340),
            config["CameraConfig"].value("height", 240),
            config["CameraConfig"].value("fps", 60),
            stringToPixelFormat(config["CameraConfig"].value("pixelFormat", "YUYV"))
        };
        if (!resources.camera->openDevice("/dev/video0") ||
            !resources.camera->configure(camCfg) //||
           // !resources.camera->startCapture() //// should be startCapture   or wait for the algorithm to be ready?
            ) {
            throw std::runtime_error("Camera initialization failed");
        }
        spdlog::info("[DataConcrete] Camera initialized and capture started. Pass.");
        
        // Algorithm initialization
        spdlog::info("[AlgorithmConcrete] Algorithm Starting.");
        spdlog::debug("[AlgorithmConcrete] Cam2Alg status:Size {}.",cam2Alg->size());
        spdlog::debug("[AlgorithmConcrete] Cam2Alg status size: {}.",alg2Disp->size());

        resources.algorithm = std::make_unique<AlgorithmConcrete>(cam2Alg, alg2Disp, *resources.tm, agg);

        AlgorithmConfig algCfg{
            config["AlgorithmConfig"].value("concurrencyLevel", 4),
            stringToAlgorithmType(config["AlgorithmConfig"].value("algorithmType", "Invert")),
            config["AlgorithmConfig"].value("modelPath", ""),
            config["AlgorithmConfig"].value("matrixSize", 512),
            config["AlgorithmConfig"].value("mandelbrotIter", 100),
            config["AlgorithmConfig"].value("blurRadius", 5),
            config["AlgorithmConfig"].value("medianWindowSize", 5),
            config["AlgorithmConfig"].value("useGPU", false),
            OpticalFlowConfig{}
        };
        // Ensure all resources (queues, aggregators, etc.) are fully initialized before starting threads.
        if (!cam2Alg || !alg2Disp || !agg) {
            if(!cam2Alg) spdlog::debug("[AlgorithmConcrete] Cam2Alg queue is not initialized");
            if(!alg2Disp) spdlog::debug("[AlgorithmConcrete] Alg2Disp queue is not initialized");
            if(!agg) spdlog::debug("[AlgorithmConcrete] Aggregator is not initialized");
            throw std::runtime_error("[AlgorithmConcrete]  Queues or aggregator not properly initialized");
        }
        spdlog::info("[DataConcrete] Camera Starting !!!!!.");
        resources.camera->startCapture(); // should be startCapture   or wait for the algorithm to be ready?
        // Add a small delay to ensure camera is fully started before algorithm begins processing
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        spdlog::info("[AlgorithmConcrete] Algorithm Start!!!!!!.");
        resources.algorithm->startAlgorithm();

        //resources.algorithm->startAlgorithm();
        spdlog::info("Algorithm initialized and started. Pass.");


        // Ensure all resources (queues, aggregators, etc.) are fully initialized before starting threads.
        if (!cam2Alg || !alg2Disp || !agg) {
            if(!cam2Alg) spdlog::debug("[SdlDisplayConcrete] Cam2Alg queue is not initialized");
            if(!alg2Disp) spdlog::debug("[SdlDisplayConcrete] Alg2Disp queue is not initialized");
            if(!agg) spdlog::debug("[SdlDisplayConcrete] Aggregator is not initialized");
            throw std::runtime_error("[SdlDisplayConcrete] Queues or aggregator not properly initialized");}

        resources.display = std::make_unique<SdlDisplayConcrete>(cam2Disp, alg2Disp, agg);
        DisplayConfig dspCfg(
            config["DisplayConfig"].value("width", 320),
            config["DisplayConfig"].value("height", 240),
            config["DisplayConfig"].value("fullscreen", false),
            "Pipeline Display"
        );
        spdlog::info("[DisplayConfig] Display Initialization !!!!.");
        spdlog::debug("[DisplayConfig] Display status:Width {} Height {}.",dspCfg.width,dspCfg.height);

        if (!resources.display->initializeDisplay(dspCfg.width, dspCfg.height)) throw std::runtime_error("Display initialization failed");
        spdlog::info("[DisplayConfig] Display initialized. Pass.");

    
    //========================================================================================================
    //================  MAIN LOOP ============================================================================
    //========================================================================================================
        // main loop
        spdlog::info("[Main] Starting Main Execution Loop");
        auto startTime = std::chrono::steady_clock::now();
        double samplingIntervalMs = config["Profiling"].value("samplingIntervalMs", 1000.0);
        double pauseDurationSec = config["SystemBehavior"].value("pauseDurationSec", 1.0);
        double targetFPS = config["SystemBehavior"].value("targetFPS", 60.0);
        bool paused = false;
        size_t framesProcessed = 0;
        auto lastLogTime = startTime;
        spdlog::info("[Main] Main loop variables initialized. Pass.");

        // Main processing loop
        // ====================================================================================
        // MODIFICATION: Explicitly handle Lynsyn initialization failure and allow continuation
        // ====================================================================================

        // Give components time to initialize properly
        std::this_thread::sleep_for(std::chrono::milliseconds(100));

        // In Main
        try {
            // ... inside the try block in main() ...
        spdlog::info("[Main] Main loop starting... Here !!");
        // In your main function's main loop, add these improvements:
        while (resources.display && resources.display->is_Running() && !g_shutdown_flag) {
        //while (resources.display->is_Running() && !g_shutdown_flag) {
            spdlog::debug("[Main] Main Display is Running.");
            auto frameStart = std::chrono::steady_clock::now();
            if (paused) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
                continue;
            }

            // Process frame
            uint64_t currentFrame = globalFrameNumber++;

            if (!cam2Disp->isEmpty()) {
                  spdlog::debug("[Main] Cam2Disp has frame");
              }else {
                  spdlog::debug("[Main] Cam2Disp is empty");
              }
            if (!alg2Disp->isEmpty()) {
                spdlog::debug("[Main] Alg2Disp has frame");
             } else {   
                spdlog::debug("[Main] Alg2Disp is empty"); }

            // Process camera frame
            resources.display->renderAndPollEvents();
            framesProcessed++;

            // Log metrics for the frame
            agg->logFrame(currentFrame);
//=================================================================================================
            // // Check component health
            // if (!resources.camera->isStreaming()) {
            //     spdlog::error("[Main] Camera streaming stopped unexpectedly");
            //     break;
            // }
            //  spdlog::info("[Main] Camera streaming checked. Pass."); // Too verbose

            //  // Check if algorithm is running
            //  if (!resources.algorithm->isRunning()) {
            // spdlog::error("[Main] Algorithm stopped unexpectedly");
            // break;
            // }

            // // Check if power Monitor is running
            // // if (resources.powerMon && !resources.powerMon->isRunning()) {
            // //     spdlog::warn("Lynsyn monitor stopped unexpectedly");
            // // }

            //  // Check if power Monitor is running
            // if (lynsynInitialized && !resources.powerMon->isRunning()) {
            //     spdlog::warn("[Main] Lynsyn monitor stopped unexpectedly.");
            //     // Optionally, you could try to restart it or just prevent this message from repeating.
            //     lynsynInitialized = false; // Prevent this warning from repeating
            // }
//======================================================================================================
        // Check component health with better error handling
            if (resources.camera && !resources.camera->isStreaming()) {
                spdlog::error("[Main] Camera streaming stopped unexpectedly");
                break;
            }
            
            if (resources.algorithm && !resources.algorithm->isRunning()) {
                spdlog::error("[Main] Algorithm stopped unexpectedly");
                break;
            }

            // Check if power Monitor is running (only if it was initialized)
            if (lynsynInitialized && resources.powerMon && !resources.powerMon->isRunning()) {
                spdlog::warn("[Main] Lynsyn monitor stopped unexpectedly.");
                lynsynInitialized = false; // Prevent this warning from repeating
            }

            // ====================================================================================
            // END OF MODIFICATIONS
            // ====================================================================================
             
             // Log profiling data
            auto now = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration<double, std::milli>(now - lastLogTime);
            if (elapsed.count() >= samplingIntervalMs) {
                double fps = framesProcessed / (elapsed.count() / 1000.0);
                logProfiling(config, fps, cam2Alg->size(), alg2Disp->size(), cam2Disp->size());
                spdlog::info("[Log Profiling :]FPS: {:.2f} | Queues: Cam->Alg: {}/{}, Alg->Disp: {}/{}, Cam->Disp: {}/{}",
                             fps, cam2Alg->size(), cam2Alg->capacity(),
                             alg2Disp->size(), alg2Disp->capacity(),
                             cam2Disp->size(), cam2Disp->capacity());
                lastLogTime = now;
                framesProcessed = 0;
                spdlog::info("Profiling data logged. Pass.");
            }

            if (cam2Alg->isFull() || alg2Disp->isFull() || cam2Disp->isFull()) {
                spdlog::warn("Queue overflow, pausing...");
                resources.camera->pauseCapture();
                paused = true;
                std::this_thread::sleep_for(std::chrono::duration<double>(pauseDurationSec));
                resources.camera->resumeCapture();
                paused = false;
                spdlog::info("Queue overflow handled and camera resumed. Pass.");
            }
            // Check runtime limit
            if (std::chrono::duration<double>(now - startTime).count() > runSeconds) {
                spdlog::info("Runtime limit reached. Pass.");
                break;
            }

            // Regulate frame rate
            auto frameEnd = std::chrono::steady_clock::now();
            auto frameTime = std::chrono::duration<double>(frameEnd - frameStart);
            if (frameTime.count() < 1.0 / targetFPS) {
                std::this_thread::sleep_for(std::chrono::duration<double>(1.0 / targetFPS - frameTime.count()));
            }
        }

        }catch (const std::exception& e) {
        // Catch any exceptions in the main loop
            spdlog::error("Main caught exception: {} (type: {})", e.what(), typeid(e).name());
            return 1;
            }
        spdlog::info("Shutting down pipeline...");
        if (resources.powerMon) resources.powerMon->stop();
        spdlog::info("LynsynMonitor stopped. Pass.");
        if (resources.camera) resources.camera->stopCapture();
        spdlog::info("Camera capture stopped. Pass.");
        if (resources.algorithm) resources.algorithm->stopAlgorithm();
        spdlog::info("Algorithm stopped. Pass.");
        if (resources.display) resources.display->closeDisplay();
        spdlog::info("Display closed. Pass.");
        if (resources.tm) resources.tm->shutdown();
        spdlog::info("ThreadManager shut down. Pass.");


        spdlog::info("Exporting metrics...");
        if (agg) {
            agg->exportToCSV("final_metrics.csv");
            agg->exportToJSON("final_metrics.json");
            spdlog::info("Metrics exported successfully. Pass.");
        }

    // } catch (const std::exception& e) {
    //     spdlog::error("Fatal error: {}", e.what());
    //     if (resources.powerMon) resources.powerMon->stop();
    //     if (resources.tm) resources.tm->shutdown();
    //     {
    //         LynsynMonitorConcrete::UsbGuard guard(nullptr); // Fallback USB cleanup
    //     }
    //     return 1;
    // }

    // add proper cleanup and release resources
    // At the end of your main function, add explicit cleanup:
    spdlog::info("Shutting down pipeline...");
    try {
        if (resources.powerMon) {
            resources.powerMon->stop();
            resources.powerMon.reset();
        }
        if (resources.camera) {
            resources.camera->stopCapture();
            resources.camera.reset();
        }
        if (resources.algorithm) {
            resources.algorithm->stopAlgorithm();
            resources.algorithm.reset();
        }
        if (resources.display) {
            resources.display->closeDisplay();
            resources.display.reset();
        }
        if (resources.tm) {
            resources.tm->shutdown();
            resources.tm.reset();
        }
        if (resources.soc) {
            resources.soc.reset();
        }
        
        spdlog::info("Pipeline shutdown completed");
    } catch (const std::exception& e) {
        spdlog::error("Error during shutdown: {}", e.what());
    }
        spdlog::info("Pipeline test completed successfully");
        return 0;
}
  catch (const std::exception& e) {
        spdlog::error("Fatal error: {}", e.what());
        if (resources.powerMon) resources.powerMon->stop();
        if (resources.tm) resources.tm->shutdown();
        // {
        //     //LynsynMonitorConcrete::UsbGuard guard(nullptr); // Fallback USB cleanup
        // }
        return 1;
    }
}
