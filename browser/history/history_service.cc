#include "browser/history/history_service.h"

namespace browser::history {

HistoryService::HistoryService(bool private_mode) : private_mode_(private_mode) {}

void HistoryService::RecordVisit(const std::string& url, const std::string& title) {
  if (private_mode_) {
    return;
  }
  entries_.push_back(HistoryEntry{url, title});
}

const std::vector<HistoryEntry>& HistoryService::entries() const { return entries_; }

}  // namespace browser::history
