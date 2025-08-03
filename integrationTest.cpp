// integrationTest.cpp

#include "Stage_01/Concretes/DataConcrete_new.h"
#include "Stage_01/Concretes/SoCConcrete_new.h"
#include "Stage_01/Concretes/SdlDisplayConcrete_new.h"
#include "Stage_01/Concretes/AlgorithmConcrete_new.h"
#include "Stage_01/SharedStructures/CameraConfig.h"
#include "Stage_01/SharedStructures/DisplayConfig.h"
#include "Stage_01/SharedStructures/AlgorithmConfig.h"
#include "Stage_01/SharedStructures/ThreadManager.h"
#include "Stage_01/SharedStructures/SharedQueue.h"
#include "Stage_01/SharedStructures/AlgorithmConfig.h"

#include <thread>
#include <spdlog/spdlog.h>

void testCamera() {
    spdlog::set_level(spdlog::level::debug); // Enable debug logging
    auto algoQueue = std::make_shared<SharedQueue<std::shared_ptr<ZeroCopyFrameData>>>();
    auto displayQueue = std::make_shared<SharedQueue<std::shared_ptr<ZeroCopyFrameData>>>();

    DataConcrete camera(algoQueue, displayQueue);
    
    // Open camera device (replace "/dev/video0" with your camera path)
    if (!camera.openDevice("/dev/video0")) {
        spdlog::error("Failed to open camera");
        return;
    }

    // Configure (adjust width/height as needed)
    CameraConfig config{640, 480, PixelFormat::YUYV};
    if (!camera.configure(config)) {
        spdlog::error("Failed to configure camera");
        return;
    }

    if (!camera.startStreaming()) {
        spdlog::error("Failed to start streaming");
        return;
    }

    // Monitor queues for 5 seconds
    auto start = std::chrono::steady_clock::now();
    while (std::chrono::steady_clock::now() - start < std::chrono::seconds(5)) {
        spdlog::info("Algo queue size: {}", algoQueue->size());
        spdlog::info("Display queue size: {}", displayQueue->size());
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    camera.stopStreaming();
}



void testDisplay() {
    auto origQueue = std::make_shared<SharedQueue<std::shared_ptr<ZeroCopyFrameData>>>();
    auto procQueue = std::make_shared<SharedQueue<std::shared_ptr<ZeroCopyFrameData>>>();

    // Create test frame (checkerboard pattern)
    auto testFrame = std::make_shared<ZeroCopyFrameData>();
    testFrame->width = 640;
    testFrame->height = 480;
    testFrame->size = 640 * 480 * 2;
    testFrame->dataPtr = malloc(testFrame->size); // Simulate YUYV buffer
    uint8_t* data = static_cast<uint8_t*>(testFrame->dataPtr);
    for (int i = 0; i < testFrame->size; i += 2) {
        data[i] = (i / 100) % 2 == 0 ? 0xFF : 0x00; // Y checkerboard
        data[i+1] = 0x80; // Fixed U/V
    }

    // Push test frames to both queues
    origQueue->push(testFrame);
    procQueue->push(testFrame);

    // Initialize display
    SdlDisplayConcrete display(origQueue, procQueue);
    DisplayConfig cfg{640, 480, "Test Window", false};
    display.configure(cfg);
    display.initializeDisplay(640, 480);

    // Render for 5 seconds
    auto start = std::chrono::steady_clock::now();
    while (std::chrono::steady_clock::now() - start < std::chrono::seconds(5)) {
        display.renderAndPollEvents();
    }

    display.closeDisplay();
    free(testFrame->dataPtr);
}


void testAlgorithm() {
    ThreadManager tm;
    auto inputQueue = std::make_shared<SharedQueue<FrameData>>();
    auto outputQueue = std::make_shared<SharedQueue<FrameData>>();

    // Create test frame (YUYV pattern)
    FrameData testFrame;
    testFrame.width = 640;
    testFrame.height = 480;
    testFrame.size = 640 * 480 * 2; // YUYV size
    testFrame.dataVec.resize(testFrame.size, 0x80); // Gray pattern

    // Push test frame to input queue
    inputQueue->push(testFrame);

    // Configure algorithm
    AlgorithmConfig cfg{AlgorithmType::Invert, 4 /* threads */};
    auto algo = AlgorithmConcrete::createAlgorithm(
        AlgorithmType::Invert, inputQueue, outputQueue, tm
    );
    algo->configure(cfg);
    algo->startAlgorithm();

    // Check processed output
    FrameData processedFrame;
    if (outputQueue->try_pop(processedFrame)) {
        spdlog::info("Processing successful! Output size: {}", processedFrame.size);
        // Verify inversion: 0x80 becomes 0x7F in Y channel
    } else {
        spdlog::error("No processed frame found");
    }

    algo->stopAlgorithm();
}

void integrationTest() {
    ThreadManager tm;

    // Camera -> Algorithm -> Display
    auto algoInput = std::make_shared<SharedQueue<std::shared_ptr<ZeroCopyFrameData>>>();
    auto displayInput = std::make_shared<SharedQueue<std::shared_ptr<ZeroCopyFrameData>>>();
    auto algoOutput = std::make_shared<SharedQueue<FrameData>>();

    DataConcrete camera(algoInput, displayInput);
    AlgorithmConcrete algo(algoInput, algoOutput, tm);
    SdlDisplayConcrete display(displayInput, algoOutput);

    // Initialize
    camera.openDevice("/dev/video0");
    camera.configure({640, 480, PixelFormat::YUYV});
    camera.startStreaming();

    algo.configure({AlgorithmType::Invert, 4});
    algo.startAlgorithm();

    DisplayConfig dispCfg{1280, 480, "Integration Test", false};
    display.configure(dispCfg);
    display.initializeDisplay(1280, 480);

    // Run for 10 seconds
    auto start = std::chrono::steady_clock::now();
    while (std::chrono::steady_clock::now() - start < std::chrono::seconds(10)) {
        display.renderAndPollEvents();
    }

    // Cleanup
    camera.stopStreaming();
    algo.stopAlgorithm();
    display.closeDisplay();
}