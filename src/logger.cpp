#include "logger.h"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <windows.h>


Logger &Logger::instance() {
  static Logger inst;
  return inst;
}

void Logger::init(const std::string &path) {
  std::lock_guard<std::mutex> lock(mutex_);
  file_.open(path, std::ios::app);
}

std::string Logger::timestamp() {
  auto now = std::chrono::system_clock::now();
  std::time_t t = std::chrono::system_clock::to_time_t(now);
  std::tm tm{};
  localtime_s(&tm, &t);
  std::ostringstream oss;
  oss << std::put_time(&tm, "%Y-%m-%dT%H:%M:%S");
  return oss.str();
}

std::string Logger::levelTag(LogLevel level) {
  switch (level) {
  case LogLevel::INFO:
    return "[INFO ]";
  case LogLevel::WARN:
    return "[WARN ]";
  case LogLevel::ALERT:
    return "[ALERT]";
  case LogLevel::ERR:
    return "[ERROR]";
  }
  return "[?????]";
}

std::string Logger::levelColor(LogLevel level) {
  switch (level) {
  case LogLevel::INFO:
    return "\033[0m";
  case LogLevel::WARN:
    return "\033[33m";
  case LogLevel::ALERT:
    return "\033[31;1m";
  case LogLevel::ERR:
    return "\033[35;1m";
  }
  return "\033[0m";
}

void Logger::log(LogLevel level, const std::string &message) {
  std::lock_guard<std::mutex> lock(mutex_);
  std::string ts = timestamp();
  std::string tag = levelTag(level);
  std::string col = levelColor(level);
  std::string line = ts + " " + tag + " " + message;

  std::cout << col << line << "\033[0m" << "\n";

  if (file_.is_open()) {
    file_ << line << "\n";
    file_.flush();
  }
}
