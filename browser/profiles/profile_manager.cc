#include "browser/profiles/profile_manager.h"

#include <utility>

namespace browser::profiles {

ProfileManager::ProfileManager(std::filesystem::path data_root, bool private_mode)
    : data_root_(std::move(data_root)), private_mode_(private_mode) {}

std::filesystem::path ProfileManager::ActiveProfilePath() const {
  return private_mode_ ? data_root_ / "profiles" / "private-temp"
                       : data_root_ / "profiles" / "default";
}

std::string ProfileManager::ActiveProfileName() const {
  return private_mode_ ? "private" : "default";
}

bool ProfileManager::private_mode() const { return private_mode_; }

}  // namespace browser::profiles
