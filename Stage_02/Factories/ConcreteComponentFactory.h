// //concreteComponentFactory.h


#pragma once

#include "../Stage_02/Factories/systemProfilingFactory.h"
#include "../Stage_01/Factories/SystemCaptureFactory.h"
#include "../Stage_01/Concretes/SoCConcrete.h"
#include "../Stage_01/Concretes/AlgorithmConcrete.h"
#include "../Stage_01/Concretes/DataConcrete.h"
#include "../Stage_01/Concretes/SystemProfilingConcrete.h" // Include SystemProfilingConcrete
#include "../Stage_01/Concretes/SdlDisplayConcrete.h"  // <-- Include your Display

#include <memory>
#include <string>
#include <stdexcept>
#include <spdlog/spdlog.h>

class ConcreteComponentFactory {
public:
    ConcreteComponentFactory() {
        try {
            // 1) Create SoC, Algorithm, Camera
            auto soc    = std::make_shared<SoCConcrete>();
            auto algo   = std::make_shared<AlgorithmConcrete>();
            auto camera = std::make_shared<DataConcrete>();

            // 2) Optionally create a Display
            auto display = std::make_shared<SdlDisplayConcrete>();

            // 3) Construct the capture factory with SoC, algo, camera, and pass in the display
            captureFactory_ = std::make_unique<SystemCaptureFactory>(soc, algo, camera);
            captureFactory_->setDisplay(display); 
            // (Or if your constructor accepts it: 
            //captureFactory_ = std::make_unique<SystemCaptureFactory>(soc, algo, camera, display);
            // That depends on how your SystemCaptureFactory is defined.)

            // 4) Build a profiling factory. The capture factory implements ISystemProfiling.
           // profilingFactory_ = std::make_unique<SystemProfilingFactory>(*captureFactory_, /*cameraCount=*/1);


            // 5) Build a profiling factory. The capture factory implements ISystemProfiling.
            profilingFactory_ = std::make_unique<SystemProfilingFactory>(*ProfilingConcrete_, /*cameraCount=*/1);
           // profilingFactory_ = std::make_unique<SystemProfilingFactory>(*ProfilingConcrete_);

        } catch (const std::exception& ex) {
            throw std::runtime_error("[ConcreteComponentFactory] Initialization failed: " 
                                     + std::string(ex.what()));
        }
    }

    // Start system with given camera + algorithm configs, plus a CSV file for metrics logging
    void startSystem(const CameraConfig& camConfig,
                     const AlgorithmConfig& algoConfig,
                     const std::string& csvFilePath)
    {
        try {
            // 1) Initialize capture
            captureFactory_->initializeCapture(camConfig, algoConfig);
            // 2) Start profiling
            profilingFactory_->startProfiling(csvFilePath);
            spdlog::info("[ConcreteComponentFactory] System started.");
        } 
        catch (const std::exception& ex) {
            throw std::runtime_error("[ConcreteComponentFactory] startSystem failed: " 
                                     + std::string(ex.what()));
        }
    }

    // Stop everything
    void stopSystem() {
        try {
            profilingFactory_->stopProfiling();
            captureFactory_->stopCapture();
            spdlog::info("[ConcreteComponentFactory] System fully stopped.");
        } 
        catch (const std::exception& ex) {
            spdlog::error("[ConcreteComponentFactory] Error stopping system: {}", ex.what());
        }
    }

private:
    std::unique_ptr<SystemCaptureFactory>   captureFactory_;
    std::unique_ptr< SystemProfilingConcrete> ProfilingConcrete_;
    std::unique_ptr<SystemProfilingFactory> profilingFactory_;
};

//==================================

// #pragma once

// //#include "systemProfilingFactory.h"
// #include "../Stage_02/Factories/systemProfilingFactory.h"
// #include "../Stage_01/Factories/SystemCaptureFactory.h"
// #include "../Stage_01/Concretes/SoCConcrete.h"
// #include "../Stage_01/Concretes/AlgorithmConcrete.h"
// #include "../Stage_01/Concretes/DataConcrete.h"

// #include <memory>
// #include <string>
// #include <stdexcept>
// #include <spdlog/spdlog.h>

// /**
//  * @class ConcreteComponentFactory
//  * @brief Demonstrates how to tie together SystemCaptureFactory (which publishes metrics)
//  *        and SystemProfilingFactory (which consumes metrics), among other things.
//  *
//  * Usage:
//  *  1. Construct the ConcreteComponentFactory (which sets up SoC, camera(s), algorithm).
//  *  2. Call startSystem() with config + CSV path to initialize capture & start profiling.
//  *  3. Call stopSystem() to gracefully shut down everything.
//  */
// class ConcreteComponentFactory {
// public:
//     ConcreteComponentFactory() {
//         try {
//             // Example: shared SoC, Algorithm, single camera
//             auto soc    = std::make_shared<SoCConcrete>();
//             auto algo   = std::make_shared<AlgorithmConcrete>();
//             auto camera = std::make_shared<DataConcrete>();

//             // Build the capture factory with 1 camera
//             captureFactory_ = std::make_unique<SystemCaptureFactory>(soc, algo, camera);

//             // Build a profiling factory (the SystemCaptureFactory implements ISystemProfiling)
//             // Here we specify "1" cameraCount for the SystemProfilingFactory
//             profilingFactory_ = std::make_unique<SystemProfilingFactory>(*captureFactory_, /*cameraCount=*/1);
//         }
//         catch (const std::exception& ex) {
//             throw std::runtime_error("[ConcreteComponentFactory] Initialization failed: " + std::string(ex.what()));
//         }
//     }

//     // Start system with given camera + algorithm configs, plus a CSV file for metrics logging
//     void startSystem(const CameraConfig& camConfig,
//                      const AlgorithmConfig& algoConfig,
//                      const std::string& csvFilePath)
//     {
//         try {
//             captureFactory_->initializeCapture(camConfig, algoConfig);
//             profilingFactory_->startProfiling(csvFilePath);
//             spdlog::info("[ConcreteComponentFactory] System started.");
//         } 
//         catch (const std::exception& ex) {
//             throw std::runtime_error("[ConcreteComponentFactory] startSystem failed: " + std::string(ex.what()));
//         }
//     }

//     // Stop everything
//     void stopSystem() {
//         try {
//             profilingFactory_->stopProfiling();
//             captureFactory_->stopCapture();
//             spdlog::info("[ConcreteComponentFactory] System fully stopped.");
//         } 
//         catch (const std::exception& ex) {
//             spdlog::error("[ConcreteComponentFactory] Error stopping system: {}", ex.what());
//         }
//     }

// private:
//     std::unique_ptr<SystemCaptureFactory>   captureFactory_;
//     std::unique_ptr<SystemProfilingFactory> profilingFactory_;
// };



// /*
// 3. ConcreteComponentFactory (updated)
// This class demonstrates how you might instantiate the entire pipeline: 
// create a SystemCaptureFactory (which is the ISystemProfiling publisher) and a SystemProfilingFactory (metrics consumer).

// */
// #pragma once

// #include "SystemProfilingFactory.h"
// #include "../Stage_01/Factories/SystemCaptureFactory.h"
// #include "../Stage_01/Concretes/SoCConcrete.h"
// #include "../Stage_01/Concretes/AlgorithmConcrete.h"
// #include "../Stage_01/Concretes/DataConcrete.h"

// #include <memory>
// #include <string>
// #include <stdexcept>
// #include <spdlog/spdlog.h>

// /**
//  * @class ConcreteComponentFactory
//  * @brief Demonstrates how to tie together SystemCaptureFactory (metrics publisher) 
//  *        and SystemProfilingFactory (metrics consumer) in a single place.
//  *
//  * Usage:
//  *   1. Construct ConcreteComponentFactory().
//  *   2. Call startSystem(csvFilePath) to initialize capture (cameras, SoC, algorithm) 
//  *      and start profiling, logging metrics to CSV.
//  *   3. Call stopSystem() to gracefully shut down.
//  */
// class ConcreteComponentFactory {
// public:
//     ConcreteComponentFactory() {
//         try {
//             // Create shared SoC, Algorithm, and two cameras
//             auto soc       = std::make_shared<SoCConcrete>();
//             auto algo      = std::make_shared<AlgorithmConcrete>();
//          //   auto algo      = std::make_shared<AlgorithmConcrete>(someOtherIAlgorithmPtr);

//             auto camera0   = std::make_shared<DataConcrete>();
//             //auto camera1   = std::make_shared<DataConcrete>();

//             // Construct SystemCaptureFactory with these components
//             captureFactory_ = std::make_unique<SystemCaptureFactory>(
//                 soc, 
//                 algo, 
//                 camera0, 
//               //  camera1
//             );

//             // ProfilingFactory that queries from captureFactory_ (ISystemProfiling)
//             profilingFactory_ = std::make_unique<SystemProfilingFactory>(*captureFactory_);
//         } 
//         catch (const std::exception& ex) {
//             throw std::runtime_error("[ConcreteComponentFactory] Initialization failed: " + std::string(ex.what()));
//         }
//     }

//     /**
//      * @brief Start the system: initialize capture and start profiling.
//      * @param csvFilePath CSV file to log performance metrics.
//      */
//     void startSystem(const CameraConfig& camConfig,
//                      const AlgorithmConfig& algoConfig,
//                      const std::string& csvFilePath)
//     {
//         try {
//             // Initialize camera + algorithm + SoC
//             captureFactory_->initializeCapture(camConfig, algoConfig);
//             // Start profiling
//             profilingFactory_->startProfiling(csvFilePath);

//             spdlog::info("[ConcreteComponentFactory] System started.");
//         } 
//         catch (const std::exception& ex) {
//             throw std::runtime_error("[ConcreteComponentFactory] Failed to start system: " + std::string(ex.what()));
//         }
//     }

//     /**
//      * @brief Stop the system: stops profiling and capture threads.
//      */
//     void stopSystem() {
//         try {
//             profilingFactory_->stopProfiling();
//             captureFactory_->stopCapture();
//             spdlog::info("[ConcreteComponentFactory] System stopped.");
//         } 
//         catch (const std::exception& ex) {
//             spdlog::error("[ConcreteComponentFactory] Warning: Failed to stop system properly: {}", ex.what());
//         }
//     }

// private:
//     std::unique_ptr<SystemCaptureFactory>   captureFactory_;   ///< Manages camera & algo capture
//     std::unique_ptr<SystemProfilingFactory> profilingFactory_; ///< Logs metrics to CSV
// };

