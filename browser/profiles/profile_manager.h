#pragma once

#include <filesystem>
#include <string>

namespace browser::profiles {

class ProfileManager {
 public:
  ProfileManager(std::filesystem::path data_root, bool private_mode);

  std::filesystem::path ActiveProfilePath() const;
  std::string ActiveProfileName() const;
  bool private_mode() const;

 private:
  std::filesystem::path data_root_;
  bool private_mode_ = false;
};

}  // namespace browser::profiles
