    # README

    ## Overview

    The `ISystemProfiling` interface acts as an abstract contract that defines the communication protocol between `SystemCaptureFactory` (metrics publisher) and `SystemProfilingFactory` (metrics consumer). By implementing this interface, we decouple the factories, enabling modular and testable design.

    ## 1. The ISystemProfiling Interface

    The `ISystemProfiling` interface defines methods to retrieve metrics from the `SystemCaptureFactory` without exposing its internal implementation. It provides a structured way to access the required metrics.

    ## 2. The SystemCaptureFactory Implements ISystemProfiling

    The `SystemCaptureFactory` collects metrics from its components (e.g., `SoCConcrete`, `DataConcrete`, `AlgorithmConcrete`) and provides these metrics to the `SystemProfilingFactory` through the `ISystemProfiling` interface.

    ### Responsibility Split

    - **SystemCaptureFactory**: Acts as the publisher of metrics, implementing the `ISystemProfiling` interface. It gathers metrics from various components and makes them available through the interface.
    - **SystemProfilingFactory**: Acts as the subscriber, retrieving metrics from `SystemCaptureFactory` via the `ISystemProfiling` interface. It processes these metrics, such as logging them to a file or performing further analysis.

    ## 3. The SystemProfilingFactory Uses ISystemProfiling

    The `SystemProfilingFactory` interacts with `SystemCaptureFactory` via the `ISystemProfiling` interface. It pulls metrics at regular intervals and processes them (e.g., logs to a file).

    ## 4. Usage in ConcreteComponentFactory

    The `ConcreteComponentFactory` acts as a test harness for initializing and connecting the factories.

    ## 5. Main Program
    To initialize SystemCaptureFactory in your main() function, you need to first create the required components (SoCConcrete, AlgorithmConcrete, DataConcrete) and then pass them as arguments to the SystemCaptureFactory constructor. Here's how you can do it step-by-step:

    int main() {
        // Create the required components
        SoCConcrete socComponent;
        AlgorithmConcrete algorithmComponent;
        DataConcrete dataComponent;

        // Initialize SystemCaptureFactory with the components
        SystemCaptureFactory captureFactory(socComponent, algorithmComponent, dataComponent);

        // Initialize SystemProfilingFactory with the captureFactory
        SystemProfilingFactory profilingFactory(captureFactory);

        // Example usage: Pull metrics and process them
        profilingFactory.processMetrics();

        return 0;
    }
   
    ## Advantages of This Design

    ### Clear Communication Protocol

    The `ISystemProfiling` interface ensures that the communication between factories is well-defined and modular.

    ### Scalability

    Adding new metrics requires changes only in `ISystemProfiling` and `SystemCaptureFactory`, without impacting other parts of the system.

    ### Flexibility

    The `ISystemProfiling` interface allows for different implementations, such as a mock `SystemCaptureFactory` for testing.

    ### Separation of Concerns

    Each factory has a focused responsibility, enhancing code maintainability.



    //================================================
// Metrics.h
#pragma once
#include <chrono>
#include <string>
#include <vector>

// Metric Structures

struct SoCStats {
    int RAM_Usage_MB;
    int CPU_Utilization_Percent[4];
    int CPU_Frequency_MHz[4];
    float CPU_Temperature_C;
    float GPU_Temperature_C;
    std::chrono::system_clock::time_point timestamp;
};

struct CameraStats {
    double fps;
    int queueSize;
    int frameWidth;
    int frameHeight;
    std::chrono::system_clock::time_point timestamp;
};

struct AlgorithmStats {
    double latency_ms;
    double confidence;
    double fps;
    std::chrono::system_clock::time_point timestamp;
};

struct SdlStats {
    double renderTime_ms;
    int droppedFrames;
    std::chrono::system_clock::time_point timestamp;
};

struct LynsynLiteStats {
    double current_mA[3];
    double voltage_V[3];
    double power_mW[3];
    std::chrono::system_clock::time_point timestamp;
};

// Profiler Interface

class ISystemProfiler {
public:
    virtual ~ISystemProfiler() = default;
    virtual void pushSoCStats(const SoCStats& stats) = 0;
    virtual void pushCameraStats(const CameraStats& stats) = 0;
    virtual void pushAlgorithmStats(const AlgorithmStats& stats) = 0;
    virtual void pushSdlStats(const SdlStats& stats) = 0;
    virtual void pushLynsynStats(const LynsynLiteStats& stats) = 0;
};

// Concrete Implementation of SystemProfiler

class SystemProfilerConcrete : public ISystemProfiler {
public:
    void pushSoCStats(const SoCStats& stats) override;
    void pushCameraStats(const CameraStats& stats) override;
    void pushAlgorithmStats(const AlgorithmStats& stats) override;
    void pushSdlStats(const SdlStats& stats) override;
    void pushLynsynStats(const LynsynLiteStats& stats) override;

private:
    void logToCSV(); // Aggregation logic
};

// Constructor-Based Dependency Injection Example

// SoCConcrete
class SoCConcrete {
public:
    explicit SoCConcrete(std::shared_ptr<ISystemProfiler> profiler);
    void monitorAndReport();
private:
    std::shared_ptr<ISystemProfiler> profiler_;
};

// DataConcrete
class DataConcrete {
public:
    DataConcrete(std::shared_ptr<ISystemProfiler> profiler,
                 std::shared_ptr<SharedQueue<FrameData>> algoQueue,
                 std::shared_ptr<SharedQueue<FrameData>> dispQueue);
    void captureAndReport();
private:
    std::shared_ptr<ISystemProfiler> profiler_;
};

// AlgorithmConcrete
class AlgorithmConcrete {
public:
    AlgorithmConcrete(std::shared_ptr<ISystemProfiler> profiler,
                      std::shared_ptr<SharedQueue<FrameData>> inputQueue,
                      std::shared_ptr<SharedQueue<FrameData>> outputQueue);
    void processAndReport();
private:
    std::shared_ptr<ISystemProfiler> profiler_;
};

// SdlDisplayConcrete
class SdlDisplayConcrete {
public:
    SdlDisplayConcrete(std::shared_ptr<ISystemProfiler> profiler,
                       std::shared_ptr<SharedQueue<FrameData>> originalQueue,
                       std::shared_ptr<SharedQueue<FrameData>> processedQueue);
    void renderAndReport();
private:
    std::shared_ptr<ISystemProfiler> profiler_;
};

// LynsynLiteConcrete
class LynsynLiteConcrete {
public:
    explicit LynsynLiteConcrete(std::shared_ptr<ISystemProfiler> profiler);
    void monitorPowerAndReport();
private:
    std::shared_ptr<ISystemProfiler> profiler_;
};


    ===========================================