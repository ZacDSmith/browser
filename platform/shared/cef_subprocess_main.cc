#if defined(BROWSER_ENABLE_CEF)

#include <windows.h>

#include "include/cef_app.h"

int APIENTRY wWinMain(HINSTANCE instance, HINSTANCE, wchar_t*, int) {
  CefMainArgs main_args(instance);
  return CefExecuteProcess(main_args, nullptr, nullptr);
}

#endif
