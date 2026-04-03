# Milestones

## M0: Architecture, Scaffold, Build Instructions

### Scope

- architecture docs and ADR
- repo scaffold
- CMake build
- mock browser-engine mode
- native shell abstraction
- test harness for core services

### Acceptance Criteria

- repository tree matches the documented layout
- app target configures with CMake without requiring CEF
- tests compile without CEF
- build and local setup instructions are documented

## M1: Boot A Browser Window That Can Load URLs

### Scope

- CEF bootstrap
- single-window browser host
- omnibox/address parsing
- back, forward, reload, stop
- custom app name and about surface

### Acceptance Criteria

- a local build with CEF opens a native window
- user can enter a URL and navigate
- navigation controls work for a loaded page

## M2: Tabbed Browsing And Navigation Controls

### Scope

- multi-tab model with one browser instance per tab
- active tab switching
- new tab page
- session restore metadata

### Acceptance Criteria

- user can create, switch, and close tabs
- each tab maintains an independent browser instance
- active tab navigation state updates the shell
- previous session tabs can be restored after restart

## M3: Bookmarks, History, Downloads

### Scope

- bookmark CRUD
- history capture
- download tracking and manager surface

### Acceptance Criteria

- visited pages are recorded in history
- bookmarks persist across launches
- downloads appear in the manager and persist metadata

## M4: Settings, Profiles, Private Mode

### Scope

- persisted settings store
- basic profile selection
- private/incognito window profile overlay

### Acceptance Criteria

- settings persist between launches
- private mode uses isolated non-persistent state
- profile directories remain separated

## M5: Packaging, CI, Crash Handling, Polish

### Scope

- Windows and macOS packaging docs/scripts
- CI verification
- crash logging/reporting hook integration
- release notes and operational polish

### Acceptance Criteria

- repo includes packaging instructions and CI configuration
- crash/log hooks are wired for later backend integration
- MVP documentation is complete and current
