#include "platform/shared/cef_browser_engine.h"

#if defined(BROWSER_ENABLE_CEF)

#include <windows.h>

#include <unordered_map>
#include <memory>
#include <string>
#include <utility>

#include "include/cef_app.h"
#include "include/cef_browser.h"
#include "include/cef_client.h"
#include "include/cef_command_line.h"
#include "include/cef_download_handler.h"
#include "include/cef_display_handler.h"
#include "include/cef_load_handler.h"
#include "include/cef_sandbox_win.h"
#include "browser/navigation/internal_pages.h"
#include "platform/shared/cef_bootstrap.h"

namespace platform::shared {

namespace {

std::wstring GetExecutableDirectory() {
  wchar_t module_path[MAX_PATH] = {};
  GetModuleFileNameW(nullptr, module_path, MAX_PATH);
  std::wstring path(module_path);
  const auto last_separator = path.find_last_of(L"\\/");
  return last_separator == std::wstring::npos ? L"." : path.substr(0, last_separator);
}

std::wstring GetCacheDirectory(bool private_mode) {
  return GetExecutableDirectory() + (private_mode ? L"\\cache\\private" : L"\\cache\\default");
}

class BrowserCefApp final : public CefApp, public CefBrowserProcessHandler {
 public:
  CefRefPtr<CefBrowserProcessHandler> GetBrowserProcessHandler() override { return this; }

  void OnContextInitialized() override {}

 private:
  IMPLEMENT_REFCOUNTING(BrowserCefApp);
};

class BrowserCefClient final : public CefClient,
                               public CefLifeSpanHandler,
                               public CefDisplayHandler,
                               public CefLoadHandler,
                               public CefDownloadHandler {
 public:
  BrowserCefClient(browser::tabs::TabId tab_id, IBrowserEngineObserver* observer)
      : tab_id_(tab_id), observer_(observer) {}

  CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler() override { return this; }
  CefRefPtr<CefDisplayHandler> GetDisplayHandler() override { return this; }
  CefRefPtr<CefLoadHandler> GetLoadHandler() override { return this; }
  CefRefPtr<CefDownloadHandler> GetDownloadHandler() override { return this; }

  void OnAfterCreated(CefRefPtr<CefBrowser> browser) override { browser_ = browser; }

  bool DoClose(CefRefPtr<CefBrowser> browser) override {
    if (browser_ != nullptr && browser->GetIdentifier() == browser_->GetIdentifier()) {
      browser_ = nullptr;
    }
    return false;
  }

  CefRefPtr<CefBrowser> browser() const { return browser_; }
  browser::tabs::TabId tab_id() const { return tab_id_; }

  void OnAddressChange(CefRefPtr<CefBrowser>, CefRefPtr<CefFrame> frame,
                       const CefString& url) override {
    if (observer_ != nullptr && frame->IsMain()) {
      const std::string resolved_url = url.ToString();
      observer_->OnTabAddressChanged(
          tab_id_, resolved_url == browser::navigation::GetNewTabDataUrl()
                       ? browser::navigation::kNewTabUrl
                       : resolved_url);
    }
  }

  void OnTitleChange(CefRefPtr<CefBrowser>, const CefString& title) override {
    if (observer_ != nullptr) {
      observer_->OnTabTitleChanged(tab_id_, title.ToString());
    }
  }

  void OnLoadingStateChange(CefRefPtr<CefBrowser>, bool is_loading, bool can_go_back,
                            bool can_go_forward) override {
    if (observer_ != nullptr) {
      observer_->OnTabLoadingStateChanged(tab_id_, is_loading, can_go_back, can_go_forward);
    }
  }

  bool OnBeforeDownload(CefRefPtr<CefBrowser>, CefRefPtr<CefDownloadItem> item,
                        const CefString& suggested_name,
                        CefRefPtr<CefBeforeDownloadCallback> callback) override {
    const std::string target_path = suggested_name.ToString();
    if (observer_ != nullptr) {
      observer_->OnDownloadUpdated(tab_id_, item->GetURL().ToString(), target_path, "started");
    }
    if (callback != nullptr) {
      callback->Continue(target_path, true);
      return true;
    }
    return false;
  }

  void OnDownloadUpdated(CefRefPtr<CefBrowser>, CefRefPtr<CefDownloadItem> item,
                         CefRefPtr<CefDownloadItemCallback>) override {
    if (observer_ == nullptr) {
      return;
    }

    std::string status = "in_progress";
    if (item->IsComplete()) {
      status = "completed";
    } else if (item->IsCanceled() || item->IsInterrupted()) {
      status = "failed";
    }

    observer_->OnDownloadUpdated(tab_id_, item->GetURL().ToString(),
                                 item->GetFullPath().ToString(), status);
  }

 private:
  browser::tabs::TabId tab_id_ = 0;
  IBrowserEngineObserver* observer_ = nullptr;
  CefRefPtr<CefBrowser> browser_;

  IMPLEMENT_REFCOUNTING(BrowserCefClient);
};

class CefBrowserEngine final : public IBrowserEngine {
 public:
  explicit CefBrowserEngine(browser::app::AppConfig config) : config_(std::move(config)) {}

  std::string Name() const override { return "cef"; }

  void SetObserver(IBrowserEngineObserver* observer) override { observer_ = observer; }

  bool Initialize() override {
    CefBootstrap bootstrap({config_.enable_cef ? "third_party/cef" : "", config_.enable_cef});
    if (!bootstrap.IsAvailable()) {
      status_text_ = bootstrap.StatusMessage();
      return false;
    }

    CefMainArgs main_args(GetModuleHandleW(nullptr));
    app_ = new BrowserCefApp();

    const int execute_code = CefExecuteProcess(main_args, app_, nullptr);
    if (execute_code >= 0) {
      status_text_ = "CEF subprocess execution returned code " + std::to_string(execute_code);
      return false;
    }

    CefSettings settings;
    settings.no_sandbox = true;
    settings.multi_threaded_message_loop = true;

    const std::wstring exe_dir = GetExecutableDirectory();
    const std::wstring subprocess_path = exe_dir + L"\\browser_subprocess.exe";
    CefString(&settings.browser_subprocess_path).FromWString(subprocess_path);
    CefString(&settings.resources_dir_path).FromWString(exe_dir);
    CefString(&settings.locales_dir_path).FromWString(exe_dir + L"\\locales");
    CefString(&settings.root_cache_path).FromWString(GetCacheDirectory(config_.private_mode));
    CefString(&settings.cache_path).FromWString(GetCacheDirectory(config_.private_mode));
    CefString(&settings.log_file).FromWString(exe_dir + L"\\browser_cef.log");

    initialized_ = CefInitialize(main_args, settings, app_, nullptr);
    status_text_ = initialized_ ? "CEF initialized.\r\nReady to host Chromium content."
                                : "CEF initialization failed.";
    return initialized_;
  }

  bool CreateTab(browser::tabs::TabId tab_id, void* host_handle,
                 const std::string& initial_url) override {
    if (!initialized_ || host_handle == nullptr) {
      status_text_ = "CEF host attach skipped.";
      return false;
    }

    HWND hwnd = static_cast<HWND>(host_handle);
    RECT bounds = {};
    GetClientRect(hwnd, &bounds);
    CefRect cef_bounds(bounds.left, bounds.top, bounds.right - bounds.left,
                       bounds.bottom - bounds.top);

    CefWindowInfo window_info;
    window_info.SetAsChild(hwnd, cef_bounds);

    auto client = new BrowserCefClient(tab_id, observer_);
    CefBrowserSettings browser_settings;
    const bool created =
        CefBrowserHost::CreateBrowser(window_info, client,
                                      browser::navigation::ResolveEngineUrl(initial_url),
                                      browser_settings, nullptr, nullptr);

    if (created) {
      tabs_[tab_id] = BrowserTab{hwnd, client};
      active_tab_id_ = tab_id;
    }

    status_text_ = created ? "CEF browser attached.\r\nURL: " + initial_url
                           : "CEF browser creation failed.";
    return created;
  }

  void ShowTab(browser::tabs::TabId tab_id) override {
    active_tab_id_ = tab_id;
    for (auto& [id, tab] : tabs_) {
      if (tab.client == nullptr || tab.client->browser() == nullptr) {
        continue;
      }
      HWND browser_window = tab.client->browser()->GetHost()->GetWindowHandle();
      if (browser_window != nullptr) {
        if (id == tab_id) {
          ShowWindow(browser_window, SW_SHOW);
          RECT bounds = {};
          GetClientRect(tab.host, &bounds);
          MoveWindow(browser_window, 0, 0, bounds.right - bounds.left, bounds.bottom - bounds.top,
                     TRUE);
          SetWindowPos(browser_window, HWND_TOP, 0, 0, 0, 0,
                       SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
          tab.client->browser()->GetHost()->WasResized();
        } else {
          ShowWindow(browser_window, SW_HIDE);
        }
      }
    }
  }

  void CloseTab(browser::tabs::TabId tab_id) override {
    const auto it = tabs_.find(tab_id);
    if (it == tabs_.end()) {
      return;
    }

    if (it->second.client != nullptr && it->second.client->browser() != nullptr) {
      it->second.client->browser()->GetHost()->CloseBrowser(true);
    }
    tabs_.erase(it);
  }

  void ResizeTab(browser::tabs::TabId tab_id, int width, int height) override {
    const auto it = tabs_.find(tab_id);
    if (it == tabs_.end() || it->second.client == nullptr || it->second.client->browser() == nullptr) {
      return;
    }

    HWND browser_window = it->second.client->browser()->GetHost()->GetWindowHandle();
    if (browser_window != nullptr) {
      MoveWindow(browser_window, 0, 0, width, height, TRUE);
    }
    it->second.client->browser()->GetHost()->WasResized();
  }

  void Navigate(browser::tabs::TabId, const std::string& url) override {
    const auto it = tabs_.find(active_tab_id_);
    if (it != tabs_.end() && it->second.client != nullptr && it->second.client->browser() != nullptr) {
      it->second.client->browser()->GetMainFrame()->LoadURL(
          browser::navigation::ResolveEngineUrl(url));
      status_text_ = "CEF browser attached.\r\nURL: " + url;
    }
  }

  void Reload(browser::tabs::TabId tab_id) override {
    const auto it = tabs_.find(tab_id);
    if (it != tabs_.end() && it->second.client != nullptr && it->second.client->browser() != nullptr) {
      it->second.client->browser()->Reload();
    }
  }

  void Stop(browser::tabs::TabId tab_id) override {
    const auto it = tabs_.find(tab_id);
    if (it != tabs_.end() && it->second.client != nullptr && it->second.client->browser() != nullptr) {
      it->second.client->browser()->StopLoad();
    }
  }

  void GoBack(browser::tabs::TabId tab_id) override {
    const auto it = tabs_.find(tab_id);
    if (it != tabs_.end() && it->second.client != nullptr && it->second.client->browser() != nullptr &&
        it->second.client->browser()->CanGoBack()) {
      it->second.client->browser()->GoBack();
    }
  }

  void GoForward(browser::tabs::TabId tab_id) override {
    const auto it = tabs_.find(tab_id);
    if (it != tabs_.end() && it->second.client != nullptr && it->second.client->browser() != nullptr &&
        it->second.client->browser()->CanGoForward()) {
      it->second.client->browser()->GoForward();
    }
  }

  void Shutdown() override {
    for (auto& [id, tab] : tabs_) {
      (void)id;
      if (tab.client != nullptr && tab.client->browser() != nullptr) {
        tab.client->browser()->GetHost()->CloseBrowser(true);
      }
    }
    tabs_.clear();

    if (initialized_) {
      CefShutdown();
      initialized_ = false;
    }
  }

  std::string StatusText() const override { return status_text_; }

 private:
  struct BrowserTab {
    HWND host = nullptr;
    CefRefPtr<BrowserCefClient> client;
  };

  browser::app::AppConfig config_;
  bool initialized_ = false;
  std::string status_text_ = "CEF engine idle.";
  browser::tabs::TabId active_tab_id_ = 0;
  IBrowserEngineObserver* observer_ = nullptr;
  CefRefPtr<BrowserCefApp> app_;
  std::unordered_map<browser::tabs::TabId, BrowserTab> tabs_;
};

}  // namespace

std::unique_ptr<IBrowserEngine> CreateCefBrowserEngine(const browser::app::AppConfig& config) {
  return std::make_unique<CefBrowserEngine>(config);
}

}  // namespace platform::shared

#else

namespace platform::shared {

std::unique_ptr<IBrowserEngine> CreateCefBrowserEngine(const browser::app::AppConfig& config) {
  return CreateBrowserEngine(config);
}

}  // namespace platform::shared

#endif
