#pragma once

#include <string>
#include <vector>

namespace browser::bookmarks {

struct Bookmark {
  std::string title;
  std::string url;
};

class BookmarksService {
 public:
  void Add(const std::string& title, const std::string& url);
  const std::vector<Bookmark>& items() const;

 private:
  std::vector<Bookmark> items_;
};

}  // namespace browser::bookmarks
