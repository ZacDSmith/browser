#include "browser/navigation/navigation_controller.h"

#include <algorithm>
#include <cctype>

#include "browser/navigation/internal_pages.h"
#include "platform/shared/browser_engine.h"

namespace browser::navigation {

NavigationController::NavigationController(platform::shared::IBrowserEngine& engine)
    : engine_(engine) {}

std::string NavigationController::NormalizeInput(const std::string& input) const {
  if (input.empty()) {
    return kNewTabUrl;
  }

  if (input.find("://") != std::string::npos) {
    return input;
  }

  if (input.find(' ') != std::string::npos) {
    return "https://www.google.com/search?q=" + input;
  }

  std::string lowered = input;
  std::transform(lowered.begin(), lowered.end(), lowered.begin(),
                 [](unsigned char value) { return static_cast<char>(std::tolower(value)); });
  if (lowered == "localhost" || input.find('.') != std::string::npos) {
    return "https://" + input;
  }

  return "https://www.google.com/search?q=" + input;
}

void NavigationController::Navigate(browser::tabs::TabState& tab, const std::string& input) {
  tab.url = NormalizeInput(input);
  tab.is_loading = true;
  engine_.Navigate(tab.id, tab.url);
}

void NavigationController::Reload(browser::tabs::TabState& tab) { engine_.Reload(tab.id); }

void NavigationController::Stop(browser::tabs::TabState& tab) {
  tab.is_loading = false;
  engine_.Stop(tab.id);
}

void NavigationController::GoBack(browser::tabs::TabState& tab) { engine_.GoBack(tab.id); }

void NavigationController::GoForward(browser::tabs::TabState& tab) { engine_.GoForward(tab.id); }

}  // namespace browser::navigation
