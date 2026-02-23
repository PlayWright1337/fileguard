#include "config.h"
#include <algorithm>
#include <fstream>
#include <sstream>


static std::string trim(const std::string &s) {
  size_t start = s.find_first_not_of(" \t\r\n");
  size_t end = s.find_last_not_of(" \t\r\n");
  if (start == std::string::npos)
    return "";
  return s.substr(start, end - start + 1);
}

Config loadConfig(const std::string &iniPath) {
  Config cfg;
  std::ifstream f(iniPath);
  if (!f.is_open())
    return cfg;

  std::string line;
  while (std::getline(f, line)) {
    line = trim(line);
    if (line.empty() || line[0] == '#' || line[0] == ';')
      continue;
    auto eq = line.find('=');
    if (eq == std::string::npos)
      continue;
    std::string key = trim(line.substr(0, eq));
    std::string val = trim(line.substr(eq + 1));

    if (key == "watch_dir")
      cfg.watchDir = val;
    if (key == "baseline_path")
      cfg.baselinePath = val;
    if (key == "log_path")
      cfg.logPath = val;
    if (key == "recursive")
      cfg.recursive = (val == "true" || val == "1");
  }
  return cfg;
}
