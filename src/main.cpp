#include <atomic>
#include <filesystem>
#include <iostream>
#include <string>


#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "baseline.h"
#include "config.h"
#include "hash.h"
#include "logger.h"
#include "monitor.h"


namespace fs = std::filesystem;

static const char *GREEN = "\033[32;1m";
static const char *RED = "\033[31;1m";
static const char *YELLOW = "\033[33;1m";
static const char *CYAN = "\033[36;1m";
static const char *RESET = "\033[0m";

static std::atomic<bool> g_quit{false};

static BOOL WINAPI ctrlHandler(DWORD type) {
  if (type == CTRL_C_EVENT || type == CTRL_BREAK_EVENT) {
    g_quit = true;
    return TRUE;
  }
  return FALSE;
}

static void enableVirtualTerminal() {
  HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
  DWORD mode = 0;
  GetConsoleMode(hOut, &mode);
  SetConsoleMode(hOut, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
}

static void printBanner() {
  std::cout << CYAN << "  ______ _ _      ____                     _ \n"
            << " |  ____(_) |    / ___|_   _  __ _ _ __ __| |\n"
            << " | |__   _| |   | |  _| | | |/ _` | '__/ _` |\n"
            << " |  __| | | |   | |_| | |_| | (_| | | | (_| |\n"
            << " |_|    |_|_|    \\____/\\__,_|\\__,_|_|  \\__,_|\n"
            << "                                               \n"
            << RESET;
  std::cout
      << "  File Integrity Monitor v1.0  |  Enterprise Security Tooling\n\n";
}

static void printUsage(const char *prog) {
  std::cout << "Usage:\n"
            << "  " << prog
            << " baseline <directory>   Create or update baseline\n"
            << "  " << prog
            << " check    <directory>   One-shot integrity check (exit 1 on "
               "violations)\n"
            << "  " << prog
            << " monitor  <directory>   Real-time file-change monitoring\n"
            << "\nOptions:\n"
            << "  --baseline <path>   Path to baseline file   (default: "
               ".fileguard_baseline)\n"
            << "  --log      <path>   Path to log file        (default: "
               "fileguard.log)\n"
            << "  --config   <path>   Path to INI config file (default: "
               "fileguard.ini)\n\n";
}

static std::string resolveArg(int argc, char *argv[], const std::string &flag,
                              const std::string &fallback) {
  for (int i = 1; i < argc - 1; ++i) {
    if (argv[i] == flag)
      return argv[i + 1];
  }
  return fallback;
}

static int cmdBaseline(const std::string &dir,
                       const std::string &baselinePath) {
  if (!fs::exists(dir)) {
    std::cout << RED << "[ERROR] Directory does not exist: " << dir << RESET
              << "\n";
    return 1;
  }
  Baseline bl(baselinePath);
  bl.create(dir);
  std::cout << GREEN << "\u2713 Baseline created successfully: " << baselinePath
            << RESET << "\n";
  return 0;
}

static int cmdCheck(const std::string &dir, const std::string &baselinePath) {
  if (!fs::exists(baselinePath)) {
    std::cout << RED << "[ERROR] Baseline not found. Run: fileguard baseline "
              << dir << RESET << "\n";
    return 1;
  }
  Baseline bl(baselinePath);
  bl.load();
  CheckResult result = bl.compare(dir);

  bool clean =
      result.added.empty() && result.removed.empty() && result.modified.empty();

  if (clean) {
    std::cout << GREEN << "\u2713 Integrity check passed. All "
              << bl.entries().size() << " files are unmodified." << RESET
              << "\n";
    return 0;
  }

  for (auto &f : result.modified) {
    LOG_ALERT("MODIFIED  " + f);
  }
  for (auto &f : result.added) {
    LOG_ALERT("ADDED     " + f);
  }
  for (auto &f : result.removed) {
    LOG_ALERT("DELETED   " + f);
  }

  std::cout << RED << "\u2717 Integrity violations detected:\n"
            << "  Modified : " << result.modified.size() << "\n"
            << "  Added    : " << result.added.size() << "\n"
            << "  Deleted  : " << result.removed.size() << RESET << "\n";

  return 1;
}

static int cmdMonitor(const std::string &dir, const std::string &baselinePath) {
  if (!fs::exists(dir)) {
    std::cout << RED << "[ERROR] Directory does not exist: " << dir << RESET
              << "\n";
    return 1;
  }

  Baseline bl(baselinePath);
  if (fs::exists(baselinePath)) {
    bl.load();
    LOG_INFO("Loaded baseline with " + std::to_string(bl.entries().size()) +
             " entries");
  } else {
    LOG_WARN("No baseline found. Monitoring changes without hash verification. "
             "Run 'baseline' first.");
  }

  SetConsoleCtrlHandler(ctrlHandler, TRUE);
  LOG_INFO("Monitoring: " + dir + "  (Ctrl+C to quit)");

  Monitor mon(dir, [&](const FileEvent &ev) {
    switch (ev.action) {
    case FileAction::Added: {
      std::string hash = sha256_file(ev.path);
      auto it = bl.entries().find(ev.path);
      if (it == bl.entries().end()) {
        LOG_ALERT("ADDED    : " + ev.path + "  sha256=" + hash.substr(0, 16) +
                  "...");
      }
      break;
    }
    case FileAction::Removed:
      LOG_ALERT("DELETED  : " + ev.path);
      break;
    case FileAction::Modified: {
      std::string hash = sha256_file(ev.path);
      auto it = bl.entries().find(ev.path);
      if (it != bl.entries().end() && it->second != hash && !hash.empty()) {
        LOG_ALERT("MODIFIED : " + ev.path + "  sha256=" + hash.substr(0, 16) +
                  "...");
      } else if (!hash.empty()) {
        LOG_INFO("changed  : " + ev.path);
      }
      break;
    }
    case FileAction::Renamed:
      LOG_ALERT("RENAMED  : " + ev.oldPath + "  ->  " + ev.path);
      break;
    }
  });

  mon.start();
  while (!g_quit) {
    Sleep(100);
  }
  mon.stop();

  LOG_INFO("Monitor stopped.");
  return 0;
}

int main(int argc, char *argv[]) {
  enableVirtualTerminal();
  printBanner();

  if (argc < 3) {
    printUsage(argv[0]);
    return 1;
  }

  std::string configPath = resolveArg(argc, argv, "--config", "fileguard.ini");
  Config cfg = loadConfig(configPath);

  std::string baselinePath =
      resolveArg(argc, argv, "--baseline", cfg.baselinePath);
  std::string logPath = resolveArg(argc, argv, "--log", cfg.logPath);

  Logger::instance().init(logPath);

  std::string command = argv[1];
  std::string dir = argv[2];

  if (!fs::exists(dir)) {
    dir = (fs::current_path() / dir).string();
  }

  if (command == "baseline")
    return cmdBaseline(dir, baselinePath);
  if (command == "check")
    return cmdCheck(dir, baselinePath);
  if (command == "monitor")
    return cmdMonitor(dir, baselinePath);

  std::cout << RED << "[ERROR] Unknown command: " << command << RESET << "\n\n";
  printUsage(argv[0]);
  return 1;
}
