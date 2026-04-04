#pragma once

#include <functional>
#include <memory>

#include "browser/app/app_config.h"
#include "browser/bookmarks/bookmarks_service.h"
#include "browser/downloads/downloads_service.h"
#include "browser/history/history_service.h"
#include "browser/navigation/navigation_controller.h"
#include "browser/tabs/tab_controller.h"
#include "browser/window/native_window.h"
#include "platform/shared/browser_engine.h"

namespace browser::profiles {
class ProfileManager;
}

namespace browser::settings {
class SettingsStore;
}

namespace browser::window {

using NativeWindowFactory =
    std::function<std::unique_ptr<INativeWindow>(const browser::app::AppConfig&, NativeWindowCallbacks)>;
using PrivateWindowLauncher = std::function<bool(const browser::app::AppConfig&)>;

class WindowController : public platform::shared::IBrowserEngineObserver {
 public:
  WindowController(const browser::app::AppConfig& config, browser::settings::SettingsStore& settings,
                   browser::profiles::ProfileManager& profiles,
                   platform::shared::IBrowserEngine& engine);
  WindowController(const browser::app::AppConfig& config, browser::settings::SettingsStore& settings,
                   browser::profiles::ProfileManager& profiles,
                   platform::shared::IBrowserEngine& engine, NativeWindowFactory native_window_factory);
  WindowController(const browser::app::AppConfig& config, browser::settings::SettingsStore& settings,
                   browser::profiles::ProfileManager& profiles,
                   platform::shared::IBrowserEngine& engine, NativeWindowFactory native_window_factory,
                   PrivateWindowLauncher private_window_launcher);

  int Run();

  void OnTabAddressChanged(browser::tabs::TabId tab_id, const std::string& url) override;
  void OnTabTitleChanged(browser::tabs::TabId tab_id, const std::string& title) override;
  void OnTabLoadingStateChanged(browser::tabs::TabId tab_id, bool is_loading, bool can_go_back,
                                bool can_go_forward) override;
  void OnDownloadUpdated(browser::tabs::TabId tab_id, const std::string& url,
                         const std::string& target_path, const std::string& status) override;

 private:
  void BindCallbacks();
  void OpenInitialTab();
  browser::tabs::TabId CreateTab(const std::string& input);
  void OpenPrivateWindow();
  void AddBookmarkForActiveTab();
  void SaveStartupUrl(const std::string& input);
  void ActivateTab(browser::tabs::TabId id);
  void CloseTab(browser::tabs::TabId id);
  void NavigateActiveTab(const std::string& input);
  void SyncTabsUi();
  void SyncActiveTabUi();
  void SyncSettingsUi();

  const browser::app::AppConfig& config_;
  browser::settings::SettingsStore& settings_;
  browser::profiles::ProfileManager& profiles_;
  platform::shared::IBrowserEngine& engine_;
  browser::tabs::TabController tabs_;
  browser::navigation::NavigationController navigation_;
  browser::downloads::DownloadsService downloads_;
  browser::bookmarks::BookmarksService bookmarks_;
  browser::history::HistoryService history_;
  std::unique_ptr<INativeWindow> native_window_;
  NativeWindowFactory native_window_factory_;
  PrivateWindowLauncher private_window_launcher_;
  bool shell_ready_ = false;
  bool engine_ready_ = false;
};

std::unique_ptr<INativeWindow> CreateNativeWindow(const browser::app::AppConfig& config,
                                                  NativeWindowCallbacks callbacks);

}  // namespace browser::window
