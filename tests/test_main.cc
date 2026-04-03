#include <exception>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

void RegisterNavigationTests();
void RegisterTabsTests();
void RegisterSettingsTests();
void RegisterDownloadsTests();
void RegisterPrivateModeTests();
void RegisterAppConfigTests();

namespace {

struct NamedTest {
  std::string name;
  std::function<void()> run;
};

std::vector<NamedTest> BuildTests() {
  return {
      {"navigation", &RegisterNavigationTests},
      {"app_config", &RegisterAppConfigTests},
      {"tabs", &RegisterTabsTests},
      {"settings", &RegisterSettingsTests},
      {"downloads", &RegisterDownloadsTests},
      {"private_mode", &RegisterPrivateModeTests},
  };
}

}  // namespace

int main() {
  int failed = 0;

  for (const auto& test : BuildTests()) {
    try {
      test.run();
      std::cout << "[PASS] " << test.name << '\n';
    } catch (const std::exception& error) {
      ++failed;
      std::cerr << "[FAIL] " << test.name << ": " << error.what() << '\n';
    }
  }

  return failed == 0 ? 0 : 1;
}
