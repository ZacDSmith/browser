#pragma once

#include <windows.h>

#include <optional>
#include <unordered_map>
#include <vector>

#include "browser/tabs/tab_types.h"
#include "browser/window/native_window.h"

namespace platform::windows {

class NativeWindow final : public browser::window::INativeWindow {
 public:
  NativeWindow(const std::string& app_name, browser::window::NativeWindowCallbacks callbacks);

  bool InitializeShell() override;
  int Run() override;
  void SetTitle(const std::string& title) override;
  void SetAddressText(const std::string& url) override;
  void SetContentText(const std::string& content) override;
  void SetNavigationState(bool can_go_back, bool can_go_forward, bool is_loading) override;
  void SetTabContentAttached(browser::tabs::TabId id, bool attached) override;
  void UpdateTabs(const std::vector<browser::tabs::TabState>& tabs,
                  std::optional<browser::tabs::TabId> active_tab_id) override;
  bool EnsureTabHost(browser::tabs::TabId id) override;
  void RemoveTabHost(browser::tabs::TabId id) override;
  void ActivateTabHost(browser::tabs::TabId id) override;
  void* GetTabContentHostHandle(browser::tabs::TabId id) const override;

 private:
  struct TabChrome {
    browser::tabs::TabId id = 0;
    HWND button = nullptr;
    HWND close_button = nullptr;
    HWND host = nullptr;
    HWND placeholder = nullptr;
    bool content_attached = false;
  };

  static constexpr int kTabBaseId = 2000;
  static constexpr int kTabCloseBaseId = 4000;

  bool CreateMainWindow();
  void CreateChildControls();
  void RebuildTabControls();
  void DestroyTabControls();
  void ResizeChildControls(int width, int height);
  void SyncWindowText() const;
  void SubmitAddressBar();
  TabChrome* FindTabChrome(browser::tabs::TabId id);
  const TabChrome* FindTabChrome(browser::tabs::TabId id) const;
  LRESULT HandleMessage(UINT message, WPARAM w_param, LPARAM l_param);
  static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM w_param, LPARAM l_param);

  std::string app_name_;
  std::string title_;
  std::string address_text_;
  std::string content_text_;
  bool can_go_back_ = false;
  bool can_go_forward_ = false;
  bool is_loading_ = false;
  std::vector<browser::tabs::TabState> tabs_;
  std::optional<browser::tabs::TabId> active_tab_id_;
  browser::window::NativeWindowCallbacks callbacks_;
  HINSTANCE instance_ = nullptr;
  HWND window_ = nullptr;
  HWND tab_strip_ = nullptr;
  HWND back_button_ = nullptr;
  HWND forward_button_ = nullptr;
  HWND reload_button_ = nullptr;
  HWND stop_button_ = nullptr;
  HWND new_tab_button_ = nullptr;
  HWND go_button_ = nullptr;
  HWND address_edit_ = nullptr;
  HWND content_area_ = nullptr;
  std::vector<TabChrome> tab_chrome_;
};

}  // namespace platform::windows
