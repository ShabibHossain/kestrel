# Gecko on Linux: integration research

Status: **research only**. No Gecko rendering path ships in Kestrel 0.1.0.
`engines/gecko` contains an unavailable adapter with an explicit reason so the
capability model and UI can be exercised honestly. This document records why,
and what a future spike would have to prove.

## 1. The core finding

Qt WebEngine embeds Chromium. It cannot host Gecko. There is no supported,
stable, general-purpose Gecko embedding API on Linux comparable to Qt WebEngine
or WebKitGTK.

Mozilla's supported Gecko embedding product is **GeckoView**, which targets
Android. Desktop Firefox does not expose a supported embedding library for
third-party Linux applications. The historical embedding stack (Gecko SDK,
XULRunner, `libxul` embedding, embedlite/qtmozembed used by Sailfish) is either
removed, unmaintained, or tied to obsolete Gecko branches. Depending on it
would create a permanent security-maintenance problem: an embedded old Gecko
cannot track Firefox security releases without carrying a browser-sized fork.

Therefore:

- We must not claim "dual engine" by linking an abandoned library.
- We must not build the Gecko path into the default process.
- We can design the adapter, capability contract, and profile separation now.

## 2. Options evaluated

### A. Link `libxul` / use historical embedding API

**Verdict: rejected.**

- No supported desktop embedding ABI.
- `libxul` is an internal Firefox component, not a stable third-party API.
- The old embedding API was removed; surviving examples target ancient Gecko.
- Security updates would require rebuilding and shipping a Firefox-sized
  dependency, including its sandbox, GPU, media and network stacks.
- Distribution packaging and ABI churn would be unmanageable for a small team.

### B. Build a custom Firefox-based shell (fork Firefox chrome)

**Verdict: technically possible, strategically rejected for now.**

Mozilla's own source tree can build a browser application. A fork could replace
the chrome with Kestrel UI, but:

- The chrome is XUL/JS and not Qt Quick; integrating it means either a second
  UI toolkit or a major port.
- Every Firefox release becomes a merge and security-response burden.
- The browser core would not share Kestrel's C++/QML architecture.
- It would be a different product, not an adapter behind `IBrowserEngine`.

This is a multi-year platform effort, not an integration task.

### C. Out-of-process Gecko controlled by remote protocol (recommended spike)

Run a Gecko-based browser process (a pinned Firefox ESR or a purpose-built
Gecko shell) alongside Kestrel and control it through a documented automation
protocol: Marionette or WebDriver BiDi. Render its native window inside the
Kestrel window if the platform permits.

What the protocol can do well:

- navigate, back/forward, reload
- execute JavaScript and receive results
- read URL/title and many DOM/network events
- download configuration
- profile selection (separate `-profile` directory)

What it does not solve:

- **No chrome protocol.** The Gecko window contains its own browser UI. Hiding
  it and driving only content still leaves Gecko's process/window model outside
  Kestrel's tabs. A dedicated content-only Gecko shell would need Firefox
  changes.
- **Window embedding is platform-specific.** On X11, a foreign window can be
  reparented (`QWindow::fromWinId`, XEmbed-style); focus, input, DPI, and
  stacking are fragile. On Wayland there is no general protocol for embedding
  another application's surface into a Qt Quick scene without a compositor
  extension. Qt Quick cannot texture a foreign Wayland surface.
- **Sandbox boundaries.** The Gecko process has its own sandbox; Kestrel cannot
  claim Chromium-equivalent isolation or unify permissions. Cross-process
  permission prompts and downloads must be brokered.
- **Lifecycle and crash recovery** must be designed independently.
- **Security updates** still require shipping and updating a Firefox build.

A successful spike must demonstrate, on both X11 and Wayland:

1. content-only presentation without Gecko chrome,
2. per-tab process/window management,
3. bidirectional navigation/event bridge with no race or deadlock,
4. downloads and permissions brokered by Kestrel,
5. clean crash isolation and profile separation,
6. a security-update story.

Only then would `GeckoEngine` implement capabilities.

### D. Embed WebKitGTK and call it "Gecko"

**Verdict: rejected.** WebKitGTK is a capable engine, but it is not Gecko. It
would be dishonest to label it so. It remains a candidate for a future *third*
adapter if engine plurality is the actual goal.

### E. Servo

**Verdict: not Gecko.** Servo is an independent Rust engine with a different
feature/security profile. It is not a drop-in Gecko replacement.

## 3. Adapter shape if a viable path appears

The existing contract already accommodates it:

```
EngineManager
  ├─ ChromiumEngine  (available, default)
  └─ GeckoEngine     (unavailable: no supported embedding path)
```

A future `GeckoEngine` must:

- implement `IBrowserEngine::isAvailable()` with a machine-readable reason;
- initialize against a Kestrel-owned profile directory, never the user's
  Firefox profile;
- advertise only capabilities it truly provides (via `EngineCapabilities`);
- create `IBrowserPage` objects with the same normalized signals;
- broker downloads and permissions through Kestrel services;
- expose no raw engine object to QML;
- remain process-isolated and sandboxed;
- fail closed if the remote process is absent or the protocol version is
  incompatible.

The UI must already work when capabilities are missing. Kestrel's toolbar
queries the active engine's capability map rather than assuming Chromium.

## 4. Security notes for a remote-protocol adapter

- Bind automation endpoints to loopback only, with a random per-launch token.
- Never expose the remote debugging port on all interfaces.
- Treat automation responses as untrusted input.
- Keep Gecko profiles disjoint from Kestrel's SQLite database except through
  explicit, validated services.
- Do not share cookies or credentials between engines.
- Do not inject Kestrel privileged JS into page worlds.
- Do not disable Gecko's sandbox or site isolation to make embedding easier.

## 5. Decision

For 0.1.0 and the current roadmap, Kestrel ships Chromium only. `GeckoEngine`
is a real but unavailable adapter: it reports `available=false` and the reason
above. No Gecko binary, protocol, or mock content is silently substituted.

Next actionable research item (Phase 4): prototype option C with a pinned
content-only Firefox build on X11, behind a compile-time flag, and publish a
measurement report before any production claim.
