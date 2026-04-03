#include "browser/app/browser_application.h"

#include <memory>
#include <utility>

#include "browser/profiles/profile_manager.h"
#include "browser/settings/settings_store.h"
#include "browser/window/window_controller.h"
#include "platform/shared/browser_engine.h"

namespace browser::app {

BrowserApplication::BrowserApplication(AppConfig config) : config_(std::move(config)) {}

BrowserApplication::~BrowserApplication() = default;

void BrowserApplication::BootstrapState() {
  settings_store_ = std::make_unique<browser::settings::SettingsStore>(
      config_.data_root / "settings.cfg", config_.private_mode);
  settings_store_->Load();

  profile_manager_ =
      std::make_unique<browser::profiles::ProfileManager>(config_.data_root, config_.private_mode);
  engine_ = platform::shared::CreateBrowserEngine(config_);

  window_controller_ = std::make_unique<browser::window::WindowController>(
      config_, *settings_store_, *profile_manager_, *engine_);
}

int BrowserApplication::Run() {
  BootstrapState();
  return window_controller_->Run();
}

}  // namespace browser::app
