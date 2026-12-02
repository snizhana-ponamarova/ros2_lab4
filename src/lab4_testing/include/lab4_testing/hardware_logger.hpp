#pragma once
#include <string>

enum LedColor { RED = 0, GREEN = 1 };

class HardwareLogger {
public:
    virtual ~HardwareLogger() = default;
    virtual void logCriticalFault(const std::string& reason, float voltage) = 0;
    virtual void setStatusLed(int color_code) = 0;
};
