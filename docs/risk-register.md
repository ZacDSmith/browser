# Risk Register

## High Risks

### CEF Distribution And Upgrade Friction

- Risk: CEF binaries are large and platform/version specific.
- Impact: onboarding friction, CI complexity, delayed upgrades.
- Mitigation: keep CEF outside source control, document exact version contract, support mock mode in CI.

### Thin Native UI Drift Across Platforms

- Risk: Win32 and Cocoa shells diverge in behavior.
- Impact: increased maintenance and inconsistent UX.
- Mitigation: centralize browser behavior in shared controllers and keep platform code narrowly focused on window plumbing.

### Session Restore And Profile Isolation Bugs

- Risk: crash recovery or private mode leaks state into normal profiles.
- Impact: data loss or privacy regression.
- Mitigation: explicit profile boundaries, persistence tests, private-mode overlay design.

## Medium Risks

### Downloads Edge Cases

- Risk: interrupted downloads, dangerous file handling, duplicate paths.
- Impact: poor user trust and inconsistent behavior.
- Mitigation: metadata-first download service, explicit policies, later platform-specific hardening.

### Crash Reporting Scope Creep

- Risk: crash reporting backend integration expands MVP complexity.
- Impact: release delays.
- Mitigation: stub hook interfaces now, postpone backend vendor choice to M5.

### Packaging And Signing Complexity

- Risk: notarization, code signing, and installer work become blockers.
- Impact: delayed distribution.
- Mitigation: keep packaging scripts simple, add signing as documented release steps rather than hard-coded build dependencies.

## Low Risks

### Bookmark And History Schema Churn

- Risk: early persistence shapes change as UI matures.
- Impact: small migration work.
- Mitigation: start with simple explicit record formats and local migration versioning.
