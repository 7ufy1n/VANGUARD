#include "Logger.h"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

Logger::Logger(const std::string& filePath) {
    file.open(filePath, std::ios::app);
    if (file.is_open() && file.tellp() == 0) {
        file << "timestamp,event,segment,x,y\n";
    }
}

void Logger::log(const std::string& eventName, float x, float y, size_t segment) {
    if (!file.is_open()) {
        return;
    }
    file << currentTimestamp() << ','
         << eventName << ','
         << segment << ','
         << std::fixed << std::setprecision(1)
         << x << ',' << y << '\n';
    file.flush();
}

std::string Logger::currentTimestamp() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t raw = std::chrono::system_clock::to_time_t(now);
    std::tm localTm{};
    localtime_s(&localTm, &raw);

    std::ostringstream out;
    out << std::put_time(&localTm, "%Y-%m-%d %H:%M:%S");
    return out.str();
}
