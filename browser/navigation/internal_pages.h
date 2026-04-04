#pragma once

#include <string>

namespace browser::navigation {

constexpr const char kNewTabUrl[] = "browser://newtab";

bool IsNewTabUrl(const std::string& url);
std::string GetNewTabDataUrl();
std::string ResolveEngineUrl(const std::string& url);

}  // namespace browser::navigation
