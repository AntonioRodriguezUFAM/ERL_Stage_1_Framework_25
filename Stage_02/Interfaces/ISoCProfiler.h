// ISoCProfiler.h
#pragma once
#include <string>

class ISoCProfiler {
public:
    virtual ~ISoCProfiler() = default;
    virtual std::string profileSoC() = 0; 
    virtual void startProfiler() = 0;
    virtual void stopProfiler() = 0;
    
};
// Compare this snippet from Stage_02/Interfaces/IHardwareProfiler.h: