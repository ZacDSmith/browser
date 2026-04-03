#include "browser/tabs/tab_controller.h"

#include <algorithm>

namespace browser::tabs {

TabController::TabController(bool private_mode) : private_mode_(private_mode) {}

TabId TabController::AddTab(const std::string& url) {
  TabState tab;
  tab.id = next_tab_id_++;
  tab.url = url.empty() ? "browser://newtab" : url;
  tab.is_private = private_mode_;
  tabs_.push_back(tab);
  active_tab_id_ = tab.id;
  return tab.id;
}

bool TabController::CloseTab(TabId id) {
  const auto it = std::find_if(tabs_.begin(), tabs_.end(),
                               [id](const TabState& tab) { return tab.id == id; });
  if (it == tabs_.end()) {
    return false;
  }

  const bool was_active = active_tab_id_.has_value() && active_tab_id_.value() == id;
  tabs_.erase(it);

  if (tabs_.empty()) {
    active_tab_id_.reset();
  } else if (was_active) {
    active_tab_id_ = tabs_.front().id;
  }
  return true;
}

bool TabController::ActivateTab(TabId id) {
  const auto it = std::find_if(tabs_.begin(), tabs_.end(),
                               [id](const TabState& tab) { return tab.id == id; });
  if (it == tabs_.end()) {
    return false;
  }
  active_tab_id_ = id;
  return true;
}

TabState* TabController::GetActiveTab() {
  if (!active_tab_id_.has_value()) {
    return nullptr;
  }
  return FindTab(active_tab_id_.value());
}

const TabState* TabController::GetActiveTab() const {
  return const_cast<TabController*>(this)->GetActiveTab();
}

TabState* TabController::FindTab(TabId id) {
  const auto it = std::find_if(tabs_.begin(), tabs_.end(),
                               [id](const TabState& tab) { return tab.id == id; });
  return it == tabs_.end() ? nullptr : &(*it);
}

const TabState* TabController::FindTab(TabId id) const {
  return const_cast<TabController*>(this)->FindTab(id);
}

const std::vector<TabState>& TabController::tabs() const { return tabs_; }

std::optional<TabId> TabController::active_tab_id() const { return active_tab_id_; }

}  // namespace browser::tabs
