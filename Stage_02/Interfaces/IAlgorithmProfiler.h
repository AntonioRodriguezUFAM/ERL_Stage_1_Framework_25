// IAlgorithmProfiler.h
#pragma once
#include <string>

class IAlgorithmProfiler {
public:
    virtual ~IAlgorithmProfiler() = default;
    virtual std::string algorithmProfiler() = 0; 
    virtual void startProfiler() = 0;
    virtual void stopProfiler() = 0;
    // Possibly startProfiler(), stopProfiler(), etc.
};