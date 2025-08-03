
// main_test.cpp
#include <iostream>
#include <chrono>
#include <thread>
#include <memory>
#include <vector>
#include <limits>
#include <SDL2/SDL.h>
#include <spdlog/spdlog.h>

// Include our test framework.
#include "SystemTestImpl.h"

int main() {
    // Initialize SDL in the main thread.
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::cerr << "SDL_Init Error: " << SDL_GetError() << std::endl;
        return 1;
    }
    spdlog::info("SDL initialized in main thread.");

    spdlog::info("Starting System Test...");

    // Base test configuration.
    SystemTest::TestConfig baseConfig;
    baseConfig.enableCapture   = true;
    baseConfig.enableDisplay   = true;
    baseConfig.enableAlgorithm = true;
    baseConfig.algorithms      = { AlgorithmType::Invert };
    baseConfig.duration        = std::chrono::seconds(10);

    // Create a SystemTestImpl instance.
    SystemTestImpl testRunner;

// ---- Test 3: Algorithm Loop Only ----
    std::cout << "\n[MAIN] Running Algorithm Loop Test:" << std::endl;
    {
        SystemTest::TestConfig algoConfig = baseConfig;
        algoConfig.enableDisplay = false;  // Only test capture and algorithm.
        if (!testRunner.testAlgorithmLoop(algoConfig)) {
            std::cerr << "[MAIN] Algorithm Loop Test FAILED." << std::endl;
        } else {
            std::cout << "[MAIN] Algorithm Loop Test PASSED." << std::endl;
        }
        std::cout << "Press ENTER to proceed to the next test..." << std::endl;
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }

    // ---- Test 1: Capture Loop Only ----
    std::cout << "\n[MAIN] Running Capture Loop Test:" << std::endl;
    {
        SystemTest::TestConfig captureConfig = baseConfig;
        captureConfig.enableAlgorithm = false;
        captureConfig.enableDisplay   = false;
        if (!testRunner.testCaptureLoop(captureConfig)) {
            std::cerr << "[MAIN] Capture Loop Test FAILED." << std::endl;
        } else {
            std::cout << "[MAIN] Capture Loop Test PASSED." << std::endl;
        }
        std::cout << "Press ENTER to proceed to the next test..." << std::endl;
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }

    // ---- Test 2: Display Loop Only ----
    std::cout << "\n[MAIN] Running Display Loop Test:" << std::endl;
    {
        SystemTest::TestConfig displayConfig = baseConfig;
        displayConfig.enableAlgorithm = false; // Only test capture and display.
        if (!testRunner.testDisplayLoop(displayConfig)) {
            std::cerr << "[MAIN] Display Loop Test FAILED." << std::endl;
        } else {
            std::cout << "[MAIN] Display Loop Test PASSED." << std::endl;
        }
        std::cout << "Press ENTER to proceed to the next test..." << std::endl;
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }

    // ---- Test 3: Algorithm Loop Only ----
    std::cout << "\n[MAIN] Running Algorithm Loop Test:" << std::endl;
    {
        SystemTest::TestConfig algoConfig = baseConfig;
        algoConfig.enableDisplay = false;  // Only test capture and algorithm.
        if (!testRunner.testAlgorithmLoop(algoConfig)) {
            std::cerr << "[MAIN] Algorithm Loop Test FAILED." << std::endl;
        } else {
            std::cout << "[MAIN] Algorithm Loop Test PASSED." << std::endl;
        }
        std::cout << "Press ENTER to proceed to the next test..." << std::endl;
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }

    // ---- Test 4: Full Pipeline Test ----
    std::cout << "\n[MAIN] Running Full Pipeline Test:" << std::endl;
    {
        if (!testRunner.runTest(baseConfig)) {
            std::cerr << "[MAIN] Full Pipeline Test FAILED." << std::endl;
        } else {
            std::cout << "[MAIN] Full Pipeline Test PASSED." << std::endl;
        }
        std::cout << "Press ENTER to exit..." << std::endl;
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }

    SDL_Quit();
    spdlog::info("SDL quit. Exiting main.");
    return 0;
}




//=========================================================================
// #include <iostream>
// #include <chrono>
// #include <thread>
// #include <memory>
// #include <vector>
// #include <limits>
// #include <SDL2/SDL.h>
// #include <spdlog/spdlog.h>

// // Include our test framework.
// #include "SystemTestImpl.h"

// // Main test entry point.
// int main() {
//     // Ensure SDL is initialized in the main thread.
//     if (SDL_Init(SDL_INIT_VIDEO) != 0) {
//         std::cerr << "SDL_Init Error: " << SDL_GetError() << std::endl;
//         return 1;
//     }
//     spdlog::info("SDL initialized in main thread.");

//     spdlog::info("Starting System Test...");

//     // Create a test configuration that we can modify per test.
//     SystemTest::TestConfig baseConfig;
//     baseConfig.enableCapture   = true;
//     baseConfig.enableDisplay   = true;
//     baseConfig.enableAlgorithm = true;
//     baseConfig.algorithms      = { AlgorithmType::Invert };
//     baseConfig.duration        = std::chrono::seconds(10);

//     // Create a SystemTestImpl instance.
//     SystemTestImpl testRunner;


//     // Test 2: Display Loop Only.
//     std::cout << "\n[MAIN] Running Display Loop Test:" << std::endl;
//     {
//         // Enable capture and display only; disable algorithm processing.
//         SystemTest::TestConfig displayConfig = baseConfig;
//         displayConfig.enableAlgorithm = false;
//         if (!testRunner.testDisplayLoop(displayConfig)) {
//             std::cerr << "[MAIN] Display Loop Test FAILED." << std::endl;
//         } else {
//             std::cout << "[MAIN] Display Loop Test PASSED." << std::endl;
//         }
//         std::cout << "Press ENTER to proceed to the next test..." << std::endl;
//         std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
//     }

//     // Test 1: Capture Loop Only.
//     std::cout << "\n[MAIN] Running Capture Loop Test:" << std::endl;
//     {
//         // Disable algorithm and display for this test.
//         SystemTest::TestConfig captureConfig = baseConfig;
//         captureConfig.enableAlgorithm = false;
//         captureConfig.enableDisplay   = false;
//         if (!testRunner.testCaptureLoop(captureConfig)) {
//             std::cerr << "[MAIN] Capture Loop Test FAILED." << std::endl;
//         } else {
//             std::cout << "[MAIN] Capture Loop Test PASSED." << std::endl;
//         }
//         std::cout << "Press ENTER to proceed to the next test..." << std::endl;
//         std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
//     }

//     // Test 2: Display Loop Only.
//     std::cout << "\n[MAIN] Running Display Loop Test:" << std::endl;
//     {
//         // Enable capture and display only; disable algorithm processing.
//         SystemTest::TestConfig displayConfig = baseConfig;
//         displayConfig.enableAlgorithm = false;
//         if (!testRunner.testDisplayLoop(displayConfig)) {
//             std::cerr << "[MAIN] Display Loop Test FAILED." << std::endl;
//         } else {
//             std::cout << "[MAIN] Display Loop Test PASSED." << std::endl;
//         }
//         std::cout << "Press ENTER to proceed to the next test..." << std::endl;
//         std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
//     }

//     // Test 3: Algorithm Loop Only.
//     std::cout << "\n[MAIN] Running Algorithm Loop Test:" << std::endl;
//     {
//         // Enable capture and algorithm; disable display.
//         SystemTest::TestConfig algoConfig = baseConfig;
//         algoConfig.enableDisplay = false;
//         if (!testRunner.testAlgorithmLoop(algoConfig)) {
//             std::cerr << "[MAIN] Algorithm Loop Test FAILED." << std::endl;
//         } else {
//             std::cout << "[MAIN] Algorithm Loop Test PASSED." << std::endl;
//         }
//         std::cout << "Press ENTER to proceed to the next test..." << std::endl;
//         std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
//     }

//     // Test 4: Full Pipeline Test.
//     std::cout << "\n[MAIN] Running Full Pipeline Test:" << std::endl;
//     {
//         // Enable capture, algorithm, and display.
//         if (!testRunner.runTest(baseConfig)) {
//             std::cerr << "[MAIN] Full Pipeline Test FAILED." << std::endl;
//         } else {
//             std::cout << "[MAIN] Full Pipeline Test PASSED." << std::endl;
//         }
//         std::cout << "Press ENTER to exit..." << std::endl;
//         std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
//     }

//     SDL_Quit();
//     spdlog::info("SDL quit. Exiting main.");
//     return 0;
// }




//===============================================================================
// // main_thread_1.h
// #include <iostream>
// #include <cstring>
// #include <thread>
// #include <chrono>
// #include <atomic>
// #include <mutex>
// #include <vector>
// #include <algorithm>
// #include <cmath>
// #include <sstream>
// #include <chrono>

// // Disable SDL's redefinition of main
// #define SDL_MAIN_HANDLED
// #include <SDL2/SDL.h>
// #include <SDL2/SDL_ttf.h>

// // // Interfaces
// // #include "Stage_01/Interfaces/IDisplay.h"

// // // Shared Structures
// // #include "../SharedStructures/DisplayConfig.h"

// // // Thread Management
// // #include "../SharedStructures/ThreadManager.h"

// // // Concrete Implementations
// // #include "../Concretes/SdlDisplayConcrete_new.h"

// // Include shared queue and frame data:
// #include "Stage_01/SharedStructures/SharedQueue.h"
// #include "Stage_01/SharedStructures/FrameData.h"

// // DataConcrete Camera Implementation
// #include "Stage_01/Concretes/DataConcrete_new.h"
// // // Thread Management
//  #include "Stage_01/SharedStructures/ThreadManager.h"


// // Constants
// const int CAPTURE_WIDTH = 640;
// const int CAPTURE_HEIGHT = 480;
// const int WINDOW_WIDTH = 1280;
// const int WINDOW_HEIGHT = 480;

// // Shared resources
// std::atomic<bool> running(true);
// std::mutex bufferMutex;
// std::vector<uint8_t> sharedRGBBuffer(CAPTURE_WIDTH * CAPTURE_HEIGHT * 3);

// void yuyvToRGB(const uint8_t* yuyv, uint8_t* rgb, int width, int height) {
//     // Conversion implementation (verified correct)
//     for(int i = 0; i < width*height*2; i += 4) {
//         // ... existing conversion logic ...
//     }
// }

// int main() {
//     // SDL Initialization
//     SDL_Init(SDL_INIT_VIDEO);
//     TTF_Init();
    
//     SDL_Window* window = SDL_CreateWindow("Camera Feed", 
//         SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
//         WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_SHOWN);
    
//     SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, 
//         SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

//     // Initialize camera pipeline
//     auto displayQueue = std::make_shared<SharedQueue<FrameData>>(10);
//     DataConcrete camera(displayQueue, nullptr);  // Only display queue
    
//     if(!camera.openDevice("/dev/video0") || 
//        !camera.configure({CAPTURE_WIDTH, CAPTURE_HEIGHT}) ||
//        !camera.startStreaming()) {
//         // Error handling
//     }

//     // Create RGB texture
//     SDL_Texture* texture = SDL_CreateTexture(renderer,
//         SDL_PIXELFORMAT_RGB24, SDL_TEXTUREACCESS_STREAMING,
//         CAPTURE_WIDTH, CAPTURE_HEIGHT);

//     // Camera processing thread
//     ThreadManager threads;
//     threads.addThread("Camera", std::thread([&]{
//         std::vector<uint8_t> localRGB(CAPTURE_WIDTH * CAPTURE_HEIGHT * 3);
//         while(running) {
//             FrameData frame;
//             if(displayQueue->pop(frame)) {
//                 yuyvToRGB(frame.dataVec.data(), localRGB.data(), 
//                          CAPTURE_WIDTH, CAPTURE_HEIGHT);
                
//                 // Verify conversion
//                 if(localRGB[0] == 0 && localRGB[1] == 0 && localRGB[2] == 0) {
//                     std::cerr << "Black frame detected!\n";
//                 }

//                 {
//                     std::lock_guard<std::mutex> lock(bufferMutex);
//                     memcpy(sharedRGBBuffer.data(), localRGB.data(), localRGB.size());
//                 }
//             }
//             std::this_thread::sleep_for(std::chrono::milliseconds(16));
//         }
//     }));

//     // Main render loop
//     uint32_t frameCount = 0;
//     auto lastFpsUpdate = SDL_GetTicks();
    
//     while(running) {
//         SDL_Event e;
//         while(SDL_PollEvent(&e)) {
//             if(e.type == SDL_QUIT) running = false;
//         }

//         // Update texture
//         std::vector<uint8_t> currentFrame;
//         {
//             std::lock_guard<std::mutex> lock(bufferMutex);
//             currentFrame = sharedRGBBuffer;
//         }
        
//         SDL_UpdateTexture(texture, nullptr, currentFrame.data(), CAPTURE_WIDTH*3);

//         // Render
//         SDL_RenderClear(renderer);
//         SDL_Rect destRect = {0, 0, CAPTURE_WIDTH, CAPTURE_HEIGHT};
//         SDL_RenderCopy(renderer, texture, nullptr, &destRect);
//         SDL_RenderPresent(renderer);

//         // FPS counter
//         if(SDL_GetTicks() - lastFpsUpdate >= 1000) {
//             std::cout << "FPS: " << frameCount << std::endl;
//             frameCount = 0;
//             lastFpsUpdate = SDL_GetTicks();
//         }
//         frameCount++;
//     }

//     // Cleanup
//     running = false;
//     threads.joinAll();
//     camera.stopStreaming();
//     camera.closeDevice();
    
//     SDL_DestroyTexture(texture);
//     SDL_DestroyRenderer(renderer);
//     SDL_DestroyWindow(window);
//     TTF_Quit();
//     SDL_Quit();
    
//     return 0;
// }