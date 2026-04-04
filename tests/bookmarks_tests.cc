#include <stdexcept>

#include "browser/bookmarks/bookmarks_service.h"

void RegisterBookmarksTests() {
  browser::bookmarks::BookmarksService bookmarks;

  if (!bookmarks.Add("Example", "https://example.com")) {
    throw std::runtime_error("expected bookmark add");
  }
  if (bookmarks.Add("Example", "https://example.com")) {
    throw std::runtime_error("expected duplicate bookmark to be ignored");
  }
  if (bookmarks.Add("New Tab", "browser://newtab")) {
    throw std::runtime_error("expected new tab bookmark to be ignored");
  }
  if (bookmarks.items().size() != 1) {
    throw std::runtime_error("expected one bookmark entry");
  }
}
