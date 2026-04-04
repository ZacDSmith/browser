# <Browser>

`<Browser>` is a Chromium-based desktop browser MVP built with a thin native C++ host and a CEF-first architecture. The project is optimized for a solo developer or very small team that wants a maintainable path to a usable desktop browser without taking on full Chromium fork maintenance on day one.

## Status

Current state:

- CEF-backed desktop browsing is working on Windows
- multi-tab browsing is working
- address bar / omnibox, back, forward, reload, and stop are working
- internal new-tab page is implemented
- visible history, downloads, bookmarks, and settings surfaces are implemented
- private-window launch flow is implemented
- mock mode and automated tests are available for fast local development without CEF

Still intentionally rough:

- Windows UI is thin and functional, not polished
- bookmarks, history, and downloads are MVP surfaces, not final product UX
- session/crash recovery, packaging, CI hardening, and crash-reporting polish are still in later milestones
- macOS and Linux shells are not complete yet

## Why CEF

The initial base is CEF because it gives us Chromium rendering, the expected multi-process model, and a much smaller maintenance burden than a raw Chromium fork. The engine boundary is intentionally narrow so product/UI code stays isolated from the browser embedding layer.

See:

- `docs/adr/0001-browser-base.md`
- `docs/architecture.md`

## What Works Today

- single-window desktop browser shell
- multi-tab support
- URL entry and search-style omnibox normalization
- back / forward / reload / stop
- internal new-tab page
- bookmarks panel
- history panel
- downloads panel
- settings panel with startup URL persistence
- visible private-window launch flow
- profile/private-mode state surfaced in settings
- mock engine path for non-CEF builds
- lightweight automated test harness

## Repository Layout

```text
.
|-- CMakeLists.txt
|-- README.md
|-- browser
|   |-- app
|   |-- bookmarks
|   |-- downloads
|   |-- history
|   |-- navigation
|   |-- profiles
|   |-- settings
|   |-- tabs
|   `-- window
|-- ci
|-- docs
|   |-- adr
|   |-- architecture.md
|   |-- build.md
|   |-- milestones.md
|   |-- risk-register.md
|   |-- threat-model.md
|   `-- phase-2-backlog.md
|-- platform
|   |-- mac
|   |-- shared
|   `-- windows
|-- tests
|-- third_party
`-- tools
```

## Build

Mock mode, no CEF required:

```powershell
cmake -S . -B out/build
cmake --build out/build --config Debug
ctest --test-dir out/build --output-on-failure -C Debug
```

CEF mode:

```powershell
cmake -S . -B out/build-cef -DENABLE_CEF=ON -DCEF_ROOT=third_party/cef
cmake --build out/build-cef --config Debug
```

Run:

```powershell
.\out\build-cef\Debug\browser_shell.exe
```

More detail:

- `docs/build.md`

## Tests

The repo includes a lightweight native test binary that covers:

- app config parsing
- navigation normalization
- tabs
- bookmarks
- settings persistence
- history dedupe
- downloads tracking
- private-mode isolation
- window-controller flows

Run:

```powershell
.\out\build\Debug\browser_tests.exe
```

## Roadmap

- `M0`: architecture, scaffold, build, test harness
- `M1`: real CEF browser window and navigation
- `M2`: tabbed browsing and new-tab flow
- `M3`: visible bookmarks, history, downloads surfaces
- `M4`: visible settings and private-mode flow
- `M5`: packaging, CI, crash/logging polish

See:

- `docs/milestones.md`
- `docs/risk-register.md`
- `docs/threat-model.md`
- `docs/phase-2-backlog.md`

## Constraints

- CEF is not vendored in the repository because the SDK is large and platform-specific.
- Features that depend on Google services or API keys are out of MVP scope for now, including sync, Safe Browsing integration, Translate integration, and other Google-backed browser services.
- This project currently prioritizes Windows first, macOS second, Linux later.

## Current Focus

The codebase is now at the point where the next major work is:

- completing the rest of `M4` profile/private-state polish
- or moving into `M5` packaging, CI, and crash/logging hooks
