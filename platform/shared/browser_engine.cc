#include "platform/shared/browser_engine.h"

#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "browser/navigation/internal_pages.h"
#include "platform/shared/cef_bootstrap.h"
#if defined(BROWSER_ENABLE_CEF)
#include "platform/shared/cef_browser_engine.h"
#endif

namespace platform::shared {

class MockBrowserEngine final : public IBrowserEngine {
 public:
  std::string Name() const override { return "mock"; }

  void SetObserver(IBrowserEngineObserver* observer) override { observer_ = observer; }

  bool Initialize() override {
    status_text_ = "Mock engine ready.\r\nCEF SDK not loaded.";
    return true;
  }

  bool CreateTab(browser::tabs::TabId tab_id, void* host_handle, const std::string& initial_url) override {
    tab_hosts_[tab_id] = host_handle;
    active_tab_id_ = tab_id;
    status_text_ = "Mock engine attached.\r\nURL: " + initial_url;
    if (observer_ != nullptr) {
      observer_->OnTabAddressChanged(tab_id, initial_url);
      observer_->OnTabTitleChanged(
          tab_id, browser::navigation::IsNewTabUrl(initial_url) ? "New Tab" : initial_url);
      observer_->OnTabLoadingStateChanged(tab_id, false, false, false);
    }
    return true;
  }

  void ShowTab(browser::tabs::TabId tab_id) override { active_tab_id_ = tab_id; }

  void CloseTab(browser::tabs::TabId tab_id) override {
    tab_hosts_.erase(tab_id);
    if (active_tab_id_ == tab_id) {
      active_tab_id_ = 0;
    }
  }

  void ResizeTab(browser::tabs::TabId tab_id, int width, int height) override {
    (void)tab_id;
    (void)width;
    (void)height;
  }

  void Navigate(browser::tabs::TabId tab_id, const std::string& url) override {
    last_events_.push_back(Format(tab_id, "navigate", url));
    status_text_ = "Mock engine attached.\r\nURL: " + url;
    if (observer_ != nullptr) {
      observer_->OnTabAddressChanged(tab_id, url);
      observer_->OnTabTitleChanged(tab_id, browser::navigation::IsNewTabUrl(url) ? "New Tab" : url);
      observer_->OnTabLoadingStateChanged(tab_id, false, true, false);
    }
  }

  void Reload(browser::tabs::TabId tab_id) override { last_events_.push_back(Format(tab_id, "reload")); }

  void Stop(browser::tabs::TabId tab_id) override { last_events_.push_back(Format(tab_id, "stop")); }

  void GoBack(browser::tabs::TabId tab_id) override { last_events_.push_back(Format(tab_id, "back")); }

  void GoForward(browser::tabs::TabId tab_id) override {
    last_events_.push_back(Format(tab_id, "forward"));
  }

  void Shutdown() override { host_handle_ = nullptr; }

  std::string StatusText() const override { return status_text_; }

 private:
  static std::string Format(browser::tabs::TabId tab_id, const std::string& command,
                            const std::string& value = "") {
    std::ostringstream stream;
    stream << "tab=" << tab_id << " command=" << command;
    if (!value.empty()) {
      stream << " value=" << value;
    }
    return stream.str();
  }

  std::vector<std::string> last_events_;
  std::unordered_map<browser::tabs::TabId, void*> tab_hosts_;
  browser::tabs::TabId active_tab_id_ = 0;
  void* host_handle_ = nullptr;
  std::string status_text_ = "Mock engine idle.";
  IBrowserEngineObserver* observer_ = nullptr;
};

std::unique_ptr<IBrowserEngine> CreateBrowserEngine(const browser::app::AppConfig& config) {
  const CefBootstrap bootstrap({config.enable_cef ? "third_party/cef" : "", config.enable_cef});

#if defined(BROWSER_ENABLE_CEF)
  if (config.enable_cef && bootstrap.IsAvailable()) {
    return CreateCefBrowserEngine(config);
  }
#endif

  return std::make_unique<MockBrowserEngine>();
}

}  // namespace platform::shared
