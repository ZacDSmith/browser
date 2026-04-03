#include "browser/window/window_controller.h"

#include "browser/profiles/profile_manager.h"
#include "browser/settings/settings_store.h"
#include "platform/shared/browser_engine.h"

namespace browser::window {

WindowController::WindowController(const browser::app::AppConfig& config,
                                   browser::settings::SettingsStore& settings,
                                   browser::profiles::ProfileManager& profiles,
                                   platform::shared::IBrowserEngine& engine)
    : config_(config),
      settings_(settings),
      profiles_(profiles),
      engine_(engine),
      tabs_(profiles.private_mode()),
      navigation_(engine),
      downloads_(profiles.private_mode()),
      history_(profiles.private_mode()) {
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
  }
  if (tabs_.active_tab_id().has_value() && tabs_.active_tab_id().value() == tab_id) {
    SyncActiveTabUi();
  }
}

void WindowController::BindCallbacks() {
  NativeWindowCallbacks callbacks;
  callbacks.on_new_tab = [this]() { CreateTab("browser://newtab"); };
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

  native_window_ = CreateNativeWindow(config_, std::move(callbacks));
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
  history_.RecordVisit(tab->url, tab->title);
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
  const std::string window_label =
      tab->title.empty() || tab->title == "New Tab" ? tab->url : tab->title;
  native_window_->SetTitle(config_.branding.app_name + " - " + window_label);
  native_window_->SetNavigationState(tab->can_go_back, tab->can_go_forward, tab->is_loading);
  native_window_->SetContentText("Engine: " + engine_.Name() + "\r\nURL: " + tab->url);
}

int WindowController::Run() {
  settings_.Set("startup.url", "https://example.com");
  settings_.Save();

  if (!native_window_->InitializeShell()) {
    return 1;
  }
  shell_ready_ = true;
  SyncTabsUi();
  SyncActiveTabUi();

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
