# ADR 0001: Use CEF As The Initial Chromium Base

- Status: Accepted
- Date: 2026-04-03

## Context

`<Browser>` needs to ship a desktop MVP with Chromium compatibility, a standard multi-process model, and enough flexibility to support branding, profiles, downloads, settings, and future product differentiation. The project is intended to be maintainable by a solo developer or very small team.

The main alternatives considered were:

1. Use CEF as the embedding layer on top of Chromium.
2. Fork Chromium browser-layer code directly.
3. Use Electron or another web-runtime stack.

## Decision

We will use CEF as the initial Chromium base for the MVP.

## Why This Decision Was Made

- CEF gives us Chromium rendering and process architecture without full Chromium fork maintenance.
- CEF fits a C++ native host layer and thin native UI strategy.
- The abstraction boundary can remain narrow enough that future graduation to a deeper Chromium fork stays possible.
- Shipping risk is lower because we can focus on browser product behavior rather than engine bring-up.

## Why Not A Raw Chromium Fork For MVP

- A Chromium fork materially increases maintenance burden, build complexity, patch merge work, and release engineering scope.
- Security updates and upstream rebases would become a major ongoing responsibility.
- The MVP feature set does not require modifying Chromium internals.

## Why Not Electron

- Electron would optimize for web UI velocity, not for a native C++ host.
- It adds product/runtime assumptions that are unnecessary for this browser architecture.
- It does not align with the requested long-term maintainability strategy around a native host layer.

## Consequences

### Positive

- Faster path to a working desktop browser MVP.
- Smaller maintenance surface for a small team.
- Cleaner ownership boundary between browser product code and engine integration.

### Negative

- Some Chromium browser-layer capabilities may be harder or impossible to reach through CEF.
- Upstream timing depends partly on CEF release cadence.
- Packaging and integration still require careful per-platform work.

## Graduation Criteria For A Deeper Chromium Fork

We revisit this decision if any of the following become persistent blockers:

- required engine/browser features are not exposed by CEF
- performance or stability work requires Chromium-internal changes
- product differentiation depends on services below the CEF embedding layer
- CEF cadence creates release or security risk
- team size and operational maturity are sufficient to sustain fork maintenance

## Implementation Notes

- Build the host app around an engine interface, not direct CEF calls in UI code.
- Keep app branding/resources isolated.
- Treat CEF SDK installation as an external dependency under `third_party/cef`.
