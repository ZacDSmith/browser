#pragma once

#include <optional>
#include <vector>

#include "browser/tabs/tab_types.h"

namespace browser::tabs {

class TabController {
 public:
  explicit TabController(bool private_mode);

  TabId AddTab(const std::string& url);
  bool CloseTab(TabId id);
  bool ActivateTab(TabId id);
  TabState* GetActiveTab();
  const TabState* GetActiveTab() const;
  TabState* FindTab(TabId id);
  const TabState* FindTab(TabId id) const;
  const std::vector<TabState>& tabs() const;
  std::optional<TabId> active_tab_id() const;

 private:
  std::vector<TabState> tabs_;
  std::optional<TabId> active_tab_id_;
  TabId next_tab_id_ = 1;
  bool private_mode_ = false;
};

}  // namespace browser::tabs
