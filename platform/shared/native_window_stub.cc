#include "browser/window/window_controller.h"

#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace {

class StubNativeWindow final : public browser::window::INativeWindow {
 public:
  explicit StubNativeWindow(std::string title) : title_(std::move(title)) {}

  bool InitializeShell() override { return true; }

  int Run() override { return 0; }

  void SetTitle(const std::string& title) override { title_ = title; }

  void SetAddressText(const std::string& url) override { address_ = url; }

  void SetContentText(const std::string& content) override { content_ = content; }

  void SetNavigationState(bool can_go_back, bool can_go_forward, bool is_loading) override {
    can_go_back_ = can_go_back;
    can_go_forward_ = can_go_forward;
    is_loading_ = is_loading;
  }

  void SetDownloadsRecords(
      const std::vector<browser::downloads::DownloadRecord>& records) override {
    downloads_ = records;
  }

  void SetHistoryEntries(
      const std::vector<browser::history::HistoryEntry>& entries) override {
    history_ = entries;
  }
  void SetBookmarks(const std::vector<browser::bookmarks::Bookmark>& items) override {
    bookmarks_ = items;
  }
  void SetSettingsState(const browser::window::SettingsViewModel& settings) override {
    settings_ = settings;
  }

  void SetTabContentAttached(browser::tabs::TabId, bool) override {}

  void UpdateTabs(const std::vector<browser::tabs::TabState>& tabs,
                  std::optional<browser::tabs::TabId> active_tab_id) override {
    tabs_ = tabs;
    active_tab_id_ = active_tab_id;
  }

  bool EnsureTabHost(browser::tabs::TabId) override { return true; }

  void RemoveTabHost(browser::tabs::TabId) override {}

  void ActivateTabHost(browser::tabs::TabId id) override { active_tab_id_ = id; }

  void* GetTabContentHostHandle(browser::tabs::TabId) const override { return nullptr; }

 private:
  std::string title_;
  std::string address_;
  std::string content_;
  std::vector<browser::tabs::TabState> tabs_;
  std::optional<browser::tabs::TabId> active_tab_id_;
  bool can_go_back_ = false;
  bool can_go_forward_ = false;
  bool is_loading_ = false;
  std::vector<browser::downloads::DownloadRecord> downloads_;
  std::vector<browser::history::HistoryEntry> history_;
  std::vector<browser::bookmarks::Bookmark> bookmarks_;
  browser::window::SettingsViewModel settings_;
};

}  // namespace

namespace browser::window {

std::unique_ptr<INativeWindow> CreateNativeWindow(const browser::app::AppConfig& config,
                                                  NativeWindowCallbacks callbacks) {
  (void)callbacks;
  return std::make_unique<StubNativeWindow>(config.branding.app_name);
}

}  // namespace browser::window
