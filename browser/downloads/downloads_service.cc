#include "browser/downloads/downloads_service.h"

namespace browser::downloads {

DownloadsService::DownloadsService(bool private_mode) : private_mode_(private_mode) {}

void DownloadsService::Track(const std::string& url, const std::string& target_path,
                             const std::string& status) {
  records_.push_back(DownloadRecord{url, target_path, status, private_mode_});
}

const std::vector<DownloadRecord>& DownloadsService::records() const { return records_; }

}  // namespace browser::downloads
