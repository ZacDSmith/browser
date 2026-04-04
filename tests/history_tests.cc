#include <stdexcept>

#include "browser/history/history_service.h"

void RegisterHistoryTests() {
  browser::history::HistoryService history(false);

  if (!history.RecordVisit("https://example.com", "Example Domain")) {
    throw std::runtime_error("expected first history visit to be recorded");
  }
  if (history.RecordVisit("https://example.com", "Example Domain")) {
    throw std::runtime_error("expected duplicate consecutive history visit to be ignored");
  }
  if (history.RecordVisit("browser://newtab", "New Tab")) {
    throw std::runtime_error("expected new tab page to be ignored");
  }
  if (!history.RecordVisit("https://openai.com", "OpenAI")) {
    throw std::runtime_error("expected distinct history visit to be recorded");
  }
  if (history.entries().size() != 2) {
    throw std::runtime_error("expected two persisted history entries");
  }
}
