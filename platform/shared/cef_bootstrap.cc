#include "platform/shared/cef_bootstrap.h"

#include <utility>

namespace platform::shared {

CefBootstrap::CefBootstrap(CefBootstrapConfig config) : config_(std::move(config)) {}

bool CefBootstrap::IsAvailable() const {
  return config_.enabled && std::filesystem::exists(IncludePath() / "cef_app.h") &&
         std::filesystem::exists(ReleasePath() / "libcef.lib") &&
         std::filesystem::exists(ResourcesPath());
}

std::string CefBootstrap::StatusMessage() const {
  if (!config_.enabled) {
    return "CEF disabled. Running with mock engine.";
  }
  if (!std::filesystem::exists(config_.cef_root)) {
    return "CEF root not found at third_party/cef.";
  }
  if (!std::filesystem::exists(IncludePath() / "cef_app.h")) {
    return "CEF headers not found under third_party/cef/include.";
  }
  if (!std::filesystem::exists(ReleasePath() / "libcef.lib")) {
    return "CEF library not found under third_party/cef/Release.";
  }
  if (!std::filesystem::exists(ResourcesPath())) {
    return "CEF Resources directory not found under third_party/cef/Resources.";
  }
  return "CEF runtime available";
}

std::filesystem::path CefBootstrap::IncludePath() const { return config_.cef_root / "include"; }

std::filesystem::path CefBootstrap::ReleasePath() const { return config_.cef_root / "Release"; }

std::filesystem::path CefBootstrap::ResourcesPath() const { return config_.cef_root / "Resources"; }

}  // namespace platform::shared
