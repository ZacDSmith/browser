#include "platform/windows/native_window.h"

#include <commctrl.h>

#include <algorithm>
#include <string>
#include <utility>

#include "browser/app/app_config.h"
#include "browser/window/window_controller.h"

namespace {

constexpr wchar_t kWindowClassName[] = L"BrowserShellMainWindow";
constexpr wchar_t kTabStripClassName[] = L"STATIC";
constexpr wchar_t kHostClassName[] = L"STATIC";
constexpr int kMaxTrackedTabs = 1000;
constexpr int kTabButtonWidth = 112;
constexpr int kTabCloseWidth = 24;
constexpr int kTabSlotWidth = 142;

enum ControlId : int {
  kBackButton = 1001,
  kForwardButton = 1002,
  kReloadButton = 1003,
  kStopButton = 1004,
  kNewTabButton = 1005,
  kAddressEdit = 1006,
  kGoButton = 1007,
  kDownloadsButton = 1008,
  kHistoryButton = 1009,
  kBookmarkButton = 1010,
  kBookmarksButton = 1011,
  kSettingsButton = 1012,
  kSettingsSaveButton = 1013,
  kPrivateButton = 1014,
};

std::wstring ToWide(const std::string& input) {
  return std::wstring(input.begin(), input.end());
}

std::string ToNarrow(const std::wstring& input) {
  if (input.empty()) {
    return {};
  }

  const int size = WideCharToMultiByte(CP_UTF8, 0, input.c_str(), static_cast<int>(input.size()),
                                       nullptr, 0, nullptr, nullptr);
  std::string output(static_cast<size_t>(size), '\0');
  WideCharToMultiByte(CP_UTF8, 0, input.c_str(), static_cast<int>(input.size()), output.data(),
                      size, nullptr, nullptr);
  return output;
}

std::wstring MakeTabLabel(const browser::tabs::TabState& tab) {
  const std::string label = tab.title == "New Tab" ? tab.url : tab.title;
  if (label.empty()) {
    return L"New Tab";
  }
  return ToWide(label.substr(0, std::min<size_t>(18, label.size())));
}

}  // namespace

namespace platform::windows {

NativeWindow::NativeWindow(const std::string& app_name, browser::window::NativeWindowCallbacks callbacks)
    : app_name_(app_name),
      title_(app_name),
      content_text_("Mock engine ready.\r\nAdd CEF under third_party/cef to enable real Chromium hosting."),
      callbacks_(std::move(callbacks)),
      instance_(GetModuleHandleW(nullptr)) {}

bool NativeWindow::InitializeShell() {
  INITCOMMONCONTROLSEX controls = {};
  controls.dwSize = sizeof(controls);
  controls.dwICC = ICC_STANDARD_CLASSES;
  InitCommonControlsEx(&controls);

  if (!CreateMainWindow()) {
    return false;
  }

  ShowWindow(window_, SW_SHOWDEFAULT);
  UpdateWindow(window_);
  SyncWindowText();
  RebuildTabControls();
  return true;
}

int NativeWindow::Run() {
  MSG message = {};
  while (GetMessageW(&message, nullptr, 0, 0) > 0) {
    TranslateMessage(&message);
    DispatchMessageW(&message);
  }

  return static_cast<int>(message.wParam);
}

void NativeWindow::SetTitle(const std::string& title) {
  title_ = title;
  SyncWindowText();
}

void NativeWindow::SetAddressText(const std::string& url) {
  address_text_ = url;
  if (address_edit_ != nullptr) {
    SetWindowTextW(address_edit_, ToWide(address_text_).c_str());
  }
}

void NativeWindow::SetContentText(const std::string& content) {
  content_text_ = content;
  if (!active_tab_id_.has_value()) {
    return;
  }

  if (auto* chrome = FindTabChrome(active_tab_id_.value()); chrome != nullptr &&
                                                      chrome->placeholder != nullptr &&
                                                      !chrome->content_attached) {
    SetWindowTextW(chrome->placeholder, ToWide(content_text_).c_str());
  }
}

void NativeWindow::SetNavigationState(bool can_go_back, bool can_go_forward, bool is_loading) {
  can_go_back_ = can_go_back;
  can_go_forward_ = can_go_forward;
  is_loading_ = is_loading;

  if (back_button_ != nullptr) {
    EnableWindow(back_button_, can_go_back_ ? TRUE : FALSE);
  }
  if (forward_button_ != nullptr) {
    EnableWindow(forward_button_, can_go_forward_ ? TRUE : FALSE);
  }
  if (reload_button_ != nullptr) {
    EnableWindow(reload_button_, is_loading_ ? FALSE : TRUE);
  }
  if (stop_button_ != nullptr) {
    EnableWindow(stop_button_, is_loading_ ? TRUE : FALSE);
  }
}

void NativeWindow::SetDownloadsRecords(
    const std::vector<browser::downloads::DownloadRecord>& records) {
  downloads_ = records;
  RefreshDownloadsView();
}

void NativeWindow::SetHistoryEntries(
    const std::vector<browser::history::HistoryEntry>& entries) {
  history_ = entries;
  RefreshHistoryView();
}

void NativeWindow::SetBookmarks(const std::vector<browser::bookmarks::Bookmark>& items) {
  bookmarks_ = items;
  RefreshBookmarksView();
}

void NativeWindow::SetSettingsState(const browser::window::SettingsViewModel& settings) {
  settings_state_ = settings;
  RefreshSettingsView();
}

void NativeWindow::SetTabContentAttached(browser::tabs::TabId id, bool attached) {
  if (auto* chrome = FindTabChrome(id); chrome != nullptr) {
    chrome->content_attached = attached;
    if (chrome->placeholder != nullptr) {
      ShowWindow(chrome->placeholder, attached ? SW_HIDE : SW_SHOW);
    }
  }
}

void NativeWindow::UpdateTabs(const std::vector<browser::tabs::TabState>& tabs,
                              std::optional<browser::tabs::TabId> active_tab_id) {
  tabs_ = tabs;
  active_tab_id_ = active_tab_id;

  if (window_ != nullptr) {
    RebuildTabControls();
  }
}

bool NativeWindow::EnsureTabHost(browser::tabs::TabId id) {
  if (content_area_ == nullptr) {
    return false;
  }

  if (FindTabChrome(id) != nullptr) {
    return true;
  }

  TabChrome chrome;
  chrome.id = id;
  chrome.host = CreateWindowExW(WS_EX_CLIENTEDGE, kHostClassName, L"",
                                WS_CHILD | WS_VISIBLE, 0, 0, 100, 100, content_area_, nullptr,
                                instance_, nullptr);
  chrome.placeholder = CreateWindowExW(0, L"STATIC", ToWide(content_text_).c_str(),
                                       WS_CHILD | WS_VISIBLE | SS_LEFTNOWORDWRAP, 0, 0, 100, 100,
                                       chrome.host, nullptr, instance_, nullptr);

  SendMessageW(chrome.placeholder, WM_SETFONT,
               reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);

  tab_chrome_.push_back(chrome);
  if (!active_tab_id_.has_value() || active_tab_id_.value() != id) {
    ShowWindow(chrome.host, SW_HIDE);
  }
  return true;
}

void NativeWindow::RemoveTabHost(browser::tabs::TabId id) {
  const auto it = std::find_if(tab_chrome_.begin(), tab_chrome_.end(),
                               [id](const TabChrome& chrome) { return chrome.id == id; });
  if (it == tab_chrome_.end()) {
    return;
  }

  if (it->button != nullptr) {
    DestroyWindow(it->button);
  }
  if (it->close_button != nullptr) {
    DestroyWindow(it->close_button);
  }
  if (it->placeholder != nullptr) {
    DestroyWindow(it->placeholder);
  }
  if (it->host != nullptr) {
    DestroyWindow(it->host);
  }

  tab_chrome_.erase(it);
}

void NativeWindow::ActivateTabHost(browser::tabs::TabId id) {
  active_tab_id_ = id;
  for (auto& chrome : tab_chrome_) {
    if (chrome.host != nullptr) {
      if (chrome.id == id) {
        ShowWindow(chrome.host, SW_SHOW);
        SetWindowPos(chrome.host, HWND_TOP, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
      } else {
        ShowWindow(chrome.host, SW_HIDE);
      }
    }
  }
  RebuildTabControls();
  InvalidateRect(content_area_, nullptr, TRUE);
  UpdateWindow(content_area_);
}

void* NativeWindow::GetTabContentHostHandle(browser::tabs::TabId id) const {
  if (const auto* chrome = FindTabChrome(id); chrome != nullptr) {
    return chrome->host;
  }
  return nullptr;
}

bool NativeWindow::CreateMainWindow() {
  WNDCLASSEXW window_class = {};
  window_class.cbSize = sizeof(window_class);
  window_class.lpfnWndProc = &NativeWindow::WindowProc;
  window_class.hInstance = instance_;
  window_class.lpszClassName = kWindowClassName;
  window_class.hCursor = LoadCursor(nullptr, IDC_ARROW);
  window_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);

  RegisterClassExW(&window_class);

  window_ = CreateWindowExW(0, kWindowClassName, ToWide(title_).c_str(),
                            WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, 1200,
                            760, nullptr, nullptr, instance_, this);

  return window_ != nullptr;
}

void NativeWindow::CreateChildControls() {
  tab_strip_ = CreateWindowExW(0, kTabStripClassName, L"", WS_CHILD | WS_VISIBLE, 0, 0, 100, 40,
                               window_, nullptr, instance_, nullptr);
  AttachTabStripSubclass();

  back_button_ = CreateWindowExW(0, L"BUTTON", L"<-", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0,
                                 44, 32, window_, reinterpret_cast<HMENU>(kBackButton), instance_,
                                 nullptr);
  forward_button_ =
      CreateWindowExW(0, L"BUTTON", L"->", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 44, 32,
                      window_, reinterpret_cast<HMENU>(kForwardButton), instance_, nullptr);
  reload_button_ =
      CreateWindowExW(0, L"BUTTON", L"Reload", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 70, 32,
                      window_, reinterpret_cast<HMENU>(kReloadButton), instance_, nullptr);
  stop_button_ =
      CreateWindowExW(0, L"BUTTON", L"Stop", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 60, 32,
                      window_, reinterpret_cast<HMENU>(kStopButton), instance_, nullptr);
  new_tab_button_ =
      CreateWindowExW(0, L"BUTTON", L"+ Tab", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 70, 32,
                      window_, reinterpret_cast<HMENU>(kNewTabButton), instance_, nullptr);
  private_button_ =
      CreateWindowExW(0, L"BUTTON", L"Private", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 76,
                      32, window_, reinterpret_cast<HMENU>(kPrivateButton), instance_, nullptr);

  address_edit_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", ToWide(address_text_).c_str(),
                                  WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 0, 0, 100, 32, window_,
                                  reinterpret_cast<HMENU>(kAddressEdit), instance_, nullptr);
  go_button_ = CreateWindowExW(0, L"BUTTON", L"Go", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 50,
                               32, window_, reinterpret_cast<HMENU>(kGoButton), instance_, nullptr);
  bookmark_button_ =
      CreateWindowExW(0, L"BUTTON", L"Bookmark", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 92,
                      32, window_, reinterpret_cast<HMENU>(kBookmarkButton), instance_, nullptr);
  settings_button_ =
      CreateWindowExW(0, L"BUTTON", L"Settings", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 86,
                      32, window_, reinterpret_cast<HMENU>(kSettingsButton), instance_, nullptr);
  history_button_ =
      CreateWindowExW(0, L"BUTTON", L"History", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 80,
                      32, window_, reinterpret_cast<HMENU>(kHistoryButton), instance_, nullptr);
  downloads_button_ =
      CreateWindowExW(0, L"BUTTON", L"Downloads", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 90,
                      32, window_, reinterpret_cast<HMENU>(kDownloadsButton), instance_, nullptr);
  bookmarks_button_ =
      CreateWindowExW(0, L"BUTTON", L"Bookmarks", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 94,
                      32, window_, reinterpret_cast<HMENU>(kBookmarksButton), instance_, nullptr);

  content_area_ = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE, 0, 0, 100, 100, window_,
                                  nullptr, instance_, nullptr);
  downloads_panel_ =
      CreateWindowExW(WS_EX_CLIENTEDGE, L"STATIC", L"", WS_CHILD, 0, 0, 100, 100, window_, nullptr,
                      instance_, nullptr);
  downloads_list_ =
      CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
                      WS_CHILD | WS_VISIBLE | LBS_NOTIFY | WS_VSCROLL,
                      0, 0, 100, 100, downloads_panel_, nullptr, instance_, nullptr);
  history_panel_ =
      CreateWindowExW(WS_EX_CLIENTEDGE, L"STATIC", L"", WS_CHILD, 0, 0, 100, 100, window_, nullptr,
                      instance_, nullptr);
  history_list_ =
      CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
                      WS_CHILD | WS_VISIBLE | LBS_NOTIFY | WS_VSCROLL,
                      0, 0, 100, 100, history_panel_, nullptr, instance_, nullptr);
  bookmarks_panel_ =
      CreateWindowExW(WS_EX_CLIENTEDGE, L"STATIC", L"", WS_CHILD, 0, 0, 100, 100, window_, nullptr,
                      instance_, nullptr);
  bookmarks_list_ =
      CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
                      WS_CHILD | WS_VISIBLE | LBS_NOTIFY | WS_VSCROLL,
                      0, 0, 100, 100, bookmarks_panel_, nullptr, instance_, nullptr);
  settings_panel_ =
      CreateWindowExW(WS_EX_CLIENTEDGE, L"STATIC", L"", WS_CHILD, 0, 0, 100, 100, window_, nullptr,
                      instance_, nullptr);
  AttachSettingsPanelSubclass();
  settings_summary_ =
      CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_LEFT, 0, 0, 100, 100,
                      settings_panel_, nullptr, instance_, nullptr);
  settings_startup_edit_ =
      CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 0, 0,
                      100, 28, settings_panel_, nullptr, instance_, nullptr);
  settings_save_button_ =
      CreateWindowExW(0, L"BUTTON", L"Save Startup URL", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0,
                      140, 30, settings_panel_, reinterpret_cast<HMENU>(kSettingsSaveButton),
                      instance_, nullptr);

  SendMessageW(address_edit_, WM_SETFONT, reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),
               TRUE);
  SendMessageW(downloads_list_, WM_SETFONT, reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),
               TRUE);
  SendMessageW(history_list_, WM_SETFONT, reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),
               TRUE);
  SendMessageW(bookmarks_list_, WM_SETFONT,
               reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
  SendMessageW(settings_summary_, WM_SETFONT,
               reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
  SendMessageW(settings_startup_edit_, WM_SETFONT,
               reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
  SendMessageW(settings_save_button_, WM_SETFONT,
               reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
  SetNavigationState(false, false, false);
  RefreshDownloadsView();
  RefreshHistoryView();
  RefreshBookmarksView();
  RefreshSettingsView();
}

void NativeWindow::AttachTabStripSubclass() {
  if (tab_strip_ == nullptr) {
    return;
  }

  SetWindowLongPtrW(tab_strip_, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
  original_tab_strip_proc_ =
      reinterpret_cast<WNDPROC>(SetWindowLongPtrW(tab_strip_, GWLP_WNDPROC,
                                                  reinterpret_cast<LONG_PTR>(&NativeWindow::TabStripProc)));
}

void NativeWindow::AttachSettingsPanelSubclass() {
  if (settings_panel_ == nullptr) {
    return;
  }

  SetWindowLongPtrW(settings_panel_, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
  original_settings_panel_proc_ = reinterpret_cast<WNDPROC>(
      SetWindowLongPtrW(settings_panel_, GWLP_WNDPROC,
                        reinterpret_cast<LONG_PTR>(&NativeWindow::SettingsPanelProc)));
}

void NativeWindow::DestroyTabControls() {
  for (auto& chrome : tab_chrome_) {
    if (chrome.button != nullptr) {
      DestroyWindow(chrome.button);
      chrome.button = nullptr;
    }
    if (chrome.close_button != nullptr) {
      DestroyWindow(chrome.close_button);
      chrome.close_button = nullptr;
    }
  }
}

void NativeWindow::EnsureTabButtons(TabChrome& chrome, const browser::tabs::TabState& tab, bool is_active) {
  const DWORD button_style = WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | (is_active ? BS_DEFPUSHBUTTON : 0);

  if (chrome.button == nullptr) {
    chrome.button =
        CreateWindowExW(0, L"BUTTON", L"", button_style, 0, 0, kTabButtonWidth, 30, tab_strip_,
                        reinterpret_cast<HMENU>(
                            static_cast<INT_PTR>(kTabBaseId + static_cast<int>(chrome.id))),
                        instance_, nullptr);
    SendMessageW(chrome.button, WM_SETFONT,
                 reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
  }

  if (chrome.close_button == nullptr) {
    chrome.close_button =
        CreateWindowExW(0, L"BUTTON", L"x", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, kTabCloseWidth, 30,
                        tab_strip_,
                        reinterpret_cast<HMENU>(
                            static_cast<INT_PTR>(kTabCloseBaseId + static_cast<int>(chrome.id))),
                        instance_, nullptr);
    SendMessageW(chrome.close_button, WM_SETFONT,
                 reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
  }

  SetWindowTextW(chrome.button, MakeTabLabel(tab).c_str());
  ShowWindow(chrome.button, SW_SHOW);
  ShowWindow(chrome.close_button, SW_SHOW);
}

void NativeWindow::RebuildTabControls() {
  if (tab_strip_ == nullptr) {
    return;
  }

  for (const auto& tab : tabs_) {
    EnsureTabHost(tab.id);
  }

  for (auto& chrome : tab_chrome_) {
    const auto in_model =
        std::find_if(tabs_.begin(), tabs_.end(),
                     [&chrome](const browser::tabs::TabState& tab) { return tab.id == chrome.id; });
    if (in_model == tabs_.end()) {
      continue;
    }

    const bool is_active = active_tab_id_.has_value() && active_tab_id_.value() == chrome.id;
    EnsureTabButtons(chrome, *in_model, is_active);

    if (chrome.placeholder != nullptr) {
      SetWindowTextW(chrome.placeholder, ToWide(content_text_).c_str());
      ShowWindow(chrome.placeholder, chrome.content_attached ? SW_HIDE : SW_SHOW);
    }
    if (chrome.host != nullptr) {
      if (is_active) {
        ShowWindow(chrome.host, SW_SHOW);
        SetWindowPos(chrome.host, HWND_TOP, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
      } else {
        ShowWindow(chrome.host, SW_HIDE);
      }
    }
  }

  RECT rect = {};
  GetClientRect(window_, &rect);
  ResizeChildControls(rect.right - rect.left, rect.bottom - rect.top);
}

void NativeWindow::RefreshDownloadsView() {
  if (downloads_list_ == nullptr) {
    return;
  }

  SendMessageW(downloads_list_, LB_RESETCONTENT, 0, 0);
  if (downloads_.empty()) {
    SendMessageW(downloads_list_, LB_ADDSTRING, 0,
                 reinterpret_cast<LPARAM>(L"No downloads yet."));
    return;
  }

  for (const auto& record : downloads_) {
    const std::wstring line = ToWide(record.status + " | " + record.target_path + " | " + record.url);
    SendMessageW(downloads_list_, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
  }
}

void NativeWindow::RefreshHistoryView() {
  if (history_list_ == nullptr) {
    return;
  }

  SendMessageW(history_list_, LB_RESETCONTENT, 0, 0);
  if (history_.empty()) {
    SendMessageW(history_list_, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"No history yet."));
    return;
  }

  for (auto it = history_.rbegin(); it != history_.rend(); ++it) {
    const std::wstring line = ToWide(it->title + " | " + it->url);
    SendMessageW(history_list_, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
  }
}

void NativeWindow::RefreshBookmarksView() {
  if (bookmarks_list_ == nullptr) {
    return;
  }

  SendMessageW(bookmarks_list_, LB_RESETCONTENT, 0, 0);
  if (bookmarks_.empty()) {
    SendMessageW(bookmarks_list_, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"No bookmarks yet."));
    return;
  }

  for (auto it = bookmarks_.rbegin(); it != bookmarks_.rend(); ++it) {
    const std::wstring line = ToWide(it->title + " | " + it->url);
    SendMessageW(bookmarks_list_, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
  }
}

void NativeWindow::RefreshSettingsView() {
  if (settings_summary_ == nullptr || settings_startup_edit_ == nullptr) {
    return;
  }

  const std::string summary = "Engine: " + settings_state_.engine_name + "\r\n" +
                              "Profile: " + settings_state_.profile_name + "\r\n" +
                              "Private Mode: " + std::string(settings_state_.private_mode ? "On" : "Off") +
                              "\r\n" + "Profile Path: " + settings_state_.profile_path +
                              "\r\n\r\nStartup URL:";
  SetWindowTextW(settings_summary_, ToWide(summary).c_str());
  SetWindowTextW(settings_startup_edit_, ToWide(settings_state_.startup_url).c_str());
}

void NativeWindow::SaveStartupUrlFromPanel() {
  if (settings_startup_edit_ == nullptr || callbacks_.on_save_startup_url == nullptr) {
    return;
  }

  const int length = GetWindowTextLengthW(settings_startup_edit_);
  std::wstring buffer(static_cast<size_t>(length) + 1, L'\0');
  GetWindowTextW(settings_startup_edit_, buffer.data(), length + 1);
  buffer.resize(static_cast<size_t>(length));
  callbacks_.on_save_startup_url(ToNarrow(buffer));
}

void NativeWindow::ResizeChildControls(int width, int height) {
  constexpr int padding = 12;
  constexpr int tab_strip_height = 36;
  constexpr int toolbar_height = 36;
  constexpr int button_width = 70;
  constexpr int small_button_width = 44;
  constexpr int go_width = 50;
  constexpr int private_button_width = 76;
  constexpr int bookmark_button_width = 92;
  constexpr int settings_button_width = 86;
  constexpr int history_button_width = 80;
  constexpr int downloads_button_width = 90;
  constexpr int bookmarks_button_width = 94;
  constexpr int downloads_panel_width = 320;

  const int tab_strip_x = padding;
  const int tab_strip_y = padding;
  MoveWindow(tab_strip_, tab_strip_x, tab_strip_y, width - padding * 2, tab_strip_height, TRUE);

  int tab_x = 0;
  for (auto& chrome : tab_chrome_) {
    if (chrome.button == nullptr || chrome.close_button == nullptr) {
      continue;
    }

    SetWindowPos(chrome.button, HWND_TOP, tab_x, 2, kTabButtonWidth, 30,
                 SWP_SHOWWINDOW);
    SetWindowPos(chrome.close_button, HWND_TOP, tab_x + kTabButtonWidth + 2, 2, kTabCloseWidth, 30,
                 SWP_SHOWWINDOW);
    tab_x += kTabSlotWidth;
  }

  int x = padding;
  const int toolbar_y = tab_strip_y + tab_strip_height + 8;
  MoveWindow(back_button_, x, toolbar_y, small_button_width, toolbar_height, TRUE);
  x += small_button_width + 6;
  MoveWindow(forward_button_, x, toolbar_y, small_button_width, toolbar_height, TRUE);
  x += small_button_width + 6;
  MoveWindow(reload_button_, x, toolbar_y, button_width, toolbar_height, TRUE);
  x += button_width + 6;
  MoveWindow(stop_button_, x, toolbar_y, 60, toolbar_height, TRUE);
  x += 66;
  MoveWindow(new_tab_button_, x, toolbar_y, button_width, toolbar_height, TRUE);
  x += button_width + 6;
  MoveWindow(private_button_, x, toolbar_y, private_button_width, toolbar_height, TRUE);
  x += private_button_width + 8;

  const int address_width =
      width - x - go_width - bookmark_button_width - settings_button_width - history_button_width -
      downloads_button_width - bookmarks_button_width - padding * 7;
  MoveWindow(address_edit_, x, toolbar_y, address_width > 120 ? address_width : 120, toolbar_height,
             TRUE);
  const int bookmarks_button_x = width - padding - bookmarks_button_width;
  const int downloads_button_x = bookmarks_button_x - downloads_button_width - 6;
  const int history_button_x = downloads_button_x - history_button_width - 6;
  const int settings_button_x = history_button_x - settings_button_width - 6;
  const int bookmark_button_x = settings_button_x - bookmark_button_width - 6;
  MoveWindow(bookmark_button_, bookmark_button_x, toolbar_y, bookmark_button_width, toolbar_height,
             TRUE);
  MoveWindow(settings_button_, settings_button_x, toolbar_y, settings_button_width, toolbar_height,
             TRUE);
  MoveWindow(history_button_, history_button_x, toolbar_y, history_button_width, toolbar_height,
             TRUE);
  MoveWindow(downloads_button_, downloads_button_x, toolbar_y, downloads_button_width, toolbar_height,
             TRUE);
  MoveWindow(bookmarks_button_, bookmarks_button_x, toolbar_y, bookmarks_button_width, toolbar_height,
             TRUE);
  MoveWindow(go_button_, bookmark_button_x - go_width - 6, toolbar_y, go_width, toolbar_height, TRUE);

  const int content_y = toolbar_y + toolbar_height + 12;
  const int content_width =
      width - padding * 2 -
      ((downloads_visible_ || history_visible_ || bookmarks_visible_ || settings_visible_)
           ? downloads_panel_width + padding
           : 0);
  const int content_height = height - content_y - padding;
  MoveWindow(content_area_, padding, content_y, content_width, content_height, TRUE);
  if (downloads_visible_) {
    ShowWindow(downloads_panel_, SW_SHOW);
    ShowWindow(history_panel_, SW_HIDE);
    ShowWindow(bookmarks_panel_, SW_HIDE);
    ShowWindow(settings_panel_, SW_HIDE);
    ShowWindow(downloads_list_, SW_SHOW);
    MoveWindow(downloads_panel_, padding + content_width + padding, content_y, downloads_panel_width,
               content_height, TRUE);
    MoveWindow(downloads_list_, 8, 8, downloads_panel_width - 16, content_height - 16, TRUE);
  } else if (history_visible_) {
    ShowWindow(history_panel_, SW_SHOW);
    ShowWindow(downloads_panel_, SW_HIDE);
    ShowWindow(bookmarks_panel_, SW_HIDE);
    ShowWindow(settings_panel_, SW_HIDE);
    ShowWindow(history_list_, SW_SHOW);
    MoveWindow(history_panel_, padding + content_width + padding, content_y, downloads_panel_width,
               content_height, TRUE);
    MoveWindow(history_list_, 8, 8, downloads_panel_width - 16, content_height - 16, TRUE);
  } else if (bookmarks_visible_) {
    ShowWindow(bookmarks_panel_, SW_SHOW);
    ShowWindow(history_panel_, SW_HIDE);
    ShowWindow(downloads_panel_, SW_HIDE);
    ShowWindow(settings_panel_, SW_HIDE);
    ShowWindow(bookmarks_list_, SW_SHOW);
    MoveWindow(bookmarks_panel_, padding + content_width + padding, content_y, downloads_panel_width,
               content_height, TRUE);
    MoveWindow(bookmarks_list_, 8, 8, downloads_panel_width - 16, content_height - 16, TRUE);
  } else if (settings_visible_) {
    ShowWindow(settings_panel_, SW_SHOW);
    ShowWindow(bookmarks_panel_, SW_HIDE);
    ShowWindow(history_panel_, SW_HIDE);
    ShowWindow(downloads_panel_, SW_HIDE);
    MoveWindow(settings_panel_, padding + content_width + padding, content_y, downloads_panel_width,
               content_height, TRUE);
    MoveWindow(settings_summary_, 10, 10, downloads_panel_width - 20, 120, TRUE);
    MoveWindow(settings_startup_edit_, 10, 138, downloads_panel_width - 20, 28, TRUE);
    MoveWindow(settings_save_button_, 10, 176, 140, 30, TRUE);
  } else {
    if (downloads_panel_ != nullptr) {
      ShowWindow(downloads_panel_, SW_HIDE);
    }
    if (history_panel_ != nullptr) {
      ShowWindow(history_panel_, SW_HIDE);
    }
    if (bookmarks_panel_ != nullptr) {
      ShowWindow(bookmarks_panel_, SW_HIDE);
    }
    if (settings_panel_ != nullptr) {
      ShowWindow(settings_panel_, SW_HIDE);
    }
  }

  for (auto& chrome : tab_chrome_) {
    if (chrome.host != nullptr) {
      MoveWindow(chrome.host, 0, 0, content_width, content_height, TRUE);
    }
    if (chrome.placeholder != nullptr && !chrome.content_attached) {
      MoveWindow(chrome.placeholder, 8, 8, content_width - 16, content_height - 16, TRUE);
    }
  }

  if (callbacks_.on_content_resized != nullptr && active_tab_id_.has_value()) {
    callbacks_.on_content_resized(content_width, content_height);
  }
}

void NativeWindow::SyncWindowText() const {
  if (window_ != nullptr) {
    SetWindowTextW(window_, ToWide(title_).c_str());
  }
}

void NativeWindow::SubmitAddressBar() {
  if (address_edit_ == nullptr || callbacks_.on_navigate == nullptr) {
    return;
  }

  const int length = GetWindowTextLengthW(address_edit_);
  std::wstring buffer(static_cast<size_t>(length) + 1, L'\0');
  GetWindowTextW(address_edit_, buffer.data(), length + 1);
  buffer.resize(static_cast<size_t>(length));
  callbacks_.on_navigate(ToNarrow(buffer));
}

NativeWindow::TabChrome* NativeWindow::FindTabChrome(browser::tabs::TabId id) {
  const auto it = std::find_if(tab_chrome_.begin(), tab_chrome_.end(),
                               [id](const TabChrome& chrome) { return chrome.id == id; });
  return it == tab_chrome_.end() ? nullptr : &(*it);
}

const NativeWindow::TabChrome* NativeWindow::FindTabChrome(browser::tabs::TabId id) const {
  return const_cast<NativeWindow*>(this)->FindTabChrome(id);
}

LRESULT NativeWindow::HandleMessage(UINT message, WPARAM w_param, LPARAM l_param) {
  switch (message) {
    case WM_CREATE:
      CreateChildControls();
      return 0;
    case WM_SIZE:
      ResizeChildControls(LOWORD(l_param), HIWORD(l_param));
      return 0;
    case WM_COMMAND: {
      const int control_id = LOWORD(w_param);
      const int notification = HIWORD(w_param);

      if (control_id == kBackButton && callbacks_.on_back != nullptr) {
        callbacks_.on_back();
        return 0;
      }
      if (control_id == kForwardButton && callbacks_.on_forward != nullptr) {
        callbacks_.on_forward();
        return 0;
      }
      if (control_id == kReloadButton && callbacks_.on_reload != nullptr) {
        callbacks_.on_reload();
        return 0;
      }
      if (control_id == kStopButton && callbacks_.on_stop != nullptr) {
        callbacks_.on_stop();
        return 0;
      }
      if (control_id == kNewTabButton && callbacks_.on_new_tab != nullptr) {
        callbacks_.on_new_tab();
        return 0;
      }
      if (control_id == kPrivateButton && callbacks_.on_open_private_window != nullptr) {
        callbacks_.on_open_private_window();
        return 0;
      }
      if (control_id == kGoButton && notification == BN_CLICKED) {
        SubmitAddressBar();
        return 0;
      }
      if (control_id == kBookmarkButton && notification == BN_CLICKED &&
          callbacks_.on_add_bookmark != nullptr) {
        callbacks_.on_add_bookmark();
        return 0;
      }
      if (control_id == kSettingsButton && notification == BN_CLICKED) {
        settings_visible_ = !settings_visible_;
        if (settings_visible_) {
          history_visible_ = false;
          downloads_visible_ = false;
          bookmarks_visible_ = false;
        }
        RECT rect = {};
        GetClientRect(window_, &rect);
        ResizeChildControls(rect.right - rect.left, rect.bottom - rect.top);
        return 0;
      }
      if (control_id == kSettingsSaveButton && notification == BN_CLICKED) {
        SaveStartupUrlFromPanel();
        return 0;
      }
      if (control_id == kDownloadsButton && notification == BN_CLICKED) {
        downloads_visible_ = !downloads_visible_;
        if (downloads_visible_) {
          history_visible_ = false;
          bookmarks_visible_ = false;
          settings_visible_ = false;
        }
        RECT rect = {};
        GetClientRect(window_, &rect);
        ResizeChildControls(rect.right - rect.left, rect.bottom - rect.top);
        return 0;
      }
      if (control_id == kHistoryButton && notification == BN_CLICKED) {
        history_visible_ = !history_visible_;
        if (history_visible_) {
          downloads_visible_ = false;
          bookmarks_visible_ = false;
          settings_visible_ = false;
        }
        RECT rect = {};
        GetClientRect(window_, &rect);
        ResizeChildControls(rect.right - rect.left, rect.bottom - rect.top);
        return 0;
      }
      if (control_id == kBookmarksButton && notification == BN_CLICKED) {
        bookmarks_visible_ = !bookmarks_visible_;
        if (bookmarks_visible_) {
          history_visible_ = false;
          downloads_visible_ = false;
          settings_visible_ = false;
        }
        RECT rect = {};
        GetClientRect(window_, &rect);
        ResizeChildControls(rect.right - rect.left, rect.bottom - rect.top);
        return 0;
      }
      if (control_id >= kTabBaseId && control_id < kTabCloseBaseId &&
          callbacks_.on_select_tab != nullptr) {
        callbacks_.on_select_tab(static_cast<browser::tabs::TabId>(control_id - kTabBaseId));
        return 0;
      }
      if (control_id >= kTabCloseBaseId && control_id < kTabCloseBaseId + kMaxTrackedTabs &&
          callbacks_.on_close_tab != nullptr) {
        callbacks_.on_close_tab(static_cast<browser::tabs::TabId>(control_id - kTabCloseBaseId));
        return 0;
      }
      if (control_id == kAddressEdit && notification == EN_KILLFOCUS) {
        return 0;
      }
      break;
    }
    case WM_CLOSE:
      DestroyWindow(window_);
      return 0;
    case WM_DESTROY:
      PostQuitMessage(0);
      return 0;
    default:
      break;
  }

  return DefWindowProcW(window_, message, w_param, l_param);
}

LRESULT NativeWindow::HandleTabStripMessage(UINT message, WPARAM w_param, LPARAM l_param) {
  if (message == WM_COMMAND) {
    return SendMessageW(window_, message, w_param, l_param);
  }

  return CallWindowProcW(original_tab_strip_proc_, tab_strip_, message, w_param, l_param);
}

LRESULT NativeWindow::HandleSettingsPanelMessage(UINT message, WPARAM w_param, LPARAM l_param) {
  if (message == WM_COMMAND) {
    return SendMessageW(window_, message, w_param, l_param);
  }

  return CallWindowProcW(original_settings_panel_proc_, settings_panel_, message, w_param, l_param);
}

LRESULT CALLBACK NativeWindow::WindowProc(HWND window, UINT message, WPARAM w_param, LPARAM l_param) {
  NativeWindow* self = nullptr;

  if (message == WM_NCCREATE) {
    auto* create_struct = reinterpret_cast<CREATESTRUCTW*>(l_param);
    self = static_cast<NativeWindow*>(create_struct->lpCreateParams);
    SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    self->window_ = window;
  } else {
    self = reinterpret_cast<NativeWindow*>(GetWindowLongPtrW(window, GWLP_USERDATA));
  }

  if (self != nullptr) {
    return self->HandleMessage(message, w_param, l_param);
  }

  return DefWindowProcW(window, message, w_param, l_param);
}

LRESULT CALLBACK NativeWindow::TabStripProc(HWND window, UINT message, WPARAM w_param, LPARAM l_param) {
  auto* self = reinterpret_cast<NativeWindow*>(GetWindowLongPtrW(window, GWLP_USERDATA));
  if (self != nullptr) {
    return self->HandleTabStripMessage(message, w_param, l_param);
  }

  return DefWindowProcW(window, message, w_param, l_param);
}

LRESULT CALLBACK NativeWindow::SettingsPanelProc(HWND window, UINT message, WPARAM w_param,
                                                 LPARAM l_param) {
  auto* self = reinterpret_cast<NativeWindow*>(GetWindowLongPtrW(window, GWLP_USERDATA));
  if (self != nullptr) {
    return self->HandleSettingsPanelMessage(message, w_param, l_param);
  }

  return DefWindowProcW(window, message, w_param, l_param);
}

}  // namespace platform::windows

namespace browser::window {

std::unique_ptr<INativeWindow> CreateNativeWindow(const browser::app::AppConfig& config,
                                                  NativeWindowCallbacks callbacks) {
  return std::make_unique<platform::windows::NativeWindow>(config.branding.app_name,
                                                           std::move(callbacks));
}

}  // namespace browser::window
