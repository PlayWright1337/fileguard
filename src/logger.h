#pragma once
#include <string>
#include <fstream>
#include <mutex>

enum class LogLevel { INFO, WARN, ALERT, ERR };

class Logger {
public:
    static Logger& instance();

    void init(const std::string& path);
    void log(LogLevel level, const std::string& message);

    void info(const std::string& msg)  { log(LogLevel::INFO,  msg); }
    void warn(const std::string& msg)  { log(LogLevel::WARN,  msg); }
    void alert(const std::string& msg) { log(LogLevel::ALERT, msg); }
    void err(const std::string& msg)   { log(LogLevel::ERR,   msg); }

private:
    Logger() = default;
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    std::ofstream file_;
    std::mutex    mutex_;

    static std::string timestamp();
    static std::string levelTag(LogLevel level);
    static std::string levelColor(LogLevel level);
};

#define LOG_INFO(msg)  Logger::instance().info(msg)
#define LOG_WARN(msg)  Logger::instance().warn(msg)
#define LOG_ALERT(msg) Logger::instance().alert(msg)
#define LOG_ERR(msg)   Logger::instance().err(msg)
