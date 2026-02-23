#include "baseline.h"
#include "hash.h"
#include "logger.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>


namespace fs = std::filesystem;

Baseline::Baseline(const std::string &baselinePath) : path_(baselinePath) {}

FileMap Baseline::scanDir(const std::string &dir) {
  FileMap result;
  for (auto &entry : fs::recursive_directory_iterator(
           dir, fs::directory_options::skip_permission_denied)) {
    if (!entry.is_regular_file())
      continue;
    std::string p = entry.path().string();
    std::string h = sha256_file(p);
    if (!h.empty()) {
      result[p] = h;
    }
  }
  return result;
}

void Baseline::load() {
  entries_.clear();
  std::ifstream f(path_);
  if (!f.is_open())
    return;
  std::string line;
  while (std::getline(f, line)) {
    auto sep = line.find('\t');
    if (sep == std::string::npos)
      continue;
    std::string hash = line.substr(0, sep);
    std::string path = line.substr(sep + 1);
    entries_[path] = hash;
  }
}

void Baseline::save() const {
  std::ofstream f(path_, std::ios::trunc);
  for (auto &[path, hash] : entries_) {
    f << hash << "\t" << path << "\n";
  }
}

void Baseline::create(const std::string &dir) {
  LOG_INFO("Creating baseline for: " + dir);
  entries_ = scanDir(dir);
  save();
  LOG_INFO("Baseline saved to " + path_ + " (" +
           std::to_string(entries_.size()) + " files)");
}

CheckResult Baseline::compare(const std::string &dir) const {
  FileMap current = scanDir(dir);
  CheckResult result;

  for (auto &[path, hash] : current) {
    auto it = entries_.find(path);
    if (it == entries_.end()) {
      result.added.push_back(path);
    } else if (it->second != hash) {
      result.modified.push_back(path);
    }
  }

  for (auto &[path, hash] : entries_) {
    if (current.find(path) == current.end()) {
      result.removed.push_back(path);
    }
  }

  std::sort(result.added.begin(), result.added.end());
  std::sort(result.removed.begin(), result.removed.end());
  std::sort(result.modified.begin(), result.modified.end());

  return result;
}

void Baseline::update(const std::string &path, const std::string &hash) {
  entries_[path] = hash;
  save();
}

void Baseline::remove(const std::string &path) {
  entries_.erase(path);
  save();
}
