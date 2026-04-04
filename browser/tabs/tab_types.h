#pragma once

#include <cstdint>
#include <string>

namespace browser::tabs {

using TabId = std::uint32_t;

struct TabState {
  TabId id = 0;
  std::string title = "New Tab";
  std::string url = "browser://newtab";
  std::string last_recorded_history_url;
  bool is_loading = false;
  bool can_go_back = false;
  bool can_go_forward = false;
  bool is_private = false;
};

}  // namespace browser::tabs
