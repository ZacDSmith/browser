#include "browser/app/app_config.h"
#include "browser/app/browser_application.h"

int main(int argc, char** argv) {
  browser::app::BrowserApplication app(browser::app::ParseCommandLine(argc, argv));
  return app.Run();
}
