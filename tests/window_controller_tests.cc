#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "browser/app/app_config.h"
#include "browser/profiles/profile_manager.h"
#include "browser/settings/settings_store.h"
#include "browser/window/native_window.h"
#include "browser/window/window_controller.h"
#include "platform/shared/browser_engine.h"

namespace {

class FakeEngine final : public platform::shared::IBrowserEngine {
 public:
  struct CreateTabCall {
    browser::tabs::TabId id;
    void* host_handle;
    std::string initial_url;
  };

  struct NavigateCall {
    browser::tabs::TabId id;
    std::string url;
  };

  std::string Name() const override { return "fake"; }
  void SetObserver(platform::shared::IBrowserEngineObserver* observer) override { observer_ = observer; }
  bool Initialize() override {
    initialized = true;
    return true;
  }
  bool CreateTab(browser::tabs::TabId tab_id, void* host_handle, const std::string& initial_url) override {
    create_calls.push_back({tab_id, host_handle, initial_url});
    return true;
  }
  void ShowTab(browser::tabs::TabId tab_id) override { shown_tabs.push_back(tab_id); }
  void CloseTab(browser::tabs::TabId tab_id) override { closed_tabs.push_back(tab_id); }
  void ResizeTab(browser::tabs::TabId tab_id, int width, int height) override {
    resize_calls.push_back({tab_id, width, height});
  }
  void Navigate(browser::tabs::TabId tab_id, const std::string& url) override {
    navigate_calls.push_back({tab_id, url});
  }
  void Reload(browser::tabs::TabId tab_id) override { reload_tabs.push_back(tab_id); }
  void Stop(browser::tabs::TabId tab_id) override { stop_tabs.push_back(tab_id); }
  void GoBack(browser::tabs::TabId tab_id) override { back_tabs.push_back(tab_id); }
  void GoForward(browser::tabs::TabId tab_id) override { forward_tabs.push_back(tab_id); }
  void Shutdown() override { shutdown_called = true; }
  std::string StatusText() const override { return "fake engine ready"; }

  platform::shared::IBrowserEngineObserver* observer() const { return observer_; }

  bool initialized = false;
  bool shutdown_called = false;
  std::vector<CreateTabCall> create_calls;
  std::vector<browser::tabs::TabId> shown_tabs;
  std::vector<browser::tabs::TabId> closed_tabs;
  struct ResizeCall {
    browser::tabs::TabId id;
    int width;
    int height;
  };
  std::vector<ResizeCall> resize_calls;
  std::vector<NavigateCall> navigate_calls;
  std::vector<browser::tabs::TabId> reload_tabs;
  std::vector<browser::tabs::TabId> stop_tabs;
  std::vector<browser::tabs::TabId> back_tabs;
  std::vector<browser::tabs::TabId> forward_tabs;

 private:
  platform::shared::IBrowserEngineObserver* observer_ = nullptr;
};

class FakeNativeWindow final : public browser::window::INativeWindow {
 public:
  explicit FakeNativeWindow(browser::window::NativeWindowCallbacks callbacks)
      : callbacks_(std::move(callbacks)) {}

  bool InitializeShell() override {
    initialize_called = true;
    return true;
  }

  int Run() override {
    run_called = true;
    return exit_code;
  }

  void SetTitle(const std::string& title) override { last_title = title; }
  void SetAddressText(const std::string& url) override { last_address = url; }
  void SetContentText(const std::string& content) override { last_content = content; }
  void SetNavigationState(bool can_go_back, bool can_go_forward, bool is_loading) override {
    nav_state = {can_go_back, can_go_forward, is_loading};
  }
  void SetDownloadsRecords(
      const std::vector<browser::downloads::DownloadRecord>& records) override {
    download_records = records;
  }
  void SetHistoryEntries(const std::vector<browser::history::HistoryEntry>& entries) override {
    history_entries = entries;
  }
  void SetBookmarks(const std::vector<browser::bookmarks::Bookmark>& items) override {
    bookmarks = items;
  }
  void SetSettingsState(const browser::window::SettingsViewModel& settings) override {
    settings_state = settings;
  }
  void SetTabContentAttached(browser::tabs::TabId id, bool attached) override {
    attached_tabs[id] = attached;
  }
  void UpdateTabs(const std::vector<browser::tabs::TabState>& tabs,
                  std::optional<browser::tabs::TabId> active_tab_id) override {
    tabs_snapshot = tabs;
    active_tab_id_snapshot = active_tab_id;
  }
  bool EnsureTabHost(browser::tabs::TabId id) override {
    hosts[id] = reinterpret_cast<void*>(static_cast<uintptr_t>(id));
    ensured_tabs.push_back(id);
    return true;
  }
  void RemoveTabHost(browser::tabs::TabId id) override {
    hosts.erase(id);
    removed_tabs.push_back(id);
  }
  void ActivateTabHost(browser::tabs::TabId id) override { activated_tabs.push_back(id); }
  void* GetTabContentHostHandle(browser::tabs::TabId id) const override {
    const auto it = hosts.find(id);
    return it == hosts.end() ? nullptr : it->second;
  }

  void ClickNewTab() const { callbacks_.on_new_tab(); }
  void ClickTab(browser::tabs::TabId id) const { callbacks_.on_select_tab(id); }
  void ClickClose(browser::tabs::TabId id) const { callbacks_.on_close_tab(id); }
  void SubmitAddress(const std::string& input) const { callbacks_.on_navigate(input); }
  void ClickBack() const { callbacks_.on_back(); }
  void ClickForward() const { callbacks_.on_forward(); }
  void ClickReload() const { callbacks_.on_reload(); }
  void ClickStop() const { callbacks_.on_stop(); }
  void ClickAddBookmark() const { callbacks_.on_add_bookmark(); }
  void ClickOpenPrivateWindow() const { callbacks_.on_open_private_window(); }
  void SaveStartupUrl(const std::string& input) const { callbacks_.on_save_startup_url(input); }
  void ResizeContent(int width, int height) const { callbacks_.on_content_resized(width, height); }

  struct NavState {
    bool can_go_back = false;
    bool can_go_forward = false;
    bool is_loading = false;
  };

  bool initialize_called = false;
  bool run_called = false;
  int exit_code = 0;
  std::string last_title;
  std::string last_address;
  std::string last_content;
  NavState nav_state;
  std::vector<browser::tabs::TabState> tabs_snapshot;
  std::optional<browser::tabs::TabId> active_tab_id_snapshot;
  std::vector<browser::tabs::TabId> ensured_tabs;
  std::vector<browser::tabs::TabId> removed_tabs;
  std::vector<browser::tabs::TabId> activated_tabs;
  std::unordered_map<browser::tabs::TabId, bool> attached_tabs;
  std::unordered_map<browser::tabs::TabId, void*> hosts;
  std::vector<browser::downloads::DownloadRecord> download_records;
  std::vector<browser::history::HistoryEntry> history_entries;
  std::vector<browser::bookmarks::Bookmark> bookmarks;
  browser::window::SettingsViewModel settings_state;

 private:
  browser::window::NativeWindowCallbacks callbacks_;
};

struct TestContext {
  std::filesystem::path root;
  browser::app::AppConfig config;
  std::unique_ptr<browser::settings::SettingsStore> settings;
  std::unique_ptr<browser::profiles::ProfileManager> profiles;
  std::unique_ptr<FakeEngine> engine;
  FakeNativeWindow* native_window = nullptr;
  std::vector<browser::app::AppConfig> launched_private_configs;
};

TestContext MakeContext() {
  TestContext context;
  context.root = std::filesystem::temp_directory_path() / "browser_window_controller_tests";
  std::filesystem::remove_all(context.root);
  std::filesystem::create_directories(context.root);

  context.config = browser::app::MakeDefaultConfig();
  context.config.data_root = context.root;
  context.config.startup_url = "https://example.com";
  context.settings = std::make_unique<browser::settings::SettingsStore>(context.root / "settings.txt", false);
  context.profiles = std::make_unique<browser::profiles::ProfileManager>(context.root, false);
  context.engine = std::make_unique<FakeEngine>();
  return context;
}

void Expect(bool condition, const std::string& message) {
  if (!condition) {
    throw std::runtime_error(message);
  }
}

}  // namespace

void RegisterWindowControllerTests() {
  auto context = MakeContext();

  browser::window::WindowController controller(
      context.config, *context.settings, *context.profiles, *context.engine,
      [&window = context.native_window](const browser::app::AppConfig&,
                                        browser::window::NativeWindowCallbacks callbacks) {
        auto instance = std::make_unique<FakeNativeWindow>(std::move(callbacks));
        window = instance.get();
        return instance;
      },
      [&launched = context.launched_private_configs](const browser::app::AppConfig& config) {
        launched.push_back(config);
        return true;
      });

  const int run_result = controller.Run();
  Expect(run_result == 0, "expected controller run to succeed");
  Expect(context.native_window != nullptr, "expected fake native window");
  Expect(context.native_window->initialize_called, "expected shell initialization");
  Expect(context.native_window->run_called, "expected shell run");
  Expect(context.engine->initialized, "expected engine initialization");
  Expect(context.engine->shutdown_called, "expected engine shutdown");
  Expect(context.engine->create_calls.size() == 1, "expected startup tab creation");
  Expect(context.engine->create_calls.front().id == 1, "expected first tab id");
  Expect(context.native_window->tabs_snapshot.size() == 1, "expected one visible tab after startup");
  Expect(context.native_window->active_tab_id_snapshot == 1, "expected first tab active");
  Expect(context.native_window->last_address == "https://example.com", "expected startup address");
  Expect(context.native_window->settings_state.startup_url == "https://example.com",
         "expected startup url in settings state");
  Expect(context.native_window->settings_state.profile_name == "default",
         "expected default profile name");

  context.native_window->ClickNewTab();
  Expect(context.engine->create_calls.size() == 2, "expected second tab creation");
  Expect(context.engine->create_calls.back().initial_url == "browser://newtab",
         "expected new tab page url");
  Expect(context.native_window->tabs_snapshot.size() == 2, "expected two tabs after adding one");
  Expect(context.native_window->active_tab_id_snapshot == 2, "expected new tab active");

  context.native_window->SubmitAddress("openai");
  Expect(!context.engine->navigate_calls.empty(), "expected navigation call");
  Expect(context.engine->navigate_calls.back().id == 2, "expected navigation on active tab");
  Expect(context.engine->navigate_calls.back().url.find("https://www.google.com/search?q=openai") == 0,
         "expected normalized search navigation");

  context.native_window->ClickTab(1);
  Expect(context.engine->shown_tabs.back() == 1, "expected tab activation to show first tab");
  Expect(context.native_window->active_tab_id_snapshot == 1, "expected first tab active after switch");

  context.engine->observer()->OnTabTitleChanged(1, "Example Domain");
  context.engine->observer()->OnTabLoadingStateChanged(1, true, true, false);
  Expect(context.native_window->last_title.find("Example Domain") != std::string::npos,
         "expected window title to reflect active tab title");
  Expect(context.native_window->nav_state.can_go_back, "expected back navigation enabled");
  Expect(!context.native_window->nav_state.can_go_forward, "expected forward navigation disabled");
  Expect(context.native_window->nav_state.is_loading, "expected loading state enabled");

  context.native_window->ClickBack();
  context.native_window->ClickForward();
  context.native_window->ClickReload();
  context.native_window->ClickStop();
  context.native_window->ResizeContent(800, 600);
  Expect(context.engine->back_tabs.back() == 1, "expected back on active tab");
  Expect(context.engine->forward_tabs.back() == 1, "expected forward on active tab");
  Expect(context.engine->reload_tabs.back() == 1, "expected reload on active tab");
  Expect(context.engine->stop_tabs.back() == 1, "expected stop on active tab");
  Expect(!context.engine->resize_calls.empty() && context.engine->resize_calls.back().id == 1,
         "expected resize on active tab");

  context.engine->observer()->OnTabLoadingStateChanged(1, false, true, false);
  context.engine->observer()->OnTabLoadingStateChanged(1, false, true, false);
  context.engine->observer()->OnDownloadUpdated(1, "https://example.com/file.zip", "file.zip",
                                                "started");
  context.engine->observer()->OnDownloadUpdated(1, "https://example.com/file.zip", "file.zip",
                                                "completed");
  Expect(context.native_window->download_records.size() == 1, "expected one visible download record");
  Expect(context.native_window->download_records.front().status == "completed",
         "expected latest download status in UI");
  Expect(context.native_window->history_entries.size() == 1, "expected one visible history entry");
  Expect(context.native_window->history_entries.front().url == "https://example.com",
         "expected history entry url");

  context.native_window->ClickAddBookmark();
  context.native_window->ClickAddBookmark();
  Expect(context.native_window->bookmarks.size() == 1, "expected one visible bookmark");
  Expect(context.native_window->bookmarks.front().url == "https://example.com",
         "expected bookmarked active tab url");

  context.native_window->SaveStartupUrl("openai.com");
  Expect(context.native_window->settings_state.startup_url == "https://openai.com",
         "expected normalized saved startup url");
  browser::settings::SettingsStore reloaded(context.root / "settings.txt", false);
  Expect(reloaded.Load(), "expected saved settings reload");
  Expect(reloaded.Get("startup.url") == "https://openai.com",
         "expected persisted startup url");

  context.native_window->ClickOpenPrivateWindow();
  Expect(context.launched_private_configs.size() == 1, "expected private window launch request");
  Expect(context.launched_private_configs.front().private_mode, "expected launched private mode");
  Expect(context.launched_private_configs.front().enable_cef == context.config.enable_cef,
         "expected cef flag preserved");
  Expect(context.launched_private_configs.front().startup_url == "https://example.com",
         "expected active tab url used for private launch");

  context.native_window->ClickClose(2);
  Expect(context.engine->closed_tabs.back() == 2, "expected close of inactive tab");
  Expect(context.native_window->tabs_snapshot.size() == 1, "expected one tab after closing second");
  Expect(context.native_window->removed_tabs.back() == 2, "expected second tab host removal");

  context.native_window->ClickClose(1);
  Expect(context.engine->closed_tabs.back() == 1, "expected close of active tab");
  Expect(context.engine->create_calls.size() == 3, "expected replacement tab after closing last tab");
  Expect(context.engine->create_calls.back().id == 3, "expected replacement tab id");
  Expect(context.native_window->tabs_snapshot.size() == 1, "expected one replacement tab");
  Expect(context.native_window->active_tab_id_snapshot == 3, "expected replacement tab active");
  Expect(context.native_window->last_address == "browser://newtab", "expected replacement tab address");

  std::filesystem::remove_all(context.root);
}
