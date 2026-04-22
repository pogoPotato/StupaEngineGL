#include "logger.h"
#include <iomanip>

Logger* Logger::instance = nullptr;

Logger::Logger() {
    logFile.open("engine.log", std::ios::app);
}

Logger::~Logger() {
    if (logFile.is_open()) {
        logFile.close();
    }
}

Logger& Logger::Instance() {
    if (!instance) {
        instance = new Logger();
    }
    return *instance;
}

std::string Logger::GetTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
    
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time), "%H:%M:%S") << "." << ms.count();
    return ss.str();
}

//AI suggented me to add this function and use it in Log() instead of repeating the switch statement every time. not sure if it's better but here we are.
std::string Logger::GetLevelString(LogLevel level) {
    switch (level) {
        case LogLevel::INFO:
            return "[INFO]";
        case LogLevel::WARNING:
            return "[WARN]";
        case LogLevel::ERROR_LEVEL:
            return "[ERROR]";
        case LogLevel::DEBUG:
            return "[DEBUG]";
        case LogLevel::SUCCESS:
            return "[✓]";
        default:
            return "[LOG]";
    }
}

void Logger::Log(const std::string& message, LogLevel level) {
    std::lock_guard<std::mutex> lock(logMutex);
    
    std::string timestamp = GetTimestamp();
    std::string levelStr = GetLevelString(level);
    std::string fullMessage = levelStr + " " + message;
    
    LogEntry entry{message, level, timestamp};
    logs.push_back(entry);
    
    // Console output
    if (level == LogLevel::ERROR_LEVEL) {
        std::cerr << timestamp << " " << fullMessage << std::endl;
    } else {
        std::cout << timestamp << " " << fullMessage << std::endl;
    }
    
    // File output
    if (logFile.is_open()) {
        logFile << timestamp << " " << fullMessage << std::endl;
        logFile.flush();
    }
}

void Logger::Info(const std::string& message) {
    Log(message, LogLevel::INFO);
}

void Logger::Warning(const std::string& message) {
    Log(message, LogLevel::WARNING);
}

void Logger::Error(const std::string& message) {
    Log(message, LogLevel::ERROR_LEVEL);
}

void Logger::Debug(const std::string& message) {
    Log(message, LogLevel::DEBUG);
}

void Logger::Success(const std::string& message) {
    Log(message, LogLevel::SUCCESS);
}

const std::vector<LogEntry>& Logger::GetLogs() const {
    return logs;
}

void Logger::Clear() {
    std::lock_guard<std::mutex> lock(logMutex);
    logs.clear();
}

void Logger::SaveToFile(const std::string& filename) {
    std::ofstream file(filename);
    if (file.is_open()) {
        for (const auto& entry : logs) {
            std::string levelStr = GetLevelString(entry.level);
            file << entry.timestamp << " " << levelStr << " " << entry.message << std::endl;
        }
        file.close();
    }
}
