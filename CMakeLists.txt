cmake_minimum_required(VERSION 3.25)

project(BrowserShell VERSION 0.1.0 LANGUAGES CXX)

option(ENABLE_CEF "Build with Chromium Embedded Framework integration" OFF)
set(CEF_ROOT "${CMAKE_SOURCE_DIR}/third_party/cef" CACHE PATH "Path to the CEF binary distribution")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)

add_library(browser_core
  browser/app/app_config.cc
  browser/app/browser_application.cc
  browser/bookmarks/bookmarks_service.cc
  browser/downloads/downloads_service.cc
  browser/history/history_service.cc
  browser/navigation/internal_pages.cc
  browser/navigation/navigation_controller.cc
  browser/profiles/profile_manager.cc
  browser/settings/settings_store.cc
  browser/tabs/tab_controller.cc
  browser/window/window_controller.cc
  platform/shared/browser_engine.cc
  platform/shared/cef_browser_engine.cc
  platform/shared/cef_bootstrap.cc
)

target_include_directories(browser_core PUBLIC ${CMAKE_SOURCE_DIR})

target_compile_definitions(browser_core
  PUBLIC
    $<$<BOOL:${ENABLE_CEF}>:BROWSER_ENABLE_CEF=1>
    NOMINMAX
    WIN32_LEAN_AND_MEAN
)

if(ENABLE_CEF)
  if(NOT EXISTS "${CEF_ROOT}/include/cef_app.h")
    message(FATAL_ERROR "ENABLE_CEF=ON but ${CEF_ROOT}/include/cef_app.h was not found")
  endif()

  if(NOT EXISTS "${CEF_ROOT}/Release/libcef.lib")
    message(FATAL_ERROR "ENABLE_CEF=ON but ${CEF_ROOT}/Release/libcef.lib was not found")
  endif()

  set(CEF_ROOT "${CEF_ROOT}")
  set(CEF_RUNTIME_LIBRARY_FLAG "/MD" CACHE STRING "Use the shared MSVC runtime for CEF wrapper" FORCE)
  list(APPEND CMAKE_MODULE_PATH "${CEF_ROOT}/cmake")
  find_package(CEF REQUIRED)
  add_subdirectory("${CEF_ROOT}/libcef_dll" "${CMAKE_BINARY_DIR}/cef_wrapper")

  target_include_directories(browser_core PUBLIC ${CEF_ROOT})
  target_link_libraries(browser_core PUBLIC "${CEF_ROOT}/Release/libcef.lib" libcef_dll_wrapper)
endif()

if(WIN32)
  target_sources(browser_core PRIVATE platform/windows/native_window.cc)
  target_link_libraries(browser_core PUBLIC user32 gdi32 comctl32 shell32)
else()
  target_sources(browser_core PRIVATE platform/shared/native_window_stub.cc)
endif()

add_executable(browser_shell browser/app/main.cc)
target_link_libraries(browser_shell PRIVATE browser_core)

if(WIN32 AND ENABLE_CEF)
  add_executable(browser_subprocess WIN32 platform/shared/cef_subprocess_main.cc)
  target_include_directories(browser_subprocess PRIVATE ${CMAKE_SOURCE_DIR} ${CEF_ROOT})
  target_compile_definitions(browser_subprocess PRIVATE BROWSER_ENABLE_CEF=1 NOMINMAX WIN32_LEAN_AND_MEAN)
  target_link_libraries(browser_subprocess PRIVATE "${CEF_ROOT}/Release/libcef.lib" libcef_dll_wrapper)
endif()

if(WIN32 AND ENABLE_CEF)
  add_custom_command(TARGET browser_shell POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${CEF_ROOT}/Release/libcef.dll"
      "$<TARGET_FILE_DIR:browser_shell>/libcef.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${CEF_ROOT}/Release/chrome_elf.dll"
      "$<TARGET_FILE_DIR:browser_shell>/chrome_elf.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${CEF_ROOT}/Release/v8_context_snapshot.bin"
      "$<TARGET_FILE_DIR:browser_shell>/v8_context_snapshot.bin"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${CEF_ROOT}/Release/d3dcompiler_47.dll"
      "$<TARGET_FILE_DIR:browser_shell>/d3dcompiler_47.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${CEF_ROOT}/Release/dxcompiler.dll"
      "$<TARGET_FILE_DIR:browser_shell>/dxcompiler.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${CEF_ROOT}/Release/dxil.dll"
      "$<TARGET_FILE_DIR:browser_shell>/dxil.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${CEF_ROOT}/Release/libEGL.dll"
      "$<TARGET_FILE_DIR:browser_shell>/libEGL.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${CEF_ROOT}/Release/libGLESv2.dll"
      "$<TARGET_FILE_DIR:browser_shell>/libGLESv2.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${CEF_ROOT}/Release/vk_swiftshader.dll"
      "$<TARGET_FILE_DIR:browser_shell>/vk_swiftshader.dll"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${CEF_ROOT}/Release/vk_swiftshader_icd.json"
      "$<TARGET_FILE_DIR:browser_shell>/vk_swiftshader_icd.json"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${CEF_ROOT}/Release/vulkan-1.dll"
      "$<TARGET_FILE_DIR:browser_shell>/vulkan-1.dll")

  if(TARGET browser_subprocess)
    add_custom_command(TARGET browser_subprocess POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CEF_ROOT}/Release/libcef.dll"
        "$<TARGET_FILE_DIR:browser_subprocess>/libcef.dll"
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CEF_ROOT}/Release/chrome_elf.dll"
        "$<TARGET_FILE_DIR:browser_subprocess>/chrome_elf.dll"
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CEF_ROOT}/Release/v8_context_snapshot.bin"
        "$<TARGET_FILE_DIR:browser_subprocess>/v8_context_snapshot.bin"
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CEF_ROOT}/Release/d3dcompiler_47.dll"
        "$<TARGET_FILE_DIR:browser_subprocess>/d3dcompiler_47.dll"
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CEF_ROOT}/Release/dxcompiler.dll"
        "$<TARGET_FILE_DIR:browser_subprocess>/dxcompiler.dll"
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CEF_ROOT}/Release/dxil.dll"
        "$<TARGET_FILE_DIR:browser_subprocess>/dxil.dll"
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CEF_ROOT}/Release/libEGL.dll"
        "$<TARGET_FILE_DIR:browser_subprocess>/libEGL.dll"
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CEF_ROOT}/Release/libGLESv2.dll"
        "$<TARGET_FILE_DIR:browser_subprocess>/libGLESv2.dll"
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CEF_ROOT}/Release/vk_swiftshader.dll"
        "$<TARGET_FILE_DIR:browser_subprocess>/vk_swiftshader.dll"
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CEF_ROOT}/Release/vk_swiftshader_icd.json"
        "$<TARGET_FILE_DIR:browser_subprocess>/vk_swiftshader_icd.json"
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CEF_ROOT}/Release/vulkan-1.dll"
        "$<TARGET_FILE_DIR:browser_subprocess>/vulkan-1.dll")
  endif()

  add_custom_command(TARGET browser_shell POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
      "${CEF_ROOT}/Resources"
      "$<TARGET_FILE_DIR:browser_shell>")

  if(EXISTS "${CEF_ROOT}/Release/locales")
    add_custom_command(TARGET browser_shell POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CEF_ROOT}/Release/locales"
        "$<TARGET_FILE_DIR:browser_shell>/locales")
  elseif(EXISTS "${CEF_ROOT}/Resources/locales")
    add_custom_command(TARGET browser_shell POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CEF_ROOT}/Resources/locales"
        "$<TARGET_FILE_DIR:browser_shell>/locales")
  endif()
endif()

if(BUILD_TESTING)
  add_executable(browser_tests
    tests/test_main.cc
    tests/app_config_tests.cc
    tests/navigation_tests.cc
    tests/tabs_tests.cc
    tests/bookmarks_tests.cc
    tests/settings_tests.cc
    tests/downloads_tests.cc
    tests/history_tests.cc
    tests/private_mode_tests.cc
    tests/window_controller_tests.cc
  )
  target_link_libraries(browser_tests PRIVATE browser_core)
  add_test(NAME browser_tests COMMAND browser_tests)
endif()
