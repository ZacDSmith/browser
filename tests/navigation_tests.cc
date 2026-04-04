#include <stdexcept>

#include "browser/navigation/navigation_controller.h"
#include "platform/shared/browser_engine.h"

namespace {

class FakeEngine final : public platform::shared::IBrowserEngine {
 public:
  std::string last_command;
  std::string last_url;

  std::string Name() const override { return "fake"; }
  void SetObserver(platform::shared::IBrowserEngineObserver*) override {}
  bool Initialize() override { return true; }
  bool CreateTab(browser::tabs::TabId, void*, const std::string&) override { return true; }
  void ShowTab(browser::tabs::TabId) override {}
  void CloseTab(browser::tabs::TabId) override {}
  void ResizeTab(browser::tabs::TabId, int, int) override {}
  void Navigate(browser::tabs::TabId, const std::string& url) override {
    last_command = "navigate";
    last_url = url;
  }
  void Reload(browser::tabs::TabId) override { last_command = "reload"; }
  void Stop(browser::tabs::TabId) override { last_command = "stop"; }
  void GoBack(browser::tabs::TabId) override { last_command = "back"; }
  void GoForward(browser::tabs::TabId) override { last_command = "forward"; }
  void Shutdown() override {}
  std::string StatusText() const override { return "fake"; }
};

}  // namespace

void RegisterNavigationTests() {
  FakeEngine engine;
  browser::navigation::NavigationController controller(engine);
  browser::tabs::TabState tab;
  tab.id = 1;

  const auto normalized = controller.NormalizeInput("example.com");
  if (normalized != "https://example.com") {
    throw std::runtime_error("expected domain normalization");
  }
  if (controller.NormalizeInput("") != "browser://newtab") {
    throw std::runtime_error("expected empty input to produce new tab url");
  }

  controller.Navigate(tab, "openai");
  if (engine.last_command != "navigate") {
    throw std::runtime_error("expected navigate command");
  }
  if (tab.url.find("https://www.google.com/search?q=openai") != 0) {
    throw std::runtime_error("expected search navigation");
  }
}
