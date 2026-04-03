#include "browser/bookmarks/bookmarks_service.h"

namespace browser::bookmarks {

void BookmarksService::Add(const std::string& title, const std::string& url) {
  items_.push_back(Bookmark{title, url});
}

const std::vector<Bookmark>& BookmarksService::items() const { return items_; }

}  // namespace browser::bookmarks
