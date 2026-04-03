#pragma once

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "browser/tabs/tab_types.h"

namespace browser::window {

struct NativeWindowCallbacks {
  std::function<void()> on_back;
  std::function<void()> on_forward;
  std::function<void()> on_reload;
  std::function<void()> on_stop;
  std::function<void()> on_new_tab;
  std::function<void(const std::string&)> on_navigate;
  std::function<void(browser::tabs::TabId)> on_select_tab;
  std::function<void(browser::tabs::TabId)> on_close_tab;
  std::function<void(int width, int height)> on_content_resized;
};

class INativeWindow {
 public:
  virtual ~INativeWindow() = default;

  virtual bool InitializeShell() = 0;
  virtual int Run() = 0;
  virtual void SetTitle(const std::string& title) = 0;
  virtual void SetAddressText(const std::string& url) = 0;
  virtual void SetContentText(const std::string& content) = 0;
  virtual void SetNavigationState(bool can_go_back, bool can_go_forward, bool is_loading) = 0;
  virtual void SetTabContentAttached(browser::tabs::TabId id, bool attached) = 0;
  virtual void UpdateTabs(const std::vector<browser::tabs::TabState>& tabs,
                          std::optional<browser::tabs::TabId> active_tab_id) = 0;
  virtual bool EnsureTabHost(browser::tabs::TabId id) = 0;
  virtual void RemoveTabHost(browser::tabs::TabId id) = 0;
  virtual void ActivateTabHost(browser::tabs::TabId id) = 0;
  virtual void* GetTabContentHostHandle(browser::tabs::TabId id) const = 0;
};

}  // namespace browser::window
