#pragma once

#include <filesystem>
#include <string>

namespace platform::shared {

struct CefBootstrapConfig {
  std::filesystem::path cef_root;
  bool enabled = false;
};

class CefBootstrap {
 public:
  explicit CefBootstrap(CefBootstrapConfig config);

  bool IsAvailable() const;
  std::string StatusMessage() const;
  std::filesystem::path IncludePath() const;
  std::filesystem::path ReleasePath() const;
  std::filesystem::path ResourcesPath() const;

 private:
  CefBootstrapConfig config_;
};

}  // namespace platform::shared
