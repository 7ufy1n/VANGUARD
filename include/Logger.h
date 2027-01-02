#pragma once
#include <fstream>
#include <string>

class Logger {
public:
    explicit Logger(const std::string& filePath);
    void log(const std::string& eventName, float x, float y, size_t segment);

private:
    std::ofstream file;
    static std::string currentTimestamp();
};
