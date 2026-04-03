#pragma once

#include <memory>

#include "browser/app/app_config.h"

namespace browser::profiles {
class ProfileManager;
}

namespace browser::settings {
class SettingsStore;
}

namespace browser::window {
class WindowController;
}

namespace platform::shared {
class IBrowserEngine;
}

namespace browser::app {

class BrowserApplication {
 public:
  explicit BrowserApplication(AppConfig config);
  ~BrowserApplication();

  BrowserApplication(const BrowserApplication&) = delete;
  BrowserApplication& operator=(const BrowserApplication&) = delete;

  int Run();

 private:
  void BootstrapState();

  AppConfig config_;
  std::unique_ptr<browser::settings::SettingsStore> settings_store_;
  std::unique_ptr<browser::profiles::ProfileManager> profile_manager_;
  std::unique_ptr<platform::shared::IBrowserEngine> engine_;
  std::unique_ptr<browser::window::WindowController> window_controller_;
};

}  // namespace browser::app
