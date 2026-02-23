#pragma once
#include <atomic>
#include <functional>
#include <string>
#include <thread>


enum class FileAction { Added, Removed, Modified, Renamed };

struct FileEvent {
  FileAction action;
  std::string path;
  std::string oldPath;
};

using EventCallback = std::function<void(const FileEvent &)>;

class Monitor {
public:
  Monitor(const std::string &dir, EventCallback cb);
  ~Monitor();

  void start();
  void stop();

private:
  std::string dir_;
  EventCallback callback_;
  std::thread thread_;
  std::atomic<bool> running_;

  void run();
};
