#pragma once

#include <filesystem>
#include <string>

namespace browser::app {

struct BrandingConfig {
  std::string app_name = "<Browser>";
  std::string about_text = "<Browser> MVP shell";
  std::string company_name = "Independent";
};

struct AppConfig {
  BrandingConfig branding;
  std::filesystem::path data_root = "data";
  bool private_mode = false;
  bool enable_cef = false;
  std::string startup_url = "https://example.com";
};

AppConfig MakeDefaultConfig();
AppConfig ParseCommandLine(int argc, char** argv);

}  // namespace browser::app
