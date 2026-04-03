#pragma once

#include <filesystem>
#include <string>
#include <unordered_map>

namespace browser::settings {

class SettingsStore {
 public:
  SettingsStore(std::filesystem::path storage_path, bool private_mode);

  bool Load();
  bool Save() const;

  void Set(const std::string& key, const std::string& value);
  std::string Get(const std::string& key, const std::string& fallback = "") const;
  bool private_mode() const;

 private:
  std::filesystem::path storage_path_;
  bool private_mode_ = false;
  std::unordered_map<std::string, std::string> values_;
};

}  // namespace browser::settings
