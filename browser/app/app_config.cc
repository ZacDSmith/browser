#include "browser/app/app_config.h"

#include <string_view>

namespace browser::app {

AppConfig MakeDefaultConfig() {
  AppConfig config;
  config.enable_cef =
#if defined(BROWSER_ENABLE_CEF)
      true;
#else
      false;
#endif
  return config;
}

AppConfig ParseCommandLine(int argc, char** argv) {
  AppConfig config = MakeDefaultConfig();

  for (int index = 1; index < argc; ++index) {
    const std::string_view argument = argv[index];

    if (argument == "--private") {
      config.private_mode = true;
      continue;
    }

    if (argument == "--cef") {
      config.enable_cef = true;
      continue;
    }

    if (argument.rfind("--url=", 0) == 0) {
      config.startup_url = std::string(argument.substr(6));
      continue;
    }
  }

  return config;
}

}  // namespace browser::app
