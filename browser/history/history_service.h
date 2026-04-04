#pragma once

#include <string>
#include <vector>

namespace browser::history {

struct HistoryEntry {
  std::string url;
  std::string title;
};

class HistoryService {
 public:
  explicit HistoryService(bool private_mode);

  bool RecordVisit(const std::string& url, const std::string& title);
  const std::vector<HistoryEntry>& entries() const;

 private:
  bool private_mode_ = false;
  std::vector<HistoryEntry> entries_;
};

}  // namespace browser::history
