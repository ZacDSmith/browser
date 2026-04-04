#include "browser/bookmarks/bookmarks_service.h"

#include <algorithm>

namespace browser::bookmarks {

bool BookmarksService::Add(const std::string& title, const std::string& url) {
  if (url.empty() || url == "browser://newtab") {
    return false;
  }

  const auto it = std::find_if(items_.begin(), items_.end(),
                               [&url](const Bookmark& item) { return item.url == url; });
  if (it != items_.end()) {
    return false;
  }

  items_.push_back(Bookmark{title, url});
  return true;
}

const std::vector<Bookmark>& BookmarksService::items() const { return items_; }

}  // namespace browser::bookmarks
