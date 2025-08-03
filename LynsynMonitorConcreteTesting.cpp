// LynsynMonitorConcreteTesting.cpp

#include "Stage_01/Concretes/LynsynMonitorConcrete.h"
#include "Stage_01/SharedStructures/ThreadManager.h"
#include "Stage_01/SharedStructures/LynsynMonitorConfig.h"
#include <spdlog/spdlog.h>
#include "../nlohmann/json.hpp"

#include <cassert>
#include <fstream>

int main() {
    spdlog::set_level(spdlog::level::trace);
    ThreadManager tm;

    // auto agg = std::make_shared<SystemMetricsAggregatorConcreteV2>(json{
    //     {"metrics_csv", "/tmp/test_metrics.csv"},
    //     {"metrics_json", "/tmp/test_metrics.ndjson"},
    //     {"retention_window_sec", 120}}
    //     );

    auto agg = std::make_shared<SystemMetricsAggregatorConcreteV2>(json{
            {"metrics_csv", config.value("metrics_csv", "build/realtime_metrics.csv")},
            {"metrics_json", config.value("metrics_json", "build/realtime_metrics.ndjson")},
            {"retention_window_sec", config.value("retention_window_sec", 120)}});
        if (!agg) {
            throw std::runtime_error("Failed to create metrics aggregator");
        }

    LynsynMonitorConfig cfg{
        "/tmp/test_lynsyn.csv",
        true,
        5.0,
        15,
        0ULL,
        0ULL
    };

    LynsynMonitorConcrete mon(agg, tm);
    mon.setErrorCallback([](const std::string& msg) { spdlog::error("[Lynsyn] {}", msg); });
    mon.setSampleCallback([](const LynsynSample& sample) {
        spdlog::info("Sample: time={}, current0={}, voltage0={}",
                     lynsyn_cyclesToSeconds(sample.time), sample.current[0], sample.voltage[0]);
    });

    assert(mon.configure(cfg));
    assert(mon.initialize());
    mon.startMonitoring();

    std::this_thread::sleep_for(std::chrono::seconds(10));
    mon.stop();

    assert(!tm.hasActiveThreads("Lynsyn"));
    assert(std::filesystem::exists("/tmp/test_lynsyn.csv"));
    std::ifstream csv("/tmp/test_lynsyn.csv");
    std::string line;
    std::getline(csv, line); // Header
    assert(std::getline(csv, line)); // At least one data line
    csv.close();

    spdlog::info("Lynsyn unit test passed");
    return 0;
}