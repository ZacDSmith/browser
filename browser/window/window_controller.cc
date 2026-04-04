#include "browser/window/window_controller.h"

#include <windows.h>

#include "browser/profiles/profile_manager.h"
#include "browser/settings/settings_store.h"
#include "platform/shared/browser_engine.h"

namespace browser::window {

namespace {

bool LaunchPrivateWindowProcess(const browser::app::AppConfig& config) {
  wchar_t module_path[MAX_PATH] = {};
  GetModuleFileNameW(nullptr, module_path, MAX_PATH);

  std::wstring command_line = L"\"";
  command_line += module_path;
  command_line += L"\" --private";
  if (config.enable_cef) {
    command_line += L" --cef";
  }
  if (!config.startup_url.empty()) {
    command_line += L" --url=";
    command_line += std::wstring(config.startup_url.begin(), config.startup_url.end());
  }

  STARTUPINFOW startup_info = {};
  startup_info.cb = sizeof(startup_info);
  PROCESS_INFORMATION process_info = {};
  std::wstring mutable_command_line = command_line;
  const BOOL created = CreateProcessW(nullptr, mutable_command_line.data(), nullptr, nullptr, FALSE,
                                      0, nullptr, nullptr, &startup_info, &process_info);
  if (created) {
    CloseHandle(process_info.hThread);
    CloseHandle(process_info.hProcess);
  }
  return created == TRUE;
}

}  // namespace

WindowController::WindowController(const browser::app::AppConfig& config,
                                   browser::settings::SettingsStore& settings,
                                   browser::profiles::ProfileManager& profiles,
                                   platform::shared::IBrowserEngine& engine)
    : WindowController(config, settings, profiles, engine, &CreateNativeWindow,
                       &LaunchPrivateWindowProcess) {}

WindowController::WindowController(const browser::app::AppConfig& config,
                                   browser::settings::SettingsStore& settings,
                                   browser::profiles::ProfileManager& profiles,
                                   platform::shared::IBrowserEngine& engine,
                                   NativeWindowFactory native_window_factory)
    : WindowController(config, settings, profiles, engine, std::move(native_window_factory),
                       &LaunchPrivateWindowProcess) {}

WindowController::WindowController(const browser::app::AppConfig& config,
                                   browser::settings::SettingsStore& settings,
                                   browser::profiles::ProfileManager& profiles,
                                   platform::shared::IBrowserEngine& engine,
                                   NativeWindowFactory native_window_factory,
                                   PrivateWindowLauncher private_window_launcher)
    : config_(config),
      settings_(settings),
      profiles_(profiles),
      engine_(engine),
      tabs_(profiles.private_mode()),
      navigation_(engine),
      downloads_(profiles.private_mode()),
      history_(profiles.private_mode()),
      native_window_factory_(std::move(native_window_factory)),
      private_window_launcher_(std::move(private_window_launcher)) {
  engine_.SetObserver(this);
  BindCallbacks();
  OpenInitialTab();
}

void WindowController::OnTabAddressChanged(browser::tabs::TabId tab_id, const std::string& url) {
  if (auto* tab = tabs_.FindTab(tab_id); tab != nullptr) {
    tab->url = url;
  }
  if (tabs_.active_tab_id().has_value() && tabs_.active_tab_id().value() == tab_id) {
    SyncActiveTabUi();
  }
  SyncTabsUi();
}

void WindowController::OnTabTitleChanged(browser::tabs::TabId tab_id, const std::string& title) {
  if (auto* tab = tabs_.FindTab(tab_id); tab != nullptr) {
    tab->title = title.empty() ? "New Tab" : title;
  }
  if (tabs_.active_tab_id().has_value() && tabs_.active_tab_id().value() == tab_id) {
    SyncActiveTabUi();
  }
  SyncTabsUi();
}

void WindowController::OnTabLoadingStateChanged(browser::tabs::TabId tab_id, bool is_loading,
                                                bool can_go_back, bool can_go_forward) {
  if (auto* tab = tabs_.FindTab(tab_id); tab != nullptr) {
    tab->is_loading = is_loading;
    tab->can_go_back = can_go_back;
    tab->can_go_forward = can_go_forward;
    if (!is_loading && !tab->url.empty() && tab->url != "browser://newtab" &&
        tab->last_recorded_history_url != tab->url) {
      const std::string history_title = tab->title.empty() ? tab->url : tab->title;
      if (history_.RecordVisit(tab->url, history_title)) {
        tab->last_recorded_history_url = tab->url;
        if (shell_ready_) {
          native_window_->SetHistoryEntries(history_.entries());
        }
      }
    }
  }
  if (tabs_.active_tab_id().has_value() && tabs_.active_tab_id().value() == tab_id) {
    SyncActiveTabUi();
  }
}

void WindowController::OnDownloadUpdated(browser::tabs::TabId tab_id, const std::string& url,
                                         const std::string& target_path,
                                         const std::string& status) {
  (void)tab_id;
  downloads_.UpdateStatus(url, target_path, status);
  if (shell_ready_) {
    native_window_->SetDownloadsRecords(downloads_.records());
  }
}

void WindowController::BindCallbacks() {
  NativeWindowCallbacks callbacks;
  callbacks.on_new_tab = [this]() { CreateTab("browser://newtab"); };
  callbacks.on_open_private_window = [this]() { OpenPrivateWindow(); };
  callbacks.on_add_bookmark = [this]() { AddBookmarkForActiveTab(); };
  callbacks.on_save_startup_url = [this](const std::string& input) { SaveStartupUrl(input); };
  callbacks.on_navigate = [this](const std::string& input) { NavigateActiveTab(input); };
  callbacks.on_select_tab = [this](browser::tabs::TabId id) { ActivateTab(id); };
  callbacks.on_close_tab = [this](browser::tabs::TabId id) { CloseTab(id); };
  callbacks.on_back = [this]() {
    if (auto* tab = tabs_.GetActiveTab()) {
      navigation_.GoBack(*tab);
    }
  };
  callbacks.on_forward = [this]() {
    if (auto* tab = tabs_.GetActiveTab()) {
      navigation_.GoForward(*tab);
    }
  };
  callbacks.on_reload = [this]() {
    if (auto* tab = tabs_.GetActiveTab()) {
      navigation_.Reload(*tab);
    }
  };
  callbacks.on_stop = [this]() {
    if (auto* tab = tabs_.GetActiveTab()) {
      navigation_.Stop(*tab);
    }
  };
  callbacks.on_content_resized = [this](int width, int height) {
    if (const auto active_tab_id = tabs_.active_tab_id(); active_tab_id.has_value()) {
      engine_.ResizeTab(active_tab_id.value(), width, height);
    }
  };

  native_window_ = native_window_factory_(config_, std::move(callbacks));
}

void WindowController::OpenInitialTab() {
  const std::string startup_url =
      config_.startup_url.empty() ? settings_.Get("startup.url", "https://example.com")
                                  : config_.startup_url;
  CreateTab(startup_url);
}

browser::tabs::TabId WindowController::CreateTab(const std::string& input) {
  const browser::tabs::TabId id = tabs_.AddTab(input);
  if (shell_ready_) {
    native_window_->EnsureTabHost(id);
  }
  if (shell_ready_ && engine_ready_) {
    engine_.CreateTab(id, native_window_->GetTabContentHostHandle(id), input);
    native_window_->SetTabContentAttached(id, engine_.Name() == "cef");
    ActivateTab(id);
    NavigateActiveTab(input);
  } else {
    SyncTabsUi();
    SyncActiveTabUi();
  }
  return id;
}

void WindowController::OpenPrivateWindow() {
  if (private_window_launcher_ == nullptr) {
    return;
  }

  browser::app::AppConfig private_config = config_;
  private_config.private_mode = true;
  if (const auto* tab = tabs_.GetActiveTab(); tab != nullptr && !tab->url.empty()) {
    private_config.startup_url = tab->url;
  }
  private_window_launcher_(private_config);
}

void WindowController::AddBookmarkForActiveTab() {
  const auto* tab = tabs_.GetActiveTab();
  if (tab == nullptr) {
    return;
  }

  const std::string title = tab->title.empty() ? tab->url : tab->title;
  if (bookmarks_.Add(title, tab->url) && shell_ready_) {
    native_window_->SetBookmarks(bookmarks_.items());
  }
}

void WindowController::SaveStartupUrl(const std::string& input) {
  const std::string normalized = navigation_.NormalizeInput(input);
  settings_.Set("startup.url", normalized);
  settings_.Save();
  SyncSettingsUi();
}

void WindowController::ActivateTab(browser::tabs::TabId id) {
  if (!tabs_.ActivateTab(id)) {
    return;
  }

  if (shell_ready_) {
    native_window_->ActivateTabHost(id);
  }
  if (engine_ready_) {
    engine_.ShowTab(id);
  }
  SyncTabsUi();
  SyncActiveTabUi();
}

void WindowController::CloseTab(browser::tabs::TabId id) {
  const bool was_active = tabs_.active_tab_id().has_value() && tabs_.active_tab_id().value() == id;
  if (!tabs_.CloseTab(id)) {
    return;
  }

  if (engine_ready_) {
    engine_.CloseTab(id);
  }
  if (shell_ready_) {
    native_window_->RemoveTabHost(id);
  }
  SyncTabsUi();

  if (tabs_.tabs().empty()) {
    CreateTab("browser://newtab");
    return;
  }

  if (was_active && tabs_.active_tab_id().has_value()) {
    ActivateTab(tabs_.active_tab_id().value());
  } else {
    SyncActiveTabUi();
  }
}

void WindowController::NavigateActiveTab(const std::string& input) {
  auto* tab = tabs_.GetActiveTab();
  if (tab == nullptr) {
    return;
  }

  navigation_.Navigate(*tab, input);
  SyncTabsUi();
  SyncActiveTabUi();
}

void WindowController::SyncTabsUi() {
  native_window_->UpdateTabs(tabs_.tabs(), tabs_.active_tab_id());
}

void WindowController::SyncActiveTabUi() {
  const auto* tab = tabs_.GetActiveTab();
  if (tab == nullptr) {
    return;
  }

  native_window_->SetAddressText(tab->url);
  const std::string app_name =
      config_.branding.app_name + (profiles_.private_mode() ? " (Private)" : "");
  const std::string window_label =
      tab->title.empty() || tab->title == "New Tab" ? tab->url : tab->title;
  native_window_->SetTitle(app_name + " - " + window_label);
  native_window_->SetNavigationState(tab->can_go_back, tab->can_go_forward, tab->is_loading);
  native_window_->SetContentText("Engine: " + engine_.Name() + "\r\nURL: " + tab->url);
}

void WindowController::SyncSettingsUi() {
  SettingsViewModel model;
  model.engine_name = engine_.Name();
  model.profile_name = profiles_.ActiveProfileName();
  model.profile_path = profiles_.ActiveProfilePath().string();
  model.private_mode = profiles_.private_mode();
  model.startup_url = settings_.Get("startup.url", config_.startup_url.empty() ? "https://example.com"
                                                                               : config_.startup_url);
  native_window_->SetSettingsState(model);
}

int WindowController::Run() {
  if (settings_.Get("startup.url").empty()) {
    settings_.Set("startup.url", config_.startup_url.empty() ? "https://example.com" : config_.startup_url);
    settings_.Save();
  }

  if (!native_window_->InitializeShell()) {
    return 1;
  }
  shell_ready_ = true;
  SyncTabsUi();
  SyncActiveTabUi();
  SyncSettingsUi();
  native_window_->SetBookmarks(bookmarks_.items());
  native_window_->SetDownloadsRecords(downloads_.records());
  native_window_->SetHistoryEntries(history_.entries());

  if (!engine_.Initialize()) {
    native_window_->SetContentText(engine_.StatusText());
    return native_window_->Run();
  }
  engine_ready_ = true;

  for (const auto& tab : tabs_.tabs()) {
    native_window_->EnsureTabHost(tab.id);
    engine_.CreateTab(tab.id, native_window_->GetTabContentHostHandle(tab.id), tab.url);
    native_window_->SetTabContentAttached(tab.id, engine_.Name() == "cef");
  }

  if (tabs_.active_tab_id().has_value()) {
    ActivateTab(tabs_.active_tab_id().value());
  }
  native_window_->SetContentText(engine_.StatusText());

  const int exit_code = native_window_->Run();
  engine_.Shutdown();
  return exit_code;
}

}  // namespace browser::window
