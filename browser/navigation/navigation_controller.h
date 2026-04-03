#pragma once

#include <string>

#include "browser/tabs/tab_types.h"

namespace platform::shared {
class IBrowserEngine;
}

namespace browser::navigation {

class NavigationController {
 public:
  explicit NavigationController(platform::shared::IBrowserEngine& engine);

  std::string NormalizeInput(const std::string& input) const;
  void Navigate(browser::tabs::TabState& tab, const std::string& input);
  void Reload(browser::tabs::TabState& tab);
  void Stop(browser::tabs::TabState& tab);
  void GoBack(browser::tabs::TabState& tab);
  void GoForward(browser::tabs::TabState& tab);

 private:
  platform::shared::IBrowserEngine& engine_;
};

}  // namespace browser::navigation
