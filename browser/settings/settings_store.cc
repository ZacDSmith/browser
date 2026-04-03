#include "browser/settings/settings_store.h"

#include <fstream>
#include <utility>

namespace browser::settings {

SettingsStore::SettingsStore(std::filesystem::path storage_path, bool private_mode)
    : storage_path_(std::move(storage_path)), private_mode_(private_mode) {}

bool SettingsStore::Load() {
  values_.clear();
  if (private_mode_ || !std::filesystem::exists(storage_path_)) {
    return true;
  }

  std::ifstream input(storage_path_);
  if (!input.is_open()) {
    return false;
  }

  std::string line;
  while (std::getline(input, line)) {
    const auto split = line.find('=');
    if (split == std::string::npos) {
      continue;
    }
    values_[line.substr(0, split)] = line.substr(split + 1);
  }
  return true;
}

bool SettingsStore::Save() const {
  if (private_mode_) {
    return true;
  }

  std::filesystem::create_directories(storage_path_.parent_path());
  std::ofstream output(storage_path_, std::ios::trunc);
  if (!output.is_open()) {
    return false;
  }

  for (const auto& [key, value] : values_) {
    output << key << '=' << value << '\n';
  }
  return true;
}

void SettingsStore::Set(const std::string& key, const std::string& value) { values_[key] = value; }

std::string SettingsStore::Get(const std::string& key, const std::string& fallback) const {
  const auto it = values_.find(key);
  return it == values_.end() ? fallback : it->second;
}

bool SettingsStore::private_mode() const { return private_mode_; }

}  // namespace browser::settings
