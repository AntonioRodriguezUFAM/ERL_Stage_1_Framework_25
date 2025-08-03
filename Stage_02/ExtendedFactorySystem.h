// ExtendedFactorySystem.h

#pragma once
#include <string>
#include <memory>
#include <chrono>
#include <vector>
#include <iostream>
#include <mutex>
#include <fstream>
#include <iomanip>
#include <optional>
#include <ctime>

/***********************************************
 * Shared Structures
 ***********************************************/
struct CameraConfig {
    int width{640};
    int height{480};
    // etc.
};

struct DisplayConfig {
    int width{1280};
    int height{720};
    bool fullScreen{false};
    std::string windowTitle{"Extended Abstract Factory Display"};
};

struct SoCStats {
    std::chrono::system_clock::time_point timestamp;
    int CPUutil{0};
    int GPUutil{0};
    // etc.
};

struct CameraStats {
    std::chrono::system_clock::time_point timestamp;
    double fps{0.0};
    int frameNumber{0};
};

struct AlgorithmStats {
    std::chrono::system_clock::time_point timestamp;
    double inferenceTimeMs{0.0};
    double confidenceScore{0.0}; // example
};

struct DisplayStats {
    std::chrono::system_clock::time_point timestamp;
    double renderTimeMs{0.0};
    int droppedFrames{0};
};

struct PowerStats {
    std::chrono::system_clock::time_point timestamp;
    double voltage{0.0};
    double current{0.0};
    double power() const { return voltage * current; }
};

/***********************************************
 * Interfaces
 ***********************************************/
class ISoC {
public:
    virtual ~ISoC() = default;
    virtual void initializeSoC() = 0;
    virtual SoCStats getSoCMetrics() = 0;
};

class IData {
public:
    virtual ~IData() = default;
    virtual bool openDevice(const std::string& path) = 0;
    virtual bool configure(const CameraConfig& cfg) = 0;
    virtual bool dequeFrame() = 0;
    virtual CameraStats getCameraMetrics() = 0;
};

class IAlgorithm {
public:
    virtual ~IAlgorithm() = default;
    virtual void startAlgorithm() = 0;
    virtual void stopAlgorithm() = 0;
    virtual AlgorithmStats getAlgorithmMetrics() = 0;
};

class IDisplay {
public:
    virtual ~IDisplay() = default;
    virtual bool configure(const DisplayConfig& cfg) = 0;
    virtual bool initializeDisplay(int w, int h) = 0;
    virtual void renderAndPollEvents() = 0;
    virtual DisplayStats getDisplayMetrics() = 0;
};

class IPMU {
public:
    virtual ~IPMU() = default;
    virtual void initializePMU() = 0;
    virtual PowerStats readPowerData() = 0;
};

/***********************************************
 * Concrete Implementations
 ***********************************************/

// SoC Concrete
class SoCConcrete : public ISoC {
public:
    void initializeSoC() override {
        std::cout << "[SoCConcrete] SoC Initialized.\n";
    }
    SoCStats getSoCMetrics() override {
        SoCStats s;
        s.timestamp = std::chrono::system_clock::now();
        s.CPUutil = 42;  // fake
        s.GPUutil = 58;  // fake
        return s;
    }
};

// Data Concrete
class DataConcrete : public IData {
public:
    bool openDevice(const std::string& path) override {
        std::cout << "[DataConcrete] Open device: " << path << "\n";
        return true;
    }
    bool configure(const CameraConfig& cfg) override {
        std::cout << "[DataConcrete] Configure camera: " << cfg.width << "x" 
                  << cfg.height << "\n";
        return true;
    }
    bool dequeFrame() override {
        // simulate capturing a frame
        return true;
    }
    CameraStats getCameraMetrics() override {
        CameraStats c;
        c.timestamp = std::chrono::system_clock::now();
        c.fps = 30.0; // fake
        c.frameNumber = 123;
        return c;
    }
};

// Algorithm Concrete
class AlgorithmConcrete : public IAlgorithm {
public:
    void startAlgorithm() override {
        std::cout << "[AlgorithmConcrete] Algorithm started.\n";
    }
    void stopAlgorithm() override {
        std::cout << "[AlgorithmConcrete] Algorithm stopped.\n";
    }
    AlgorithmStats getAlgorithmMetrics() override {
        AlgorithmStats a;
        a.timestamp = std::chrono::system_clock::now();
        a.inferenceTimeMs = 5.5;   // fake
        a.confidenceScore  = 0.97; // fake
        return a;
    }
};

// Display Concrete
class SdlDisplayConcrete : public IDisplay {
public:
    bool configure(const DisplayConfig& cfg) override {
        std::cout << "[SdlDisplayConcrete] Configure: " 
                  << cfg.width << "x" << cfg.height 
                  << " title=" << cfg.windowTitle << "\n";
        return true;
    }
    bool initializeDisplay(int w, int h) override {
        std::cout << "[SdlDisplayConcrete] Initialize window: "
                  << w << "x" << h << "\n";
        return true;
    }
    void renderAndPollEvents() override {
        // Suppose we poll SDL events, etc.
    }
    DisplayStats getDisplayMetrics() override {
        DisplayStats d;
        d.timestamp = std::chrono::system_clock::now();
        d.renderTimeMs = 16.7;   // fake ~60fps
        d.droppedFrames= 0;      // fake
        return d;
    }
};

// Power Measurement (PMU) Concrete
class PowerConcrete : public IPMU {
public:
    void initializePMU() override {
        std::cout << "[PowerConcrete] Lynsyn Lite init.\n";
    }
    PowerStats readPowerData() override {
        PowerStats p;
        p.timestamp = std::chrono::system_clock::now();
        // Fake read from sensor
        p.voltage = 1.2;
        p.current = 0.8;
        return p;
    }
};


/***********************************************
 * Factories: each domain
 ***********************************************/

class ISoCFactory {
public:
    virtual ~ISoCFactory()=default;
    virtual std::shared_ptr<ISoC> createSoC()=0;
};

class SoCConcreteFactory : public ISoCFactory {
public:
    std::shared_ptr<ISoC> createSoC() override {
        return std::make_shared<SoCConcrete>();
    }
};

class IDataFactory {
public:
    virtual ~IDataFactory()=default;
    virtual std::shared_ptr<IData> createDataCapture()=0;
};

class DataConcreteFactory : public IDataFactory {
public:
    std::shared_ptr<IData> createDataCapture() override {
        return std::make_shared<DataConcrete>();
    }
};

class IAlgorithmFactory {
public:
    virtual ~IAlgorithmFactory()=default;
    virtual std::shared_ptr<IAlgorithm> createAlgorithm()=0;
};

class AlgorithmConcreteFactory : public IAlgorithmFactory {
public:
    std::shared_ptr<IAlgorithm> createAlgorithm() override {
        return std::make_shared<AlgorithmConcrete>();
    }
};

class IDisplayFactory {
public:
    virtual ~IDisplayFactory()=default;
    virtual std::shared_ptr<IDisplay> createDisplay()=0;
};

class DisplayConcreteFactory : public IDisplayFactory {
public:
    std::shared_ptr<IDisplay> createDisplay() override {
        return std::make_shared<SdlDisplayConcrete>();
    }
};

class IPMUFactory {
public:
    virtual ~IPMUFactory()=default;
    virtual std::shared_ptr<IPMU> createPMU()=0;
};

class PowerConcreteFactory : public IPMUFactory {
public:
    std::shared_ptr<IPMU> createPMU() override {
        return std::make_shared<PowerConcrete>();
    }
};

/***********************************************
 * Extended Abstract Factory (IComponentFactory)
 ***********************************************/
class IComponentFactory {
public:
    virtual ~IComponentFactory()=default;
    virtual std::shared_ptr<ISoCFactory>       getSoCFactory() const = 0;
    virtual std::shared_ptr<IDataFactory>      getDataFactory() const = 0;
    virtual std::shared_ptr<IAlgorithmFactory> getAlgorithmFactory() const = 0;
    virtual std::shared_ptr<IDisplayFactory>   getDisplayFactory() const = 0;
    virtual std::shared_ptr<IPMUFactory>       getPMUFactory() const = 0;
};

class ConcreteComponentFactory : public IComponentFactory {
public:
    ConcreteComponentFactory()
     : soCFactory_(std::make_shared<SoCConcreteFactory>())
     , dataFactory_(std::make_shared<DataConcreteFactory>())
     , algoFactory_(std::make_shared<AlgorithmConcreteFactory>())
     , displayFactory_(std::make_shared<DisplayConcreteFactory>())
     , pmuFactory_(std::make_shared<PowerConcreteFactory>())
    {}

    std::shared_ptr<ISoCFactory> getSoCFactory() const override {
        return soCFactory_;
    }
    std::shared_ptr<IDataFactory> getDataFactory() const override {
        return dataFactory_;
    }
    std::shared_ptr<IAlgorithmFactory> getAlgorithmFactory() const override {
        return algoFactory_;
    }
    std::shared_ptr<IDisplayFactory> getDisplayFactory() const override {
        return displayFactory_;
    }
    std::shared_ptr<IPMUFactory> getPMUFactory() const override {
        return pmuFactory_;
    }

private:
    std::shared_ptr<ISoCFactory>       soCFactory_;
    std::shared_ptr<IDataFactory>      dataFactory_;
    std::shared_ptr<IAlgorithmFactory> algoFactory_;
    std::shared_ptr<IDisplayFactory>   displayFactory_;
    std::shared_ptr<IPMUFactory>       pmuFactory_;
};


/***********************************************
 * Metrics Aggregator
 ***********************************************/
struct AggregatedRow {
    // All optional; if any subsystem didn't produce data at a time, we can skip or fill
    std::chrono::system_clock::time_point timestamp;

    std::optional<SoCStats>      soc;
    std::optional<CameraStats>   cam;
    std::optional<AlgorithmStats>algo;
    std::optional<DisplayStats>  disp;
    std::optional<PowerStats>    pmu;
};

class MetricsAggregator {
public:
    // Called by each subsystem
    void logSoC(const SoCStats& s) {
        std::lock_guard<std::mutex> lock(mutex_);
        AggregatedRow row;
        row.timestamp = s.timestamp;
        row.soc = s;
        buffer_.push_back(row);
    }
    void logCamera(const CameraStats& c) {
        std::lock_guard<std::mutex> lock(mutex_);
        AggregatedRow row;
        row.timestamp = c.timestamp;
        row.cam = c;
        buffer_.push_back(row);
    }
    void logAlgorithm(const AlgorithmStats& a) {
        std::lock_guard<std::mutex> lock(mutex_);
        AggregatedRow row;
        row.timestamp = a.timestamp;
        row.algo = a;
        buffer_.push_back(row);
    }
    void logDisplay(const DisplayStats& d) {
        std::lock_guard<std::mutex> lock(mutex_);
        AggregatedRow row;
        row.timestamp = d.timestamp;
        row.disp = d;
        buffer_.push_back(row);
    }
    void logPower(const PowerStats& p) {
        std::lock_guard<std::mutex> lock(mutex_);
        AggregatedRow row;
        row.timestamp = p.timestamp;
        row.pmu = p;
        buffer_.push_back(row);
    }

    // Example: merges newly pushed rows by nearest timestamps
    // and writes to CSV or something. For brevity, we do a simple dump.
    void flushToCSV(const std::string& filename) {
        std::lock_guard<std::mutex> lock(mutex_);
        std::ofstream file(filename, std::ios::app);

        // If first time, write a header
        if(file.tellp() == 0) {
            file << "Timestamp,SoC_CPU,SoC_GPU,CameraFPS,Frame#,AlgoInferMs,AlgoConf,"
                 << "DispRenderMs,DispDropped,PowerVoltage,PowerCurrent\n";
        }
        for(const auto& row: buffer_) {
            auto t_c = std::chrono::system_clock::to_time_t(row.timestamp);
            file << std::put_time(std::localtime(&t_c), "%Y-%m-%d %H:%M:%S") << ",";

            if(row.soc.has_value()) {
                file << row.soc->CPUutil << "," << row.soc->GPUutil << ",";
            } else {
                file << "," << ",";
            }

            if(row.cam.has_value()) {
                file << row.cam->fps << "," << row.cam->frameNumber << ",";
            } else {
                file << "," << ",";
            }

            if(row.algo.has_value()) {
                file << row.algo->inferenceTimeMs << "," << row.algo->confidenceScore << ",";
            } else {
                file << "," << ",";
            }

            if(row.disp.has_value()) {
                file << row.disp->renderTimeMs << "," << row.disp->droppedFrames << ",";
            } else {
                file << "," << ",";
            }

            if(row.pmu.has_value()) {
                file << row.pmu->voltage << "," << row.pmu->current;
            } else {
                file << "," ;
            }
            file << "\n";
        }
        buffer_.clear();
    }

private:
    std::vector<AggregatedRow> buffer_;
    std::mutex mutex_;
};

/***********************************************
 * Example usage in main
 ***********************************************/
/*
int main() {
    auto factory = std::make_shared<ConcreteComponentFactory>();

    auto soCObj = factory->getSoCFactory()->createSoC();
    auto dataObj= factory->getDataFactory()->createDataCapture();
    auto algoObj= factory->getAlgorithmFactory()->createAlgorithm();
    auto dispObj= factory->getDisplayFactory()->createDisplay();
    auto pmuObj= factory->getPMUFactory()->createPMU();

    // aggregator
    MetricsAggregator aggregator;

    // Initialize
    soCObj->initializeSoC();
    dataObj->openDevice("/dev/video0");
    dataObj->configure(CameraConfig{640,480});
    algoObj->startAlgorithm();
    dispObj->configure(DisplayConfig{1280,720,false,"Extended Example"});
    dispObj->initializeDisplay(1280,720);
    pmuObj->initializePMU();

    // Suppose we do multiple cycles
    for(int i=0; i<10; i++) {
        aggregator.logSoC(soCObj->getSoCMetrics());
        aggregator.logCamera(dataObj->getCameraMetrics());
        aggregator.logAlgorithm(algoObj->getAlgorithmMetrics());
        aggregator.logDisplay(dispObj->getDisplayMetrics());
        aggregator.logPower(pmuObj->readPowerData());

        dispObj->renderAndPollEvents();
        dataObj->dequeFrame();

        // etc. sleep or do real-time loop
    }

    // flush aggregator
    aggregator.flushToCSV("all_metrics_log.csv");

    algoObj->stopAlgorithm();
    return 0;
}
*/

