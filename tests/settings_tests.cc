#include <filesystem>
#include <stdexcept>

#include "browser/settings/settings_store.h"

void RegisterSettingsTests() {
  const auto root = std::filesystem::temp_directory_path() / "browser_settings_test";
  std::filesystem::remove_all(root);

  browser::settings::SettingsStore store(root / "settings.cfg", false);
  store.Set("homepage", "https://example.com");
  if (!store.Save()) {
    throw std::runtime_error("expected settings save");
  }

  browser::settings::SettingsStore loaded(root / "settings.cfg", false);
  if (!loaded.Load()) {
    throw std::runtime_error("expected settings load");
  }
  if (loaded.Get("homepage") != "https://example.com") {
    throw std::runtime_error("expected persisted setting");
  }

  std::filesystem::remove_all(root);
}
