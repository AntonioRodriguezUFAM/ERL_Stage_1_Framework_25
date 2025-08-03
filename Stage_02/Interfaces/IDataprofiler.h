//IDataProfiler.h

#pragma once
#include <string>

class IDataProfiler {
public:
    virtual ~IDataProfiler() = default;
    virtual std::string profileData() = 0; 
    virtual void startProfiler() = 0;
    virtual void stopProfiler() = 0;
    // Possibly startProfiler(), stopProfiler(), etc.
};