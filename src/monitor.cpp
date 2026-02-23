#include "monitor.h"
#include "logger.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <string>
#include <vector>
#include <windows.h>

Monitor::Monitor(const std::string &dir, EventCallback cb)
    : dir_(dir), callback_(std::move(cb)), running_(false) {}

Monitor::~Monitor() { stop(); }

void Monitor::start() {
  running_ = true;
  thread_ = std::thread(&Monitor::run, this);
}

void Monitor::stop() {
  running_ = false;
  if (thread_.joinable()) {
    thread_.join();
  }
}

void Monitor::run() {
  HANDLE hDir =
      CreateFileA(dir_.c_str(), FILE_LIST_DIRECTORY,
                  FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                  nullptr, OPEN_EXISTING,
                  FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED, nullptr);

  if (hDir == INVALID_HANDLE_VALUE) {
    LOG_ERR("Cannot open directory for monitoring: " + dir_);
    return;
  }

  OVERLAPPED ov{};
  ov.hEvent = CreateEvent(nullptr, TRUE, FALSE, nullptr);

  const DWORD NOTIFY_FLAGS =
      FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME |
      FILE_NOTIFY_CHANGE_SIZE | FILE_NOTIFY_CHANGE_LAST_WRITE |
      FILE_NOTIFY_CHANGE_CREATION;

  const size_t BUF_SIZE = 65536;
  std::vector<BYTE> buf(BUF_SIZE);

  while (running_) {
    DWORD bytesReturned = 0;
    ResetEvent(ov.hEvent);

    BOOL ok = ReadDirectoryChangesW(hDir, buf.data(), (DWORD)buf.size(), TRUE,
                                    NOTIFY_FLAGS, &bytesReturned, &ov, nullptr);

    if (!ok && GetLastError() != ERROR_IO_PENDING) {
      LOG_ERR("ReadDirectoryChangesW failed");
      break;
    }

    HANDLE events[2] = {ov.hEvent};
    DWORD wait = WaitForSingleObject(ov.hEvent, 500);

    if (wait == WAIT_TIMEOUT)
      continue;
    if (wait != WAIT_OBJECT_0)
      break;

    GetOverlappedResult(hDir, &ov, &bytesReturned, FALSE);

    if (bytesReturned == 0)
      continue;

    FILE_NOTIFY_INFORMATION *info = nullptr;
    DWORD offset = 0;
    std::string pending_rename;

    do {
      info = reinterpret_cast<FILE_NOTIFY_INFORMATION *>(buf.data() + offset);

      int wlen = info->FileNameLength / sizeof(WCHAR);
      int utf8len = WideCharToMultiByte(CP_UTF8, 0, info->FileName, wlen,
                                        nullptr, 0, nullptr, nullptr);
      std::string name(utf8len, '\0');
      WideCharToMultiByte(CP_UTF8, 0, info->FileName, wlen, name.data(),
                          utf8len, nullptr, nullptr);
      std::string fullPath = dir_ + "\\" + name;

      FileEvent ev;
      ev.path = fullPath;

      switch (info->Action) {
      case FILE_ACTION_ADDED:
        ev.action = FileAction::Added;
        callback_(ev);
        break;
      case FILE_ACTION_REMOVED:
        ev.action = FileAction::Removed;
        callback_(ev);
        break;
      case FILE_ACTION_MODIFIED:
        ev.action = FileAction::Modified;
        callback_(ev);
        break;
      case FILE_ACTION_RENAMED_OLD_NAME:
        pending_rename = fullPath;
        break;
      case FILE_ACTION_RENAMED_NEW_NAME:
        ev.action = FileAction::Renamed;
        ev.oldPath = pending_rename;
        callback_(ev);
        pending_rename.clear();
        break;
      }

      offset += info->NextEntryOffset;
    } while (info->NextEntryOffset != 0);
  }

  CloseHandle(ov.hEvent);
  CloseHandle(hDir);
}
