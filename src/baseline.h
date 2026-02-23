#pragma once
#include <string>
#include <unordered_map>

using FileMap = std::unordered_map<std::string, std::string>;

struct CheckResult {
  std::vector<std::string> added;
  std::vector<std::string> removed;
  std::vector<std::string> modified;
};

class Baseline {
public:
  explicit Baseline(const std::string &baselinePath);

  void create(const std::string &dir);
  CheckResult compare(const std::string &dir) const;

  void load();
  void save() const;

  const FileMap &entries() const { return entries_; }
  void update(const std::string &path, const std::string &hash);
  void remove(const std::string &path);

private:
  std::string path_;
  FileMap entries_;

  static FileMap scanDir(const std::string &dir);
};
