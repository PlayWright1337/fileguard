#pragma once
#include <string>

struct Config {
  std::string watchDir = ".";
  std::string baselinePath = ".fileguard_baseline";
  std::string logPath = "fileguard.log";
  bool recursive = true;
};

Config loadConfig(const std::string &iniPath);
