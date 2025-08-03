Below is one complete example of an “integrated‐solution” that uses the new SharedQueue–based pipeline. In this example the factories and test framework are updated so that:

The DataConcrete (capture) component pushes every captured frame to two queues:
One for the algorithm (to be processed)
One for the display (to show the “original” image)
The AlgorithmConcrete component reads from the algorithm’s input queue, processes the frame, and then pushes the processed frame into a “processed” queue.
The SdlDisplayConcrete component is constructed with references to both the “original” and “processed” queues and internally spawns threads that continuously pop frames, convert from YUYV to RGB, and update its textures.


Below is a **sample `README.md`** file that **documents** your entire **ERL Stage 1 Framework**. It summarizes each **stage** of the architecture (SystemModelingFactory, SystemCaptureFactory, SystemProfilingFactory, ConcreteComponentFactory, and the user-facing `main.cpp`) and explains how the pieces fit together into a modular, asynchronous pipeline for capturing camera data, running algorithms, and profiling performance. Feel free to adjust names, file paths, or any other details to suit your actual project structure.

---

# ERL Stage 1 Framework

This repository contains the **ERL Stage 1 Framework**, a modular system for **asynchronous camera capture**, **algorithmic processing**, **SoC (System-on-Chip) performance monitoring**, and **profiling/logging**. The framework is designed with a **clear separation of concerns** and uses **interfaces** plus corresponding **concrete** implementations for data, algorithms, and SoC metrics.

## Table of Contents

- [Overview](#overview)
- [Architecture](#architecture)
  - [Stage 1: SystemModelingFactory](#stage-1-systemmodelingfactory)
  - [Stage 2: SystemCaptureFactory](#stage-2-systemcapturefactory)
  - [Stage 3: SystemProfilingFactory](#stage-3-systemprofilingfactory)
  - [Stage 4: ConcreteComponentFactory](#stage-4-concretecomponentfactory)
  - [Stage 5: User Interface / main.cpp](#stage-5-user-interface--maincpp)
- [Installation](#installation)
- [Usage](#usage)
  - [Sample main.cpp](#sample-maincpp)
- [Features](#features)
- [Directory Structure](#directory-structure)
- [License](#license)

---

## Overview

The ERL Stage 1 Framework revolves around capturing frames from **one or more cameras**, optionally **processing** them in an **algorithm** thread, **monitoring** SoC performance, and periodically **profiling** and **logging** system metrics to CSV. The design uses the following primary interfaces:

- **IData / DataConcrete**: Interacts with camera data (V4L2 or another backend).
- **IAlgorithm / AlgorithmConcrete**: Encapsulates an algorithm (e.g., a vision or ML process).
- **ISoC / SoCConcrete**: Monitors SoC (e.g., Jetson Nano) via tegrastats or similar.
- **ISystemProfiling**: Allows a consumer (like `SystemProfilingFactory`) to retrieve metrics (SoC stats, camera FPS, queue sizes, and algorithm performance).

These modules are **wired** together in an **asynchronous** pipeline, ensuring each runs **independently** in its own thread without blocking others. A **SharedQueue** decouples camera producers from the algorithm consumer, and `ISystemProfiling` decouples metric providers from the profiling consumer.

---

## Architecture

### **Stage 1: SystemModelingFactory**
- **Creates and configures** the building blocks:
  - **IData** objects (e.g., `DataConcrete`) for cameras.
  - **IAlgorithm** objects (e.g., `AlgorithmConcrete`) for frame processing.
  - **ISoC** objects (e.g., `SoCConcrete`) for SoC performance monitoring.
  - Optional modules (IRawDataFormat, IConstraints, IOptimization, ILearning, etc.).
- Typically used if you want a single factory to produce all “concrete” components with some default configs or branching logic.

### **Stage 2: SystemCaptureFactory**
- **Coordinates the asynchronous capture system**:
  - **Multiple cameras** each run a `captureLoop()` in separate threads, producing frames into a **SharedQueue**.
  - An **algorithm thread** pulls frames from the queue via `algorithmLoop()`.
  - An optional **display thread** (`displayLoop()`) can render frames or UI.
  - A **SoC monitoring thread** (`monitorLoop()`) periodically queries SoC metrics.
- **Implements `ISystemProfiling`** to publish metrics:
  - `getSoCMetrics()`: e.g., CPU usage, temp.
  - `getCameraMetrics(int index)`: e.g., FPS and queue size.
  - `getAlgorithmMetrics()`: e.g., algorithm FPS and processing time.
- Asynchronous design **decouples** cameras from the algorithm, avoiding blocking calls.

### **Stage 3: SystemProfilingFactory**
- **Periodically queries** `ISystemProfiling` interface (provided by `SystemCaptureFactory`).
- **Writes** these metrics to a CSV file in a background **profilingThread** at a set interval (e.g., once per second).
- Minimizes overhead by simply calling the metrics functions that retrieve counters or stored stats.

### **Stage 4: ConcreteComponentFactory**
- A **high-level** or “mini main” factory that:
  - Creates `SystemCaptureFactory` with specific SoC, Algorithm, and camera instances.
  - Creates `SystemProfilingFactory` referencing that `SystemCaptureFactory`.
  - Offers convenient methods (`startSystem()`, `stopSystem()`) to **initialize** the entire pipeline or **shut it down**.

### **Stage 5: User Interface / main.cpp**
- A final **application entry point** that:
  - **Instantiates** the `ConcreteComponentFactory` (or directly uses `SystemCaptureFactory` and `SystemProfilingFactory`).
  - Applies custom camera, algorithm, and SoC configurations.
  - Starts the system, runs for a desired time, demonstrates `pauseAll()`/`resumeAll()`, etc.
  - Stops profiling and capture and then exits.

---

## Installation

1. **Clone the repo**:
   ```bash
   git clone https://github.com/yourusername/ERL_Stage_1_Framework_03.git
   ```
2. **Navigate to the project directory**:
   ```bash
   cd ERL_Stage_1_Framework_03
   ```
3. **Install dependencies** (e.g., CMake, spdlog, SDL2, etc.):
   ```bash
   # Example
   sudo apt-get install libspdlog-dev libsdl2-dev
   # or your local environment's method
   ```
4. **Build**:
   ```bash
   mkdir build && cd build
   cmake ..
   make
   # Optionally, make install
   ```

---

## Usage

1. **Create** or **configure** cameras, SoC, and algorithm with `SystemCaptureFactory` or via `SystemModelingFactory`.
2. **Optionally** create a `SystemProfilingFactory` referencing the `SystemCaptureFactory` as `ISystemProfiling`.
3. **Initialize** capture with `captureFactory.initializeCapture(...)` and **start profiling** with `profilingFactory.startProfiling("metrics.csv")`.
4. **Run** your application, optionally `pauseAll()` or `resumeAll()`.
5. **Stop** profiling and capture with `profilingFactory.stopProfiling()` and `captureFactory.stopCapture()`.

### Sample main.cpp

```cpp
int main() {
    try {
        // Create SoC, Algorithm, Cameras
        auto soc     = std::make_shared<SoCConcrete>();
        auto algo    = std::make_shared<AlgorithmConcrete>();
        auto camera0 = std::make_shared<DataConcrete>();
        auto camera1 = std::make_shared<DataConcrete>();

        // Build SystemCaptureFactory
        SystemCaptureFactory captureFactory(soc, algo, camera0, camera1);

        // Build SystemProfilingFactory from captureFactory (ISystemProfiling)
        SystemProfilingFactory profilingFactory(captureFactory);

        // Camera & Algorithm configs
        CameraConfig camConfig{640, 480, 30, "YUYV"};
        AlgorithmConfig algoConfig{4};

        // Initialize & start
        captureFactory.initializeCapture(camConfig, algoConfig);
        profilingFactory.startProfiling("PerformanceMetrics.csv");

        // Simulate runtime
        std::this_thread::sleep_for(std::chrono::seconds(10));

        // Pause, wait, resume
        captureFactory.pauseAll();
        std::this_thread::sleep_for(std::chrono::seconds(2));
        captureFactory.resumeAll();

        // Stop
        profilingFactory.stopProfiling();
        captureFactory.stopCapture();
    } 
    catch (const std::exception& e) {
        spdlog::error("Fatal error: {}", e.what());
        return 1;
    }
    return 0;
}
```

---

## Features

- **Asynchronous Pipeline**: Multiple cameras, SoC monitoring, algorithm threads, and optional display run concurrently.  
- **Modular Design**: Each stage (Modeling, Capture, Profiling) is separated by interfaces, enabling easy swapping or testing.  
- **Performance Logging**: Collect SoC stats, camera FPS, and algorithm processing times to CSV for offline analysis.  
- **Error Handling & Callbacks**: Each component can report errors to a higher-level callback.  
- **Extensible**: Add more cameras, additional algorithms, or more SoC stats by expanding the relevant interfaces/implementations.

---

## Directory Structure

A typical layout might look like this:

```
YourProject/
├── CMakeLists.txt
├── main.cpp
├── Stage_01/
│   ├── Interfaces/
│   │   ├── IData.h
│   │   ├── IAlgorithm.h
│   │   ├── ISoC.h
│   │   ├── ISystemProfiling.h
│   ├── SharedStructures/
│   │   ├── FrameData.h
│   │   ├── CameraConfig.h
│   │   ├── AlgorithmConfig.h
│   │   ├── SoCConfig.h
│   │   ├── SharedQueue.h
│   ├── Concretes/
│   │   ├── DataConcrete.h
│   │   ├── AlgorithmConcrete.h
│   │   ├── SoCConcrete.h
│   │   └── SdlDisplayConcrete.h
│   ├── Factories/
│   │   ├── SystemModelingFactory.h
│   │   ├── SystemCaptureFactory.h
│   │   └── SystemCaptureFactory.cpp
├── Stage_02/
│   ├── Factories/
│   │   └── systemProfilingFactory.h
├── ...
└── README.md
```

---

## License

This project is licensed under the [**Your License**] License. See the [LICENSE](LICENSE) file for details.

---

### Conclusion

The **ERL Stage 1 Framework** offers a **full-stack** asynchronous solution for camera capture, real-time algorithmic processing, SoC performance monitoring, and CSV-based profiling. By following the **five-stage** architecture—**SystemModelingFactory**, **SystemCaptureFactory**, **SystemProfilingFactory**, **ConcreteComponentFactory**, and a user-level **main.cpp**—you gain:

- **Modular** design.  
- **Scalable** concurrency.  
- **Easy** performance logging (CSV).  
- **Clear** testability and extension points.

Use this framework as a **foundation** for advanced robotics, computer vision, or embedded AI applications where you need to capture camera data in real time, run algorithms, and measure system performance metrics with minimal overhead.