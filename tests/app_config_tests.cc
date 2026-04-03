#include <stdexcept>

#include "browser/app/app_config.h"

void RegisterAppConfigTests() {
  char arg0[] = "browser_shell";
  char arg1[] = "--private";
  char arg2[] = "--url=https://openai.com";
  char arg3[] = "--cef";
  char* argv[] = {arg0, arg1, arg2, arg3};

  const browser::app::AppConfig config = browser::app::ParseCommandLine(4, argv);
  if (!config.private_mode) {
    throw std::runtime_error("expected private mode from command line");
  }
  if (!config.enable_cef) {
    throw std::runtime_error("expected cef flag from command line");
  }
  if (config.startup_url != "https://openai.com") {
    throw std::runtime_error("expected startup url from command line");
  }
}
