#pragma once

#include <string>
#include <vector>
#include <fstream>
#include <iostream>
#include <sstream>
#include <chrono>
#include <mutex>

enum class LogLevel {
    INFO,
    WARNING,
    ERROR_LEVEL,
    DEBUG,
    SUCCESS
};

struct LogEntry {
    std::string message;
    LogLevel level;
    std::string timestamp;
};

class Logger {
private:
    static Logger* instance;
    std::vector<LogEntry> logs;
    std::ofstream logFile;
    std::mutex logMutex;
    
    Logger();
    std::string GetLevelString(LogLevel level);
    std::string GetTimestamp();
    
public:
    static Logger& Instance();
    ~Logger();
    
    void Log(const std::string& message, LogLevel level = LogLevel::INFO);
    void Info(const std::string& message);
    void Warning(const std::string& message);
    void Error(const std::string& message);
    void Debug(const std::string& message);
    void Success(const std::string& message);
    
    const std::vector<LogEntry>& GetLogs() const;
    void Clear();
    void SaveToFile(const std::string& filename = "engine.log");
};

// Convenience macros
#define LOG_INFO(msg) Logger::Instance().Info(msg)
#define LOG_WARN(msg) Logger::Instance().Warning(msg)
#define LOG_ERROR(msg) Logger::Instance().Error(msg)
#define LOG_DEBUG(msg) Logger::Instance().Debug(msg)
#define LOG_SUCCESS(msg) Logger::Instance().Success(msg)
