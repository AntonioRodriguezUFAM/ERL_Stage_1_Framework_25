// ZeroCopyFrameData.h


#pragma once
#include <cstdint>
#include <memory>
#include <vector>
#include <chrono>



class ZeroCopyFrameData {
public:
    
    // Add default constructor (if allowed by your logic)
    ZeroCopyFrameData() = default; 

    ZeroCopyFrameData(
        std::shared_ptr<std::vector<uint8_t>> data,
        size_t size,
        int width,
        int height,
        int bufferIndex,
        int frameNumber
    ) :
        dataPtr(data ? data->data() : nullptr),
        size(size),
        width(width),
        height(height),
        bufferIndex(bufferIndex),
        frameNumber(frameNumber),
        captureTime(std::chrono::system_clock::now()),  // ? Add capture time here
        dataHolder(data)
    {}

    ZeroCopyFrameData(
        std::shared_ptr<std::vector<uint8_t>> data,
        size_t size,
        int width,
        int height,
        int bufferIndex,
        int frameNumber,
        std::chrono::system_clock::time_point timestamp
    ) :
        dataPtr(data ? data->data() : nullptr),
        size(size),
        width(width),
        height(height),
        bufferIndex(bufferIndex),
        frameNumber(frameNumber),
        captureTime(timestamp),
        dataHolder(data)
    {}

    // === Accessors ===
    /**
     * This ensures the frame:
    Has memory (dataPtr)
    Has valid size and dimensions
    Has a non-zero timestamp (captureTime)
     * 
    */
    bool isValid() const {
        return dataPtr != nullptr &&
               size > 0 &&
               width > 0 &&
               height > 0 &&
               captureTime.time_since_epoch().count() > 0;
    }

    void* dataPtr;
    size_t size;
    int width;
    int height;
    int bufferIndex;
    int frameNumber;
    // Add this field for timestamping capture
    std::chrono::system_clock::time_point captureTime;

private:
    std::shared_ptr<std::vector<uint8_t>> dataHolder;
};
// This shared_ptr holds the data to ensure it remains valid