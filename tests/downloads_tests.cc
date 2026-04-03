#include <stdexcept>

#include "browser/downloads/downloads_service.h"

void RegisterDownloadsTests() {
  browser::downloads::DownloadsService downloads(false);
  downloads.Track("https://example.com/file.zip", "C:/tmp/file.zip", "completed");

  if (downloads.records().size() != 1) {
    throw std::runtime_error("expected download record");
  }
  if (downloads.records().front().status != "completed") {
    throw std::runtime_error("expected download status");
  }
}
