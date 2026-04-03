#include <stdexcept>

#include "browser/tabs/tab_controller.h"

void RegisterTabsTests() {
  browser::tabs::TabController controller(false);
  const auto first = controller.AddTab("https://example.com");
  const auto second = controller.AddTab("https://openai.com");

  if (controller.tabs().size() != 2) {
    throw std::runtime_error("expected two tabs");
  }
  if (!controller.ActivateTab(first)) {
    throw std::runtime_error("expected tab activation");
  }
  if (!controller.CloseTab(second)) {
    throw std::runtime_error("expected tab close");
  }
}
