# <Browser>

`<Browser>` is a Chromium-based desktop browser scaffold optimized for a small team shipping a maintainable MVP on Windows and macOS first. The initial architecture prefers CEF so we can ship a usable browser shell without taking on the full operational burden of a raw Chromium fork.

## Architecture Summary

- Base: CEF-backed native host with a narrow browser-engine adapter layer in `platform/shared`.
- UI: thin native window shell first, with browser UI code isolated from engine integration code.
- State: explicit services for tabs, navigation, settings, downloads, bookmarks, history, and profiles.
- Branding: app identity, about text, icons, and product strings are centralized so later customization does not require touching engine code.
- Delivery strategy: compile and run every milestone, even before CEF is present, via a `mock` browser engine path.

## Milestone Plan

- `M0`: architecture docs, repo scaffold, build instructions, test harness, mock shell.
- `M1`: CEF integration path, single-window navigation, omnibox, back/forward/reload/stop.
- `M2`: real per-tab browser instances, tab switching, crash session persistence, new tab page.
- `M3`: bookmarks, history, downloads manager, persistence.
- `M4`: settings UI, profile support, private mode, isolated state handling.
- `M5`: packaging, CI hardening, crash reporting hooks, logging polish.

## Repo Tree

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
|   `-- threat-model.md
|-- platform
|   |-- mac
|   |-- shared
|   `-- windows
|-- tests
|-- third_party
`-- tools
```

## First Files To Create

- `docs/architecture.md`
- `docs/adr/0001-browser-base.md`
- `docs/milestones.md`
- `docs/build.md`
- `CMakeLists.txt`
- `browser/app/main.cc`
- `browser/app/browser_application.{h,cc}`
- `platform/shared/browser_engine.{h,cc}`
- `platform/windows/native_window.{h,cc}`
- `tests/test_main.cc`

## First Milestone Scope

This scaffold completes `M0`, completes `M1`, and has active `M2` groundwork in place. It gives us a documented architecture, a buildable native shell, a browser-engine abstraction, persistence-oriented core services, a working CEF-backed browser window, and real per-tab browser host plumbing. A local CEF binary distribution is still required under `third_party/cef` before Chromium content can be hosted.

## Constraints And Assumptions

- CEF is not vendored into this repo yet because the SDK is large and platform-specific.
- The default build uses a mock engine so contributors can compile the host app and tests without first downloading CEF.
- Google API-backed features like Safe Browsing, sign-in sync, Translate, geolocation provider integration, and Chromium services tied to Google keys are out of MVP scope and called out explicitly in docs.

See [architecture.md](/c:/Users/Ratfi/OneDrive/Desktop/Coding%20Ventures/browser/docs/architecture.md), [milestones.md](/c:/Users/Ratfi/OneDrive/Desktop/Coding%20Ventures/browser/docs/milestones.md), and [build.md](/c:/Users/Ratfi/OneDrive/Desktop/Coding%20Ventures/browser/docs/build.md) for the working plan.
See [phase-2-backlog.md](/c:/Users/Ratfi/OneDrive/Desktop/Coding%20Ventures/browser/docs/phase-2-backlog.md) for deliberately deferred features.
