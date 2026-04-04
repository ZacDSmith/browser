#pragma once

#include <string>
#include <vector>

namespace browser::downloads {

struct DownloadRecord {
  std::string url;
  std::string target_path;
  std::string status;
  bool is_private = false;
};

class DownloadsService {
 public:
  explicit DownloadsService(bool private_mode);

  void Track(const std::string& url, const std::string& target_path, const std::string& status);
  void UpdateStatus(const std::string& url, const std::string& target_path, const std::string& status);
  const std::vector<DownloadRecord>& records() const;

 private:
  bool private_mode_ = false;
  std::vector<DownloadRecord> records_;
};

}  // namespace browser::downloads
