#include <filesystem>
#include <stdexcept>

#include "browser/downloads/downloads_service.h"
#include "browser/history/history_service.h"
#include "browser/profiles/profile_manager.h"
#include "browser/settings/settings_store.h"

void RegisterPrivateModeTests() {
  const auto root = std::filesystem::temp_directory_path() / "browser_private_test";
  std::filesystem::remove_all(root);

  browser::settings::SettingsStore settings(root / "settings.cfg", true);
  settings.Set("theme", "light");
  if (!settings.Save()) {
    throw std::runtime_error("private settings save should no-op successfully");
  }
  if (std::filesystem::exists(root / "settings.cfg")) {
    throw std::runtime_error("private settings should not persist");
  }

  browser::history::HistoryService history(true);
  history.RecordVisit("https://example.com", "Example");
  if (!history.entries().empty()) {
    throw std::runtime_error("private history should not persist");
  }

  browser::downloads::DownloadsService downloads(true);
  downloads.Track("https://example.com/file.zip", "file.zip", "completed");
  if (!downloads.records().front().is_private) {
    throw std::runtime_error("private downloads should be marked");
  }

  browser::profiles::ProfileManager profiles(root, true);
  if (profiles.ActiveProfileName() != "private") {
    throw std::runtime_error("expected private profile");
  }
}
