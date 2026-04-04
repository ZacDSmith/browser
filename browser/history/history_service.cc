#include "browser/history/history_service.h"

namespace browser::history {

HistoryService::HistoryService(bool private_mode) : private_mode_(private_mode) {}

bool HistoryService::RecordVisit(const std::string& url, const std::string& title) {
  if (private_mode_ || url.empty() || url == "browser://newtab") {
    return false;
  }

  if (!entries_.empty() && entries_.back().url == url && entries_.back().title == title) {
    return false;
  }

  entries_.push_back(HistoryEntry{url, title});
  return true;
}

const std::vector<HistoryEntry>& HistoryService::entries() const { return entries_; }

}  // namespace browser::history
