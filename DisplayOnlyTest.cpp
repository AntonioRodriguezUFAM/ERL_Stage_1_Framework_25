// DisplayOnlyTest.cpp

// DisplayOnlyTest.cpp
#include "SdlDisplayConcrete_new.h"
#include "SharedQueue.h"
#include "FrameData.h"
#include <iostream>
#include <thread>

// Generate a color test pattern (RGB)
void generateColorBars(std::vector<uint8_t>& buffer, int width, int height) {
    buffer.resize(width * height * 3);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int idx = (y * width + x) * 3;
            // Example: horizontal color gradients
            buffer[idx + 0] = static_cast<uint8_t>((x * 255) / width);
            buffer[idx + 1] = static_cast<uint8_t>((y * 255) / height);
            buffer[idx + 2] = 128;
        }
    }
}

int main() {
    // 1. No real camera queue. We'll push synthetic frames onto the queue
    auto displayQueue = std::make_shared<SharedQueue<FrameData>>(10);

    // 2. Instantiate SdlDisplayConcrete
    SdlDisplayConcrete display(displayQueue, nullptr /*no processed queue*/);

    // 3. Configure display
    DisplayConfig dispCfg;
    dispCfg.width = 640;
    dispCfg.height = 480;
    dispCfg.fullScreen = false;
    dispCfg.windowTitle = "Display-Only Test";

    if (!display.configure(dispCfg)) {
        std::cerr << "Failed to configure display.\n";
        return 1;
    }
    if (!display.initializeDisplay(dispCfg.width, dispCfg.height)) {
        std::cerr << "Failed to initialize display.\n";
        return 1;
    }

    // 4. Generate color bars
    std::vector<uint8_t> colorFrame;
    generateColorBars(colorFrame, dispCfg.width, dispCfg.height);

    // Push a synthetic frame
    FrameData frame;
    frame.size = colorFrame.size();
    frame.width = dispCfg.width;
    frame.height = dispCfg.height;
    frame.dataVec = colorFrame;

    displayQueue->push(frame);

    // 5. Display loop
    while (display.is_Running()) {
        display.renderAndPollEvents();
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
    }

    std::cout << "Display test complete.\n";
    return 0;
}
