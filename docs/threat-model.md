# Threat Model

## Scope

This document covers MVP threats for a Chromium-based desktop browser host using CEF.

## Assets

- profile data
- browsing history
- bookmarks
- download metadata
- session restore state
- settings

## Trust Boundaries

- native browser process to renderer/gpu/utility subprocesses
- normal profile storage to private-mode ephemeral storage
- downloaded content to local filesystem
- local crash/log artifacts to future reporting hooks

## Primary Threats

### Private Mode Data Leakage

- Threat: private window activity persists into normal profile storage.
- Control: route private windows through isolated in-memory or temp-backed profile services and skip persistence on shutdown.

### Session Restore Exposes Sensitive Content

- Threat: crash recovery restores private or sensitive sessions unexpectedly.
- Control: never persist private sessions and tag restore records by profile type.

### Unsafe Download Handling

- Threat: downloaded files are opened or trusted too early.
- Control: MVP tracks metadata only, defers advanced reputation systems, and requires explicit user action for file opening later.

### Excessive Privilege In Native Host

- Threat: browser process owns too much logic or platform-specific attack surface.
- Control: keep native shell thin and rely on Chromium/CEF sandboxed subprocess expectations.

### Crash Logs Leak Sensitive Data

- Threat: logs or crash dumps capture URLs or user data.
- Control: add structured logging policy early, scrub sensitive values, and leave reporting backend disabled by default until reviewed.

## Deferred Controls

- Safe Browsing integration
- site isolation customization beyond Chromium defaults
- enterprise policy engine
- sync/account threat surfaces
