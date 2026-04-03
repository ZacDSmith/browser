#pragma once

#include <memory>

#include "platform/shared/browser_engine.h"

namespace platform::shared {

std::unique_ptr<IBrowserEngine> CreateCefBrowserEngine(const browser::app::AppConfig& config);

}  // namespace platform::shared
