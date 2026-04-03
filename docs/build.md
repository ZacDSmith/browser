# Build And Development

## Toolchain

- CMake 3.25+
- C++20 compiler
- Windows: Visual Studio 2022 or Build Tools with MSVC
- macOS: Xcode 15+ command line tools

## Modes

### Mock Mode

Default mode. Compiles the native host, service layer, and tests without requiring CEF artifacts.

```powershell
cmake -S . -B out/build
cmake --build out/build --config Debug
ctest --test-dir out/build --output-on-failure -C Debug
```

### CEF Mode

Place a compatible CEF binary distribution under `third_party/cef` and configure:

```powershell
cmake -S . -B out/build -DENABLE_CEF=ON -DCEF_ROOT=third_party/cef
cmake --build out/build --config Debug
```

Current status:

- the repo now includes a real thin native shell for mock mode
- a local CEF SDK is still required before Chromium content can be embedded
- the CEF path now expects a dedicated `browser_subprocess` helper executable on Windows
- until that SDK is present, `ENABLE_CEF=ON` should be treated as an integration step, not the default contributor path

Expected CEF layout:

```text
third_party/cef/
|-- include/
|   `-- cef_app.h
|-- Release/
|   |-- libcef.lib
|   |-- libcef.dll
|   `-- chrome_elf.dll
`-- Resources/
```

Current `M1` behavior:

- `browser_shell` exposes a real child host window for embedded Chromium content
- `browser_subprocess` is scaffolded for the CEF multi-process model
- build scripts will copy core CEF runtime assets beside the executable when the SDK is present
- Windows sandbox library integration is still deferred; the current CEF bootstrap is intended as the next runnable milestone, not the final hardening state

## Current Scaffold Output

- `browser_shell`: desktop host app
- `browser_tests`: lightweight test binary for shared services
- `browser_subprocess`: CEF helper executable when `ENABLE_CEF=ON`

## Local Workflow

1. Configure in mock mode.
2. Build and run tests.
3. Add the CEF SDK when starting `M1`.
4. Keep docs current whenever files or assumptions change.

## Notes

- The current scaffold intentionally avoids vendoring CEF.
- Features that depend on Google service integration are not part of the MVP.
