# Architecture Overview

## Goals

- Ship a usable desktop MVP quickly.
- Preserve a maintainable codebase for a solo developer or very small team.
- Keep browser UI and engine integration loosely coupled.
- Optimize for Windows and macOS first, with Linux added after the architecture proves stable.

## Why CEF First

CEF gives us Chromium rendering, process model expectations, and embedding primitives without requiring us to own the full Chromium fork lifecycle. That sharply reduces maintenance cost for the MVP while still leaving room to evolve product surfaces above the engine boundary.

The architecture therefore separates:

- `browser/*`: product-facing browser behavior and app-level services.
- `platform/shared/*`: engine adapter contracts and cross-platform bootstrapping.
- `platform/windows/*` and `platform/mac/*`: thin native windowing and packaging hooks.

## Layering

```text
+--------------------------------------------------------------+
| Product Layer                                                |
| window | tabs | navigation | settings | downloads | profiles |
+--------------------------------------------------------------+
| App Layer                                                    |
| app config | lifecycle | branding | session restore          |
+--------------------------------------------------------------+
| Engine Adapter Layer                                         |
| browser engine interface | CEF bootstrap | crash/log hooks   |
+--------------------------------------------------------------+
| Platform Layer                                               |
| Win32 shell | Cocoa shell | subprocess entry points          |
+--------------------------------------------------------------+
```

## Core Modules

### `browser/app`

- Owns startup, shutdown, branding, and top-level dependency wiring.
- Chooses profile mode and creates the main window controller.
- Hosts crash-recovery state and product-surface customization hooks.

### `browser/window`

- Coordinates native shell controls and content host placement.
- Receives user actions from the native window and forwards them to tabs and navigation controllers.
- Avoids direct dependency on CEF types.

### `browser/tabs`

- Owns tab models, active-tab switching, tab creation, closure, and restore metadata.
- Treats each tab as a product object independent from the underlying render host.

### `browser/navigation`

- Normalizes omnibox input into navigable URLs.
- Owns back/forward/reload/stop commands routed to the active tab’s engine instance.

### `browser/settings`

- Provides persisted key-value settings with explicit defaults.
- Isolated from profile storage so private mode can overlay non-persistent state.

### `browser/downloads`, `browser/bookmarks`, `browser/history`, `browser/profiles`

- Each area exposes a narrow service API with local persistence hooks.
- Each service is designed to gain a richer UI later without changing its contract surface.

### `platform/shared`

- Defines `IBrowserEngine`, engine factory logic, and CEF bootstrap hooks.
- Contains stubbed crash reporting and logging extension points.
- Owns the boundary where future migration from CEF to a deeper Chromium fork would happen.

## Runtime Modes

- `mock` mode: default for contributors and CI without CEF artifacts. Compiles the app and exercises architecture seams.
- `cef` mode: enabled when `ENABLE_CEF=ON` and a valid CEF SDK is placed in `third_party/cef`.

## Branding Isolation

All product identity lives in configuration and resource seams:

- app name
- company/publisher strings
- about text
- icon paths
- default profile paths

This keeps rebranding work from leaking into browser-core or engine code.

## Sandboxing And Process Model

The design assumes Chromium/CEF’s multi-process model:

- browser process hosts app services and native UI
- renderer/gpu/utility subprocesses are launched through CEF conventions
- profile storage is separated by profile and private-session mode

The scaffold includes hooks for subprocess bootstrapping and crash reporting, even where implementation is initially stubbed.

## When To Graduate Beyond CEF

We should stay on CEF unless one or more of these becomes true:

- We need engine-level features that CEF cannot expose or exposes too late.
- We need deep customization of Chromium UI/services below the embedding boundary.
- We need extension-system behavior that depends on maintaining Chromium browser-layer code directly.
- We need release cadence or patch ownership that CEF becomes a bottleneck for.
- We have team capacity to absorb fork maintenance, security patch merges, and platform release engineering.

Until then, CEF remains the lower-maintenance default.

## Known MVP Exclusions Requiring Nontrivial Service Integration

- Chrome/Google account sync
- Safe Browsing backend integration
- Translate service integration
- Extension marketplace
- Google API key-backed Chromium services
- Crash telemetry ingestion backend
