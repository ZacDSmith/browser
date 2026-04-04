#pragma once

#include <memory>
#include <string>

#include "browser/app/app_config.h"
#include "browser/tabs/tab_types.h"

namespace platform::shared {

class IBrowserEngineObserver {
 public:
  virtual ~IBrowserEngineObserver() = default;

  virtual void OnTabAddressChanged(browser::tabs::TabId tab_id, const std::string& url) = 0;
  virtual void OnTabTitleChanged(browser::tabs::TabId tab_id, const std::string& title) = 0;
  virtual void OnTabLoadingStateChanged(browser::tabs::TabId tab_id, bool is_loading,
                                        bool can_go_back, bool can_go_forward) = 0;
  virtual void OnDownloadUpdated(browser::tabs::TabId tab_id, const std::string& url,
                                 const std::string& target_path, const std::string& status) = 0;
};

class IBrowserEngine {
 public:
  virtual ~IBrowserEngine() = default;

  virtual std::string Name() const = 0;
  virtual void SetObserver(IBrowserEngineObserver* observer) = 0;
  virtual bool Initialize() = 0;
  virtual bool CreateTab(browser::tabs::TabId tab_id, void* host_handle,
                         const std::string& initial_url) = 0;
  virtual void ShowTab(browser::tabs::TabId tab_id) = 0;
  virtual void CloseTab(browser::tabs::TabId tab_id) = 0;
  virtual void ResizeTab(browser::tabs::TabId tab_id, int width, int height) = 0;
  virtual void Navigate(browser::tabs::TabId tab_id, const std::string& url) = 0;
  virtual void Reload(browser::tabs::TabId tab_id) = 0;
  virtual void Stop(browser::tabs::TabId tab_id) = 0;
  virtual void GoBack(browser::tabs::TabId tab_id) = 0;
  virtual void GoForward(browser::tabs::TabId tab_id) = 0;
  virtual void Shutdown() = 0;
  virtual std::string StatusText() const = 0;
};

std::unique_ptr<IBrowserEngine> CreateBrowserEngine(const browser::app::AppConfig& config);

}  // namespace platform::shared
