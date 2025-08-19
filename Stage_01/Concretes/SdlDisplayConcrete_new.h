// SdlDisplayConcrete_new.h
// (Stage 2: Display Concrete Class)

// //=======================================================================
// SdlDisplayConcrete_new.h 

//=========================================================================

///=====================TESTING  code Final Version ==============================


// SdlDisplayConcrete_new.h
#ifndef SDL_DISPLAY_CONCRETE_NEW_H
#define SDL_DISPLAY_CONCRETE_NEW_H
// Set the active level to debug before including spdlog
#define SPDLOG_ACTIVE_LEVEL SPDLOG_LEVEL_DEBUG

//#pragma once

#include "../Interfaces/IDisplay.h"
#include "../SharedStructures/DisplayConfig.h"
#include "../SharedStructures/ZeroCopyFrameData.h"
#include "../SharedStructures/SharedQueue.h"
#include "../SharedStructures/ThreadManager.h"


#include "../Interfaces/ISystemMetricsAggregator.h"
#include "../SharedStructures/allModulesStatcs.h"               // The structure shown above


#include <SDL2/SDL.h>
#include <atomic>
#include <mutex>
#include <memory>
#include <chrono>
#include <functional>
#include <vector>
#include <spdlog/spdlog.h>




/**
 * @class SdlDisplayConcrete
 * @brief Displays frames using SDL. Optionally shows two frames side by side: original and processed.
 *
 * Internally uses SDL_Window, SDL_Renderer, and SDL_Texture for each frame (original & processed).
 * The frames are read from two SharedQueues of std::shared_ptr<ZeroCopyFrameData>:
 *   - originalQueue_  (for the unprocessed camera frames)
 *   - processedQueue_ (for the processed / algorithm output frames)
 *
 * The user calls renderAndPollEvents() in a loop to:
 *   1. Poll SDL events (close window, etc.)
 *   2. Pop from each queue (if available), convert from YUYV->RGB
 *   3. Update the SDL textures and render
 *
 * The display remains active until is_Running() is false or closeDisplay() is called.
 */
class SdlDisplayConcrete : public IDisplay {
public:
    /**
     * @brief Constructor taking queues for original and processed frames
     * @param origQueue SharedQueue of ZeroCopyFrameData for original frames
     * @param procQueue SharedQueue of ZeroCopyFrameData for processed frames
     */
    // SdlDisplayConcrete(
    //     std::shared_ptr<SharedQueue<std::shared_ptr<ZeroCopyFrameData>>> origQueue,
    //     std::shared_ptr<SharedQueue<std::shared_ptr<ZeroCopyFrameData>>> procQueue,
    //     std::shared_ptr<ISystemMetricsAggregator> aggregator  // DataConcrete to support SystemMetricsAggregatorImpl injection and push camera metrics in real-time using the aggregator
    // );
    SdlDisplayConcrete(
    std::shared_ptr<SharedQueue<std::shared_ptr<ZeroCopyFrameData>>> origQueue,
    std::shared_ptr<SharedQueue<std::shared_ptr<ZeroCopyFrameData>>> procQueue,
    std::shared_ptr<ISystemMetricsAggregator> aggregator // DataConcrete to support SystemMetricsAggregatorImpl injection and push camera metrics in real-time using the aggregator
    ) ;
    /**
     * @brief Destructor (calls closeDisplay if still running)
     */
    ~SdlDisplayConcrete() ;

    // ---------------- IDisplay Interface ----------------

    /**
     * @brief Configure the display parameters (width, height, etc.)
     * @param config DisplayConfig structure
     * @return True on success, false otherwise
     */
    bool configure(const DisplayConfig& config) override;

    /**
     * @brief Initialize SDL and create a window/renderer
     * @param width  Desired window width
     * @param height Desired window height
     * @return True on success, false otherwise
     */
    bool initializeDisplay(int width, int height) override;

    /**
     * @brief Update the original-frame texture with raw RGB data
     * @param rgbData Pointer to RGB24 data
     * @param width   Frame width
     * @param height  Frame height
     */
    void updateOriginalFrame(const uint8_t* rgbData, int width, [[maybe_unused]]int height) override;

    /**
     * @brief Update the processed-frame texture with raw RGB data
     * @param rgbData Pointer to RGB24 data
     * @param width   Frame width
     * @param height  Frame height
     */
    void updateProcessedFrame(const uint8_t* rgbData, int width, [[maybe_unused]]int height) override;

    /**
     * @brief Render the current textures to the window and process SDL events
     */
    void renderAndPollEvents() override;

    /**
     * @brief Set an optional error callback
     * @param callback A function taking a const std::string&
     */
    void setErrorCallback(std::function<void(const std::string&)>) override;

    /**
     * @brief Closes the SDL display (destroys window, textures, etc.)
     */
    void closeDisplay() override;

    /**
     * @brief Returns whether the SDL display is still running
     */
    bool is_Running() override;


 // Modification (2025-06-01 07:48 PM -04): Added renderFrame method to update processed frame texture
    /**
     * @brief Updates the processed frame texture with YUYV data
     * @param dataPtr Pointer to YUYV data (from ZeroCopyFrameData::dataPtr)
     * @param width Frame width
     * @param height Frame height
     */
    void renderFrame_1(void* dataPtr, int width, int height);

    // ---------------- Additional Public Methods ----------------

    /**
     * @brief A static helper to convert YUYV to RGB
     * @param yuyv   Pointer to YUYV data
     * @param rgb    Output buffer for RGB24 data
     * @param width  Frame width
     * @param height Frame height
     */
    static void yuyvToRGB(const uint8_t* yuyv, uint8_t* rgb, int width, int height);

private:
    // ---------------- SDL Resource Cleanup ----------------
    struct SDL_Deleter {
        void operator()(SDL_Window* w)   const { if (w) SDL_DestroyWindow(w); }
        void operator()(SDL_Renderer* r) const { if (r) SDL_DestroyRenderer(r); }
        void operator()(SDL_Texture* t)  const { if (t) SDL_DestroyTexture(t); }
    };

    /**
     * @brief Logs or reports an error
     * @param msg The error message
     */
    void reportError(const std::string& msg);

    /**
     * @brief Creates the two SDL_Texture objects (for orig & proc) after renderer_ is created
     * @param width  Texture width
     * @param height Texture height
     */
    void initializeTextures(int width, int height);

    /**
     * @brief Internal event handler for SDL, sets running_=false on quit
     */
    void processEvents();

    /**
     * @brief Actually draws the frames on the renderer and calls SDL_RenderPresent
     */
    void renderFrame();


    /**
     * @brief Destroys all SDL resources (window, renderer, textures) 
     * 
     */

    void destroySDLResources();

    // -------------- Internal State --------------

    // SDL resources, managed by unique_ptr with custom deleters
    std::unique_ptr<SDL_Window, SDL_Deleter>   window_;
    std::unique_ptr<SDL_Renderer, SDL_Deleter> renderer_;
    std::unique_ptr<SDL_Texture, SDL_Deleter>  texOrig_;
    std::unique_ptr<SDL_Texture, SDL_Deleter>  texProc_;

    std::atomic<bool> running_{false};
    std::atomic<bool> initialized_{false};
    mutable std::mutex stateMutex_;

    DisplayConfig config_;                ///< Display configuration
    int displayWidth_{0};
    int displayHeight_{0};

    // Queues for original and processed frames
    std::shared_ptr<SharedQueue<std::shared_ptr<ZeroCopyFrameData>>> originalQueue_;
    std::shared_ptr<SharedQueue<std::shared_ptr<ZeroCopyFrameData>>> processedQueue_;
    // DataConcrete to support SystemMetricsAggregatorImpl injection and push camera metrics in real-time using the aggregator
    std::shared_ptr<ISystemMetricsAggregator> metricAggregator_;


    // Buffers for last frames (used if new frames not available)
    std::shared_ptr<ZeroCopyFrameData> lastOriginal_;
    std::shared_ptr<ZeroCopyFrameData> lastProcessed_;

    // Temporary buffers for YUYV->RGB conversion
    std::vector<uint8_t> origRgbBuffer_;
    std::vector<uint8_t> procRgbBuffer_;

    // Performance metrics
    std::chrono::steady_clock::time_point lastFrameTime_;
    double averageFrameTime_{0.0};
    int frameCounter_{0};
    std::chrono::steady_clock::time_point performanceCheckTime_;

    // Optional error callback
    std::function<void(const std::string&)> errorCallback_;


 
};

// ====================== Implementation ======================

// inline SdlDisplayConcrete::SdlDisplayConcrete(
//     // MODIFICATION: Added explicit deleter for dummy buffer
//     std::shared_ptr<SharedQueue<std::shared_ptr<ZeroCopyFrameData>>> origQueue,
//     std::shared_ptr<SharedQueue<std::shared_ptr<ZeroCopyFrameData>>> procQueue,
//     std::shared_ptr<ISystemMetricsAggregator> aggregator
//     // DataConcrete to support SystemMetricsAggregatorImpl injection and push camera metrics in real-time using the aggregator
// )
//   : originalQueue_(std::move(origQueue))
//   , processedQueue_(std::move(procQueue))
//   , metricAggregator_(std::move(aggregator))
//   , lastFrameTime_(std::chrono::steady_clock::now())
//   , performanceCheckTime_(std::chrono::steady_clock::now())
// {
//     // Initialize with valid dummy data (gray YUYV)
//     // MODIFICATION: Corrected dummy buffer initialization to use shared_ptr<void>
//     int dummyWidth = 640;
//     int dummyHeight = 480;
//     size_t dummySize = dummyWidth * dummyHeight * 2; // YUYV: 2 bytes per pixel
    
//     auto dummyData = std::make_shared<std::vector<uint8_t>>(dummySize, 128); // Y=128, U=128, V=128 (gray)

//     lastOriginal_ = std::make_shared<ZeroCopyFrameData>(
//         dummyData,
//         dummySize,
//         dummyWidth,
//         dummyHeight,
//         0, // bufferIndex
//         0  // frameNumber
//     );
//     lastProcessed_ = lastOriginal_;

//     spdlog::debug("[SdlDisplayConcrete] Constructor complete.");
// }



//==============================================================================================================
// In SdlDisplayConcrete constructor, make sure to initialize all members properly:
inline SdlDisplayConcrete::SdlDisplayConcrete(
    std::shared_ptr<SharedQueue<std::shared_ptr<ZeroCopyFrameData>>> origQueue,
    std::shared_ptr<SharedQueue<std::shared_ptr<ZeroCopyFrameData>>> procQueue,
    std::shared_ptr<ISystemMetricsAggregator> aggregator
)
  : originalQueue_(std::move(origQueue))
  , processedQueue_(std::move(procQueue))
  , metricAggregator_(std::move(aggregator))
  , running_(false)
  , initialized_(false)
  , displayWidth_(0)
  , displayHeight_(0)
  , lastFrameTime_(std::chrono::steady_clock::now())
  , performanceCheckTime_(std::chrono::steady_clock::now())
  , frameCounter_(0)
{
    // Initialize with valid dummy data (gray YUYV)
    int dummyWidth = 640;
    int dummyHeight = 480;
    size_t dummySize = dummyWidth * dummyHeight * 2; // YUYV: 2 bytes per pixel
    
    auto dummyData = std::make_shared<std::vector<uint8_t>>(dummySize, 128); // Y=128, U=128, V=128 (gray)

    lastOriginal_ = std::make_shared<ZeroCopyFrameData>(
        dummyData,
        dummySize,
        dummyWidth,
        dummyHeight,
        0, // bufferIndex
        0  // frameNumber
    );
    lastProcessed_ = lastOriginal_;

    spdlog::debug("[SdlDisplayConcrete] Constructor complete.");
}
//==============================================================================================================


// inline SdlDisplayConcrete::~SdlDisplayConcrete() {
//     closeDisplay();
//     spdlog::debug("[SdlDisplayConcrete] Destructor complete.");
// }

//==============================================================================================================
// Close the display and destroy all SDL resources
inline SdlDisplayConcrete::~SdlDisplayConcrete() {
    try {
        closeDisplay();
    } catch (...) {
        // Ignore exceptions in destructor
    }
    spdlog::debug("[SdlDisplayConcrete] Destructor complete.");
}
//===============================================================================================================


// 1) In the private section add a helper:
inline void SdlDisplayConcrete::destroySDLResources()
{
    if(texOrig_)   { SDL_DestroyTexture(texOrig_.release());   }
    if(texProc_)   { SDL_DestroyTexture(texProc_.release());   }
    if(renderer_)  { SDL_DestroyRenderer(renderer_.release()); }
    if(window_)    { SDL_DestroyWindow(window_.release());     }
    SDL_Quit();                 // <- KEY: guarantees window disappears
}

inline void SdlDisplayConcrete::reportError(const std::string& msg) {
    if (errorCallback_) {
        errorCallback_(msg);
    } else {
        spdlog::error("[SdlDisplayConcrete] {}", msg);
    }
}

inline bool SdlDisplayConcrete::configure(const DisplayConfig& config) {
    std::lock_guard<std::mutex> lock(stateMutex_);

    if (config.width <= 0 || config.height <= 0) {
        reportError("Invalid display configuration (width/height <= 0).");
        return false;
    }
    config_ = config;
    spdlog::info("[SdlDisplayConcrete] Display configured: {}x{}, fullScreen={}",
                 config.width, config.height, config.fullScreen);
    return true;
}

// inline bool SdlDisplayConcrete::initializeDisplay(int width, int height) {
//     spdlog::debug("[SdlDisplayConcrete] Initializing SDL display with size {}x{}", width, height);
//     if (initialized_) {
//         spdlog::warn("[SdlDisplayConcrete] Display is already initialized.");
//         return true;
//     }

//     if (SDL_Init(SDL_INIT_VIDEO) < 0) {
//         reportError(std::string("SDL_Init failed: ") + SDL_GetError());
//         return false;
//     }

//     Uint32 windowFlags = SDL_WINDOW_SHOWN;
//     if (config_.fullScreen) {
//         windowFlags |= SDL_WINDOW_FULLSCREEN;
//     }

//     window_.reset(SDL_CreateWindow(
//         config_.windowTitle.empty() ? "ERL Display" : config_.windowTitle.c_str(),
//         SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
//         width, height, windowFlags
//     ));
//     if (!window_) {
//         reportError(std::string("SDL_CreateWindow failed: ") + SDL_GetError());
//         SDL_Quit();
//         return false;
//     }

//     renderer_.reset(SDL_CreateRenderer(window_.get(), -1,
//         SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC));
//     if (!renderer_) {
//         reportError(std::string("SDL_CreateRenderer failed: ") + SDL_GetError());
//         window_.reset();
//         SDL_Quit();
//         return false;
//     }

//     // Create textures for original & processed frames
//     try {
//         initializeTextures(width, height);
//     } catch (const std::exception& e) {
//         reportError(std::string("Failed to initialize textures: ") + e.what());
//         window_.reset();
//         renderer_.reset();
//         SDL_Quit();
//         return false;
//     }

//     // Mark as initialized
//     initialized_   = true;
//     running_       = true;
//     displayWidth_  = width;
//     displayHeight_ = height;

//     spdlog::info("[SdlDisplayConcrete] SDL display initialized: {}x{}", width, height);
//     return true;
// }

//==============================================================================================================
inline bool SdlDisplayConcrete::initializeDisplay(int width, int height) {
    spdlog::debug("[SdlDisplayConcrete::initializeDisplay] Entering function. Target size = {}x{}", width, height);

    if (initialized_) {
        spdlog::warn("[SdlDisplayConcrete] Display is already initialized.");
        return true;
    }

    spdlog::debug("[SdlDisplayConcrete] Calling SDL_Init...");
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        const char* sdlError = SDL_GetError();
        reportError(std::string("SDL_Init failed: ") + (sdlError ? sdlError : "unknown"));
        return false;
    }

    Uint32 windowFlags = SDL_WINDOW_SHOWN;
    if (config_.fullScreen) {
        windowFlags |= SDL_WINDOW_FULLSCREEN;
        spdlog::debug("[SdlDisplayConcrete] Fullscreen mode enabled.");
    }

    const char* title = config_.windowTitle.empty() ? "ERL Display" : config_.windowTitle.c_str();
    spdlog::debug("[SdlDisplayConcrete] Creating window: '{}'", title);

    window_.reset(SDL_CreateWindow(
        title,
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        width, height, windowFlags
    ));

    if (!window_) {
        const char* sdlError = SDL_GetError();
        reportError(std::string("SDL_CreateWindow failed: ") + (sdlError ? sdlError : "unknown"));
        SDL_Quit();
        return false;
    }

    spdlog::debug("[SdlDisplayConcrete] Window created at: {}", static_cast<const void*>(window_.get()));

    spdlog::debug("[SdlDisplayConcrete] Creating SDL Renderer...");
    renderer_.reset(SDL_CreateRenderer(window_.get(), -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC));

    if (!renderer_) {
        const char* sdlError = SDL_GetError();
        reportError(std::string("SDL_CreateRenderer failed: ") + (sdlError ? sdlError : "unknown"));
        window_.reset();
        SDL_Quit();
        return false;
    }

    spdlog::debug("[SdlDisplayConcrete] Renderer created at: {}", static_cast<const void*>(renderer_.get()));

    // Create textures for original & processed frames
    try {
        spdlog::debug("[SdlDisplayConcrete] Initializing textures...");
        initializeTextures(width, height);
    } catch (const std::exception& e) {
        reportError(std::string("Failed to initialize textures: ") + e.what());
        window_.reset();
        renderer_.reset();
        SDL_Quit();
        return false;
    }

    initialized_   = true;
    running_       = true;
    displayWidth_  = width;
    displayHeight_ = height;

    spdlog::info("[SdlDisplayConcrete] SDL display initialized successfully: {}x{}", width, height);
    spdlog::debug("[SdlDisplayConcrete::initializeDisplay] Exiting function.");

    return true;
}

//==============================================================================================================



inline void SdlDisplayConcrete::initializeTextures(int width, int height) {
    texOrig_.reset(SDL_CreateTexture(renderer_.get(),
        SDL_PIXELFORMAT_RGB24,
        SDL_TEXTUREACCESS_STREAMING,
        width, height
    ));
    texProc_.reset(SDL_CreateTexture(renderer_.get(),
        SDL_PIXELFORMAT_RGB24,
        SDL_TEXTUREACCESS_STREAMING,
        width, height
    ));

    if (!texOrig_ || !texProc_) {
        throw std::runtime_error("Failed to create SDL textures.");
    }
    spdlog::debug("[SdlDisplayConcrete] Textures created for {}x{} frames.", width, height);
}

inline void SdlDisplayConcrete::updateOriginalFrame(const uint8_t* rgbData, int width, [[maybe_unused]]int height) {
    std::lock_guard<std::mutex> lock(stateMutex_);

    if (!texOrig_ || !rgbData) return;

    // SDL_UpdateTexture expects pitch in bytes
    if (SDL_UpdateTexture(texOrig_.get(), nullptr, rgbData, width * 3) != 0) {
        reportError(std::string("Failed to update original texture: ") + SDL_GetError());
    }
}

inline void SdlDisplayConcrete::updateProcessedFrame(const uint8_t* rgbData, int width, [[maybe_unused]]int height) {
    std::lock_guard<std::mutex> lock(stateMutex_);

    if (!texProc_ || !rgbData) return;

    if (SDL_UpdateTexture(texProc_.get(), nullptr, rgbData, width * 3) != 0) {
        reportError(std::string("Failed to update processed texture: ") + SDL_GetError());
    }
}

inline bool SdlDisplayConcrete::is_Running() {
    return running_;
}

// //====================================================================
// void SdlDisplayConcrete::renderAndPollEvents() {

//     spdlog::debug("[SdlDisplayConcrete] Entering renderAndPollEvents"); 

//     // At the start of renderAndPollEvents
//     spdlog::debug("[SdlDisplayConcrete] Queue sizes: originalQueue_={}, processedQueue_={}",
//               originalQueue_ ? originalQueue_->size() : 0,
//               processedQueue_ ? processedQueue_->size() : 0);

//     // 1. Check if display is still running
//     if (!running_) {
//         spdlog::debug("[SdlDisplayConcrete] renderAndPollEvents called but display is not running.");
//         return;
//     }
    
//     // 2. Handle SDL events
//     SDL_Event e;
//     while (SDL_PollEvent(&e)) {
//         if (e.type == SDL_QUIT || 
//             (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE)) {
//             spdlog::info("[SdlDisplayConcrete] Quit event received; stopping display.");
//             running_ = false;
//             return;
//         }
//     }
//     if (!running_) {
//         spdlog::debug("[SdlDisplayConcrete] renderAndPollEvents called but display is not running.");
//         return;
//     }

//     auto frameStartTime = std::chrono::steady_clock::now();

//     // 3. Attempt to pop new frames from each queue
//     // Pop new frames
//     std::shared_ptr<ZeroCopyFrameData> newOriginal, newProcessed;
//     bool hasNewOriginal = originalQueue_ ? originalQueue_->try_pop(newOriginal) : false;
//     bool hasNewProcessed = processedQueue_ ? processedQueue_->try_pop(newProcessed) : false;

    

//     // Enhance Queue Diagnostics to Add logging to detect queue emptiness:
//     if (!hasNewOriginal && !hasNewProcessed) {
//         //spdlog::warn("[SdlDisplayConcrete] No new frames from originalQueue_ or processedQueue_");
//         spdlog::warn("[SdlDisplayConcrete] No new frames: originalQueue_={}, processedQueue_={}",
//                  originalQueue_ ? originalQueue_->size() : 0,
//                  processedQueue_ ? processedQueue_->size() : 0);
//     } else {
//         //spdlog::debug("[SdlDisplayConcrete] New frames: original={}, processed={}", hasNewOriginal, hasNewProcessed);
//         spdlog::debug("[SdlDisplayConcrete] New frames: original={}, processed={}, frameNumbers={}/{}",
//                   hasNewOriginal, hasNewProcessed,
//                   hasNewOriginal ? newOriginal->frameNumber : -1,
//                   hasNewProcessed ? newProcessed->frameNumber : -1);
//     }

//     // 4. Determine current frames with validity checks
//     // Pop new frames
//     std::shared_ptr<ZeroCopyFrameData> currentOriginal = hasNewOriginal && newOriginal ? 
//         newOriginal : lastOriginal_;
    
//     std::shared_ptr<ZeroCopyFrameData> currentProcessed = hasNewProcessed && newProcessed ? 
//         newProcessed : lastProcessed_;

//     // 5. Validate frames before processing - Enhance Frame Validation
//     // bool validOriginal = currentOriginal && currentOriginal->dataPtr;
//     // bool validProcessed = currentProcessed && currentProcessed->dataPtr;
//     // Add checks for width, height, and size to ensure valid frames before processing
//     bool validOriginal = currentOriginal && currentOriginal->dataPtr &&
//                      currentOriginal->width > 0 && currentOriginal->height > 0 &&
//                      currentOriginal->size == currentOriginal->width * currentOriginal->height * 2;
//     bool validProcessed = currentProcessed && currentProcessed->dataPtr &&
//                       currentProcessed->width > 0 && currentProcessed->height > 0 &&
//                       currentProcessed->size == currentProcessed->width * currentProcessed->height * 2;

//     // 6. Update last frames only if valid
//     if (validOriginal) {
//         lastOriginal_ = currentOriginal;
//     }
//     if (validProcessed) {
//         lastProcessed_ = currentProcessed;
//     }

//     // 7. Convert & update textures if frames are valid
//     // bool originalUpdated = false;
//    // bool processedUpdated = false;
//     bool originalUpdated = validOriginal;
//     bool processedUpdated = validProcessed;

//     // 7a. Original frame processing
//     if (validOriginal) {
//         std::lock_guard<std::mutex> lock(stateMutex_);
//         try {
//             // Convert YUYV to RGB
//             origRgbBuffer_.resize(currentOriginal->width * currentOriginal->height * 3);
//             yuyvToRGB(static_cast<const uint8_t*>(currentOriginal->dataPtr),
//                       origRgbBuffer_.data(),
//                       currentOriginal->width,
//                       currentOriginal->height);

//             // Update texture
//             if (texOrig_ && SDL_UpdateTexture(texOrig_.get(), nullptr, origRgbBuffer_.data(),
//                                      currentOriginal->width * 3) == 0) {
//                 //originalUpdated = false;
//                 originalUpdated = true; // Set to true if texture update was successful
//             } else {
//                 reportError("Failed to update original texture: " + std::string(SDL_GetError()));
//                 originalUpdated = false;
//             }
//         } catch (const std::exception& e) {
//             reportError("Original frame processing error: " + std::string(e.what()));
//             originalUpdated = false;
//         }
//     }

//     // 7b. Processed frame processing
//     if (validProcessed) {
//         std::lock_guard<std::mutex> lock(stateMutex_);
//         try {
//             // Convert YUYV to RGB
//             procRgbBuffer_.resize(currentProcessed->width * currentProcessed->height * 3);
//             yuyvToRGB(static_cast<const uint8_t*>(currentProcessed->dataPtr),
//                       procRgbBuffer_.data(),
//                       currentProcessed->width,
//                       currentProcessed->height);

//             // Update texture
//             if (texProc_ && SDL_UpdateTexture(texProc_.get(), nullptr, procRgbBuffer_.data(),
//                                      currentProcessed->width * 3) == 0) {
//                 processedUpdated = true; // Set to true if texture update was successful
//             } else {
//                 reportError("Failed to update processed texture: " + std::string(SDL_GetError()));
//                 originalUpdated = false;
//             }
//         } catch (const std::exception& e) {
//             reportError("Processed frame processing error: " + std::string(e.what()));
//             processedUpdated = false;
//         }
//     }

//     // 8. Render
//     if (!renderer_) {
//         spdlog::error("[SdlDisplayConcrete] Renderer is null, cannot render.");
//         return;
//     }
//     SDL_SetRenderDrawColor(renderer_.get(), 128, 128, 128, 255); // Gray background

//     SDL_RenderClear(renderer_.get());

//     // Note: Ensures the display shows the last valid frames even if no new frames are available,
//     // preventing a freeze on a single frame.
//     //if (originalUpdated) {
//     // if (texOrig_ && lastOriginal_ && lastOriginal_->dataPtr) {
//     //     SDL_Rect rectLeft = {0, 0, displayWidth_ / 2, displayHeight_};
//     //     SDL_RenderCopy(renderer_.get(), texOrig_.get(), nullptr, &rectLeft);
//     // }
//     if (texOrig_ && originalUpdated && lastOriginal_ && lastOriginal_->dataPtr) {
//     SDL_Rect rectLeft = {0, 0, displayWidth_ / 2, displayHeight_};
//     SDL_RenderCopy(renderer_.get(), texOrig_.get(), nullptr, &rectLeft);
// }

//     //if (processedUpdated) {
//     // if (texProc_ && lastProcessed_ && lastProcessed_->dataPtr) {
//     //     SDL_Rect rectRight = {displayWidth_ / 2, 0, displayWidth_ / 2, displayHeight_};
//     //     SDL_RenderCopy(renderer_.get(), texProc_.get(), nullptr, &rectRight);
//     // }
    
//     if (texProc_ && processedUpdated && lastProcessed_ && lastProcessed_->dataPtr) {
//     SDL_Rect rectRight = {displayWidth_ / 2, 0, displayWidth_ / 2, displayHeight_};
//     SDL_RenderCopy(renderer_.get(), texProc_.get(), nullptr, &rectRight);
//     }
//     // Render the textures
//     SDL_RenderPresent(renderer_.get());

//     // 9. Performance metrics (only if we have valid processed frame)
//     // if (validProcessed && metricAggregator_) {
//     //     auto frameEndTime = std::chrono::steady_clock::now();
//     //     auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
//     //         frameEndTime - frameStartTime).count();

//     // In step 9
//     if ((validOriginal || validProcessed) && metricAggregator_) {
//         auto frameEndTime = std::chrono::steady_clock::now();
//         auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
//             frameEndTime - frameStartTime).count();

//         static uint64_t totalFramesExpected = 0;
//         totalFramesExpected++;

//         if (validOriginal || validProcessed) frameCounter_++;
//         // Increment frame counter only if we have a valid processed frame
//         // if (validProcessed) {
//         //     frameCounter_++;
//         // }

//         // DisplayStats stats;
//         // stats.timestamp = std::chrono::system_clock::now();
//         // stats.renderTimeMs = static_cast<double>(elapsed);
//         // stats.latencyMs = validOriginal ? 
//         // std::chrono::duration_cast<std::chrono::milliseconds>(frameEndTime - currentOriginal->timestamp).count() : 0.0;
//         // stats.droppedFrames = totalFramesExpected - frameCounter_;
        
//         // spdlog::debug("[SdlDisplayConcrete] Pushing DisplayStats: frame={}, renderTimeMs={:.2f}, latencyMs={:.2f}, droppedFrames={}",
//         //             currentProcessed->frameNumber, stats.renderTimeMs, stats.latencyMs, stats.droppedFrames);
//         // metricAggregator_->mergeDisplay(currentProcessed->frameNumber, stats);
        
//     //}

//         DisplayStats stats;
//         stats.timestamp = std::chrono::system_clock::now();
//         stats.renderTimeMs = static_cast<double>(elapsed);
//         //stats.latencyMs = validOriginal ? 
//            // std::chrono::duration_cast<std::chrono::milliseconds>(frameEndTime - currentOriginal->timestamp).count() : 0.0;
//         stats.latencyMs = 0.0; // Assuming no latency calculation for now
//         stats.droppedFrames = totalFramesExpected - frameCounter_;
    

//         spdlog::debug("[SdlDisplayConcrete] Pushing DisplayStats: frame={}, renderTimeMs={:.2f}, latencyMs={:.2f}, droppedFrames={}",
//                     currentProcessed->frameNumber, stats.renderTimeMs, stats.latencyMs, stats.droppedFrames);
//         metricAggregator_->mergeDisplay(currentProcessed->frameNumber, stats);
//     }
//     // 10. Throttle to ~60 FPS
//     // In step 10
//     if (originalQueue_->size() > 10 || processedQueue_->size() > 10) {
//         std::this_thread::sleep_for(std::chrono::milliseconds(16)); // Throttle only if queues are filling
//     } else {
//         spdlog::debug("[SdlDisplayConcrete] Skipping throttle due to low queue sizes");
//     }
//===========================================================================================================
//                                   WORKING - TESTING
//========================================================================================================================
// Replace the renderAndPollEvents method in SdlDisplayConcrete with this corrected version:
// inline void SdlDisplayConcrete::renderAndPollEvents() {
//     spdlog::debug("[SdlDisplayConcrete] Entering renderAndPollEvents"); 

//     // 1. Check if display is still running
//     if (!running_) {
//         spdlog::debug("[SdlDisplayConcrete] renderAndPollEvents called but display is not running.");
//         return;
//     }
    
//     // 2. Handle SDL events
//     SDL_Event e;
//     while (SDL_PollEvent(&e)) {
//         if (e.type == SDL_QUIT || 
//             (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE)) {
//             spdlog::info("[SdlDisplayConcrete] Quit event received; stopping display.");
//             running_ = false;
//             return;
//         }
//     }

//     auto frameStartTime = std::chrono::steady_clock::now();

//     // 3. Attempt to pop new frames from each queue (do this without holding mutex)
//     std::shared_ptr<ZeroCopyFrameData> newOriginal, newProcessed;
//     bool hasNewOriginal = false;
//     bool hasNewProcessed = false;
    
//     if (originalQueue_) {
//         hasNewOriginal = originalQueue_->try_pop(newOriginal);
//     }
//     if (processedQueue_) {
//         hasNewProcessed = processedQueue_->try_pop(newProcessed);
//     }

//     // 4. Determine current frames with validity checks
//     std::shared_ptr<ZeroCopyFrameData> currentOriginal = hasNewOriginal && newOriginal ? 
//         newOriginal : lastOriginal_;
    
//     std::shared_ptr<ZeroCopyFrameData> currentProcessed = hasNewProcessed && newProcessed ? 
//         newProcessed : lastProcessed_;

//     // 5. Validate frames before processing
//     bool validOriginal = currentOriginal && currentOriginal->dataPtr &&
//                      currentOriginal->width > 0 && currentOriginal->height > 0 &&
//                      currentOriginal->size == static_cast<size_t>(currentOriginal->width * currentOriginal->height * 2);
                     
//     bool validProcessed = currentProcessed && currentProcessed->dataPtr &&
//                       currentProcessed->width > 0 && currentProcessed->height > 0 &&
//                       currentProcessed->size == static_cast<size_t>(currentProcessed->width * currentProcessed->height * 2);

//     // 6. Update last frames only if valid
//     if (validOriginal) {
//         lastOriginal_ = currentOriginal;
//     }
//     if (validProcessed) {
//         lastProcessed_ = currentProcessed;
//     }

//     // 7. Process frames with proper mutex handling
//     bool originalUpdated = false;
//     bool processedUpdated = false;

//     // 7a. Original frame processing
//     if (validOriginal) {
//         try {
//             // Allocate RGB buffer outside of mutex lock
//             std::vector<uint8_t> tempRgbBuffer(currentOriginal->width * currentOriginal->height * 3);
            
//             yuyvToRGB(static_cast<const uint8_t*>(currentOriginal->dataPtr),
//                       tempRgbBuffer.data(),
//                       currentOriginal->width,
//                       currentOriginal->height);

//             // Update texture with mutex protection
//             {
//                 std::lock_guard<std::mutex> lock(stateMutex_);
//                 if (texOrig_ && SDL_UpdateTexture(texOrig_.get(), nullptr, tempRgbBuffer.data(),
//                                         currentOriginal->width * 3) == 0) {
//                     originalUpdated = true;
//                 } else if (texOrig_) {
//                     reportError("Failed to update original texture: " + std::string(SDL_GetError()));
//                 }
//             }
//         } catch (const std::exception& e) {
//             reportError("Original frame processing error: " + std::string(e.what()));
//         }
//     }

//     // 7b. Processed frame processing
//     if (validProcessed) {
//         try {
//             // Allocate RGB buffer outside of mutex lock
//             std::vector<uint8_t> tempRgbBuffer(currentProcessed->width * currentProcessed->height * 3);
            
//             yuyvToRGB(static_cast<const uint8_t*>(currentProcessed->dataPtr),
//                       tempRgbBuffer.data(),
//                       currentProcessed->width,
//                       currentProcessed->height);

//             // Update texture with mutex protection
//             {
//                 std::lock_guard<std::mutex> lock(stateMutex_);
//                 if (texProc_ && SDL_UpdateTexture(texProc_.get(), nullptr, tempRgbBuffer.data(),
//                                         currentProcessed->width * 3) == 0) {
//                     processedUpdated = true;
//                 } else if (texProc_) {
//                     reportError("Failed to update processed texture: " + std::string(SDL_GetError()));
//                 }
//             }
//         } catch (const std::exception& e) {
//             reportError("Processed frame processing error: " + std::string(e.what()));
//         }
//     }

//     // 8. Render with mutex protection
//     {
//         std::lock_guard<std::mutex> lock(stateMutex_);
//         if (!renderer_) {
//             spdlog::error("[SdlDisplayConcrete] Renderer is null, cannot render.");
//             return;
//         }
        
//         SDL_SetRenderDrawColor(renderer_.get(), 128, 128, 128, 255); // Gray background
//         SDL_RenderClear(renderer_.get());

//         if (texOrig_ && originalUpdated && lastOriginal_ && lastOriginal_->dataPtr) {
//             SDL_Rect rectLeft = {0, 0, displayWidth_ / 2, displayHeight_};
//             SDL_RenderCopy(renderer_.get(), texOrig_.get(), nullptr, &rectLeft);
//         }

//         if (texProc_ && processedUpdated && lastProcessed_ && lastProcessed_->dataPtr) {
//             SDL_Rect rectRight = {displayWidth_ / 2, 0, displayWidth_ / 2, displayHeight_};
//             SDL_RenderCopy(renderer_.get(), texProc_.get(), nullptr, &rectRight);
//         }
        
//         SDL_RenderPresent(renderer_.get());
//     }

//     // 9. Performance metrics
//     if ((validOriginal || validProcessed) && metricAggregator_ && currentProcessed) {
//         auto frameEndTime = std::chrono::steady_clock::now();
//         auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
//             frameEndTime - frameStartTime).count();

//         static uint64_t totalFramesExpected = 0;
//         totalFramesExpected++;

//         DisplayStats stats;
//         stats.timestamp = std::chrono::system_clock::now();
//         stats.renderTimeMs = static_cast<double>(elapsed);
//         stats.latencyMs = 0.0;
//         stats.droppedFrames = totalFramesExpected - frameCounter_;
    
//         if (validProcessed) frameCounter_++;

//         spdlog::debug("[SdlDisplayConcrete] Pushing DisplayStats: frame={}, renderTimeMs={:.2f}, latencyMs={:.2f}, droppedFrames={}",
//                     currentProcessed->frameNumber, stats.renderTimeMs, stats.latencyMs, stats.droppedFrames);
        
//         metricAggregator_->mergeDisplay(currentProcessed->frameNumber, stats);
//     }
    
//     // 10. Throttle if needed
//     if (originalQueue_ && processedQueue_ && 
//         (originalQueue_->size() > 10 || processedQueue_->size() > 10)) {
//         std::this_thread::sleep_for(std::chrono::milliseconds(16));
//     }
// }

//===========================================================================================================
//                                   WORKING - TESTING
//===========================================================================================================
//=================================================================================================
// Implementing Queue Draining
/**
 * @class SdlDisplayConcrete
 * @brief Displays frames using SDL. Optionally shows two frames side by side: original and processed.
 *
 * Internally uses SDL_Window, SDL_Renderer, and SDL_Texture for each frame (original & processed).
 * The frames are read from two SharedQueues of std::shared_ptr<ZeroCopyFrameData>:
 *   - originalQueue_  (for the unprocessed camera frames)
 *   - processedQueue_ (for the processed / algorithm output frames)
 *
 * The user calls renderAndPollEvents() in a loop to:
 *   1. Poll SDL events (close window, etc.)
 *   2. Pop from each queue (if available), convert from YUYV->RGB
 *   3. Update the SDL textures and render
 *
 * The display remains active until is_Running() is false or closeDisplay() is called.
 */
//=================================================================================================
inline void SdlDisplayConcrete::renderAndPollEvents() {
    spdlog::debug("[SdlDisplayConcrete] Entering renderAndPollEvents");

    if (!running_) {
        spdlog::debug("[SdlDisplayConcrete] renderAndPollEvents called but display is not running.");
        return;
    }

    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_QUIT || (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE)) {
            spdlog::info("[SdlDisplayConcrete] Quit event received; stopping display.");
            running_ = false;
            return;
        }
    }

    auto frameStartTime = std::chrono::steady_clock::now();

    // MODIFICATION: Added a lambda to drain the queue to the most recent frame.
    // This prevents latency from building up if the producer is faster than the consumer.
    auto drain_latest = [](auto& q, std::shared_ptr<ZeroCopyFrameData>& out) {
        std::shared_ptr<ZeroCopyFrameData> tmp;
        bool got = false;
        if (!q) return false;
        // OLD CODE: A single try_pop was used, which could lead to processing old frames.
        // NEW CODE: Loop with try_pop to get the very last item, discarding older ones.
        while (q->try_pop(tmp)) {
            out = std::move(tmp);
            got = true;
        }
        return got;
    };

    std::shared_ptr<ZeroCopyFrameData> newOriginal, newProcessed;
    // MODIFICATION: Use the drain_latest lambda to get the newest frames.
    bool hasNewOriginal  = drain_latest(originalQueue_, newOriginal);
    bool hasNewProcessed = drain_latest(processedQueue_, newProcessed);

    // The rest of the function remains the same, as the logic for handling
    // the frames (once popped) is still valid.
    std::shared_ptr<ZeroCopyFrameData> currentOriginal = hasNewOriginal && newOriginal ?
        newOriginal : lastOriginal_;
    std::shared_ptr<ZeroCopyFrameData> currentProcessed = hasNewProcessed && newProcessed ?
        newProcessed : lastProcessed_;

    bool validOriginal = currentOriginal && currentOriginal->dataPtr &&
        currentOriginal->width > 0 && currentOriginal->height > 0 &&
        currentOriginal->size == static_cast<size_t>(currentOriginal->width * currentOriginal->height * 2);
    bool validProcessed = currentProcessed && currentProcessed->dataPtr &&
        currentProcessed->width > 0 && currentProcessed->height > 0 &&
        currentProcessed->size == static_cast<size_t>(currentProcessed->width * currentProcessed->height * 2);

    if (validOriginal) {
        lastOriginal_ = currentOriginal;
    }
    if (validProcessed) {
        lastProcessed_ = currentProcessed;
    }

    bool originalUpdated = false;
    bool processedUpdated = false;

    if (validOriginal) {
        try {
            std::vector<uint8_t> tempRgbBuffer(currentOriginal->width * currentOriginal->height * 3);
            yuyvToRGB(static_cast<const uint8_t*>(currentOriginal->dataPtr),
                tempRgbBuffer.data(),
                currentOriginal->width,
                currentOriginal->height);
            {
                std::lock_guard<std::mutex> lock(stateMutex_);
                if (texOrig_ && SDL_UpdateTexture(texOrig_.get(), nullptr, tempRgbBuffer.data(), currentOriginal->width * 3) == 0) {
                    originalUpdated = true;
                } else if (texOrig_) {
                    reportError("Failed to update original texture: " + std::string(SDL_GetError()));
                }
            }
        }
        catch (const std::exception& e) {
            reportError("Original frame processing error: " + std::string(e.what()));
        }
    }

    if (validProcessed) {
        try {
            std::vector<uint8_t> tempRgbBuffer(currentProcessed->width * currentProcessed->height * 3);
            yuyvToRGB(static_cast<const uint8_t*>(currentProcessed->dataPtr),
                tempRgbBuffer.data(),
                currentProcessed->width,
                currentProcessed->height);
            {
                std::lock_guard<std::mutex> lock(stateMutex_);
                if (texProc_ && SDL_UpdateTexture(texProc_.get(), nullptr, tempRgbBuffer.data(), currentProcessed->width * 3) == 0) {
                    processedUpdated = true;
                } else if (texProc_) {
                    reportError("Failed to update processed texture: " + std::string(SDL_GetError()));
                }
            }
        }
        catch (const std::exception& e) {
            reportError("Processed frame processing error: " + std::string(e.what()));
        }
    }

    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        if (!renderer_) {
            spdlog::error("[SdlDisplayConcrete] Renderer is null, cannot render.");
            return;
        }

        SDL_SetRenderDrawColor(renderer_.get(), 128, 128, 128, 255);
        SDL_RenderClear(renderer_.get());

        if (texOrig_ && originalUpdated && lastOriginal_ && lastOriginal_->dataPtr) {
            SDL_Rect rectLeft = {0, 0, displayWidth_ / 2, displayHeight_};
            SDL_RenderCopy(renderer_.get(), texOrig_.get(), nullptr, &rectLeft);
        }

        if (texProc_ && processedUpdated && lastProcessed_ && lastProcessed_->dataPtr) {
            SDL_Rect rectRight = {displayWidth_ / 2, 0, displayWidth_ / 2, displayHeight_};
            SDL_RenderCopy(renderer_.get(), texProc_.get(), nullptr, &rectRight);
        }

        SDL_RenderPresent(renderer_.get());
    }

    if ((validOriginal || validProcessed) && metricAggregator_ && currentProcessed) {
        auto frameEndTime = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(frameEndTime - frameStartTime).count();
        static uint64_t totalFramesExpected = 0;
        totalFramesExpected++;

        DisplayStats stats;
        stats.timestamp = std::chrono::system_clock::now();
        stats.renderTimeMs = static_cast<double>(elapsed);
        stats.latencyMs = 0.0;
        stats.droppedFrames = totalFramesExpected - frameCounter_;
        if (validProcessed) frameCounter_++;

        spdlog::debug("[SdlDisplayConcrete] Pushing DisplayStats: frame={}, renderTimeMs={:.2f}, latencyMs={:.2f}, droppedFrames={}",
            currentProcessed->frameNumber, stats.renderTimeMs, stats.latencyMs, stats.droppedFrames);
        metricAggregator_->mergeDisplay(currentProcessed->frameNumber, stats);
    }

    if (originalQueue_ && processedQueue_ && (originalQueue_->size() > 10 || processedQueue_->size() > 10)) {
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
}




//==================================================================================================
// Modification (2025-06-01 07:48 PM -04): Added renderFrame method implementation
inline void SdlDisplayConcrete::renderFrame_1(void* dataPtr, int width, int height) {
    std::lock_guard<std::mutex> lock(stateMutex_);

    if (!running_ || !texProc_ || !dataPtr) {
        spdlog::warn("[SdlDisplayConcrete] renderFrame called but not running or invalid data/texProc_");
        return;
    }

    size_t requiredSize = width * height * 3;
    if (procRgbBuffer_.size() < requiredSize) {
        procRgbBuffer_.resize(requiredSize);
    }

    yuyvToRGB(
        static_cast<const uint8_t*>(dataPtr),
        procRgbBuffer_.data(),
        width,
        height
    );

    if (SDL_UpdateTexture(texProc_.get(), nullptr, procRgbBuffer_.data(), width * 3) != 0) {
        reportError(std::string("Failed to update processed texture in renderFrame: ") + SDL_GetError());
    }
}



inline void SdlDisplayConcrete::renderFrame() {
    if (!renderer_) {
        spdlog::error("[SdlDisplayConcrete] Renderer is null, cannot render.");
        return;
    }

    SDL_RenderClear(renderer_.get());

    // Draw original on left half
    if (texOrig_) {
        SDL_Rect dstLeft = {0, 0, displayWidth_ / 2, displayHeight_};
        SDL_RenderCopy(renderer_.get(), texOrig_.get(), nullptr, &dstLeft);
    }

    // Draw processed on right half
    if (texProc_) {
        SDL_Rect dstRight = {displayWidth_ / 2, 0, displayWidth_ / 2, displayHeight_};
        SDL_RenderCopy(renderer_.get(), texProc_.get(), nullptr, &dstRight);
    }

    SDL_RenderPresent(renderer_.get());
}

inline void SdlDisplayConcrete::setErrorCallback(std::function<void(const std::string&)> callback) {
    errorCallback_ = std::move(callback);
}

// inline void SdlDisplayConcrete::closeDisplay() {
//     running_ = false;
//     destroySDLResources();
//     // Reset unique_ptrs to ensure proper cleanup
//     texOrig_.reset();
//     texProc_.reset();
//     renderer_.reset();
//     window_.reset();
//     SDL_Quit();
//     initialized_ = false;
//     spdlog::info("[SdlDisplayConcrete] Display closed.");
// }
//===============================================================================================================
inline void SdlDisplayConcrete::closeDisplay() {
    running_ = false;
    
    // Destroy SDL resources with proper locking order
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        texOrig_.reset();
        texProc_.reset();
        renderer_.reset();
        window_.reset();
    }
    
    SDL_Quit();
    initialized_ = false;
    spdlog::info("[SdlDisplayConcrete] Display closed.");
}
//===============================================================================================================


inline void SdlDisplayConcrete::yuyvToRGB(const uint8_t* yuyv, uint8_t* rgb, int width, int height) {
    auto clamp = [](int x) { return (x < 0) ? 0 : (x > 255 ? 255 : x); };
    int pixels = width * height;
    for (int i = 0, j = 0; i < pixels * 2; i += 4, j += 6) {
        // Y0 U Y1 V
        uint8_t Y0 = yuyv[i + 0];
        uint8_t U  = yuyv[i + 1];
        uint8_t Y1 = yuyv[i + 2];
        uint8_t V  = yuyv[i + 3];

        int C1 = (int)Y0 - 16;
        int C2 = (int)Y1 - 16;
        int D  = (int)U  - 128;
        int E  = (int)V  - 128;

        // Pixel 1
        int R1 = clamp(( 298 * C1           + 409 * E + 128) >> 8);
        int G1 = clamp(( 298 * C1 - 100 * D - 208 * E + 128) >> 8);
        int B1 = clamp(( 298 * C1 + 516 * D           + 128) >> 8);

        // Pixel 2
        int R2 = clamp(( 298 * C2           + 409 * E + 128) >> 8);
        int G2 = clamp(( 298 * C2 - 100 * D - 208 * E + 128) >> 8);
        int B2 = clamp(( 298 * C2 + 516 * D           + 128) >> 8);

        rgb[j + 0] = (uint8_t)R1;
        rgb[j + 1] = (uint8_t)G1;
        rgb[j + 2] = (uint8_t)B1;

        rgb[j + 3] = (uint8_t)R2;
        rgb[j + 4] = (uint8_t)G2;
        rgb[j + 5] = (uint8_t)B2;
    }
}

#endif // SDL_DISPLAY_CONCRETE_NEW_H



///=====================TESTING  code Final Version ==============================