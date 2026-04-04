#include "browser/downloads/downloads_service.h"

#include <algorithm>

namespace browser::downloads {

DownloadsService::DownloadsService(bool private_mode) : private_mode_(private_mode) {}

void DownloadsService::Track(const std::string& url, const std::string& target_path,
                             const std::string& status) {
  records_.push_back(DownloadRecord{url, target_path, status, private_mode_});
}

void DownloadsService::UpdateStatus(const std::string& url, const std::string& target_path,
                                    const std::string& status) {
  const auto it = std::find_if(records_.rbegin(), records_.rend(),
                               [&url, &target_path](const DownloadRecord& record) {
                                 return record.url == url && record.target_path == target_path;
                               });
  if (it != records_.rend()) {
    it->status = status;
    return;
  }

  Track(url, target_path, status);
}

const std::vector<DownloadRecord>& DownloadsService::records() const { return records_; }

}  // namespace browser::downloads
