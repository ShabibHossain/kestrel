# Kestrel development log

Last updated: 2026-12-14
Current milestone: **0.1.0 "Fledgling" — first functional slice, verified and packaged**

## Completed and verified in this milestone

### Foundation
- [x] Environment inspection (Arch Linux, Qt 6.12.1, Qt WebEngine 6.140.0,
      GCC 16.2.1, Ninja 1.13.2; CMake bootstrapped locally because the host
      lacked it)
- [x] CMake project with separate core/services/engines/customization/UI/test
      targets (`kestrel_core` static library plus `kestrel` executable)
- [x] C++20 application bootstrap with Qt WebEngine initialization ordering
- [x] QML application shell with a custom frameless window
- [x] Engine-neutral `IBrowserEngine` / `IBrowserPage` contract
- [x] Chromium adapter using a documented QML bridge (no private APIs)
- [x] Gecko adapter stub that reports unavailable with a documented reason
- [x] SQLite storage with transactional migrations
- [x] Profile-scoped data directories
- [x] Architecture, Gecko research, and design-system documents

### Functional browser
- [x] Real Chromium page rendering per tab. Verified under Xvfb: example.com
      and qt.io rendered, titles and favicons propagated to the tab strip.
- [x] Tab create/close/select with a custom tab strip. Ctrl+T, Ctrl+W,
      Ctrl+Tab/Ctrl+Shift+Tab and index-based switching work.
- [x] Address bar with URL/search classification. Typed `example.com` and
      `https://…` navigate; multi-word input becomes a search.
- [x] Back/forward/reload/stop/zoom commands (engine-neutral page API).
- [x] History recording and browsing. Verified: visited page appears in the
      library History tab.
- [x] Bookmarks with star toggle and library list. Verified: star adds the
      page and the library shows it.
- [x] Downloads service with sanitized names, collision handling, progress and
      SQLite persistence. UI panel exists; a full download round-trip has not
      yet been exercised end to end.
- [x] Session save/restore. Verified: quit with Ctrl+Q, restart with the same
      data directory, previous tab and URL restored and loaded.
- [x] Switchable search engines. Bundled DuckDuckGo, Startpage, Wikipedia,
      Google and Bing come from `data/defaults/search-providers.json`; the
      active engine is persisted per profile and drives both address-bar
      search and the start page. The toolbar chip opens a provider picker and
      each profile can add or remove custom engines, stored in
      `<profile>/search-providers.json` and validated before use.
- [x] Custom start page (QML, not a web page), with recent history.
- [x] Keyboard shortcuts (Ctrl+L, Ctrl+T, Ctrl+W, Ctrl+R/F5, Ctrl+D,
      Ctrl+Shift+B, Ctrl+, Ctrl+Q, Alt+Left/Right, Ctrl+Tab/Ctrl+Shift+Tab,
      zoom).
- [x] Theme selection and persistence. Verified: switching to Midnight updates
      the interface live and survives a restart.
- [x] Settings dialog with Appearance, Browsing, Privacy, Profiles and Engines
      pages. Appearance changes (theme, accent, layout, motion) are live.
- [x] Window/session state is kept in the profile database.

### Customization
- [x] Theme engine with JSON validation, user overrides, and runtime-derived
      accent colors (including a valid translucent `accentSoft`)
- [x] Layout engine with validated region manifests and live switching
- [x] Motion engine with a master switch, reduce-motion mode, a clamped speed
      multiplier (0.5–2.0), independent per-category switches for tabs, panels,
      menus and hover feedback, and custom curves/springs from theme data. All
      switches alter runtime durations, not just stored settings; the settings
      page includes a live preview.
- [x] Custom accent colour selection through the platform colour dialog,
      persisted through the existing `accentColor` setting.
- [x] Component registry with an origin allow-list
- [x] Four bundled themes and four bundled layouts
- [x] All shell colors/radii/typography come from theme tokens in QML

### Tests
- [x] `tst_addressresolver` — URL vs search classification, scheme rejection,
      host:port handling, internal new-tab address
- [x] `tst_settings` — schema defaults, type/range/pattern validation,
      persistence and change signals
- [x] `tst_customization` — bundled theme/layout loading, switching, derived
      accent tokens, rejection of invalid user data, and motion category,
      speed and reduce-motion behaviour
- [x] `tst_search` — bundled provider loading, active-provider selection and
      resolution, custom-engine add/persist/reload/remove, invalid-engine and
      bundled-engine protection
- [x] `tst_tabs` — tab lifecycle, reordering, closing rules, session round-trip
      with a fake engine
- [x] All five suites pass under CTest (`QT_QPA_PLATFORM=offscreen`)

### Packaging and documentation
- [x] Desktop entry, scalable icon, and hicolor PNG sizes installed by CMake
- [x] Per-user install to `~/.local` verified (`kestrel --version` from the
      installed binary)
- [x] `INSTALL.md` with distro prerequisites, build/test/install/uninstall,
      data locations and troubleshooting
- [x] `CHANGELOG.md` for the 0.1.0 milestone
- [x] `CONTRIBUTING.md` with layout, style, tests and security rules
- [x] `docs/PLUGIN-API.md` written as an explicit specification, marked
      not implemented
- [x] Screenshots checked into `docs/images/`
- [x] Architecture: corrected profile database name (`kestrel.db`) and
      documented the `LayoutManager` QML name

## Known incomplete / intentionally deferred

- Gecko rendering is not implemented. `GeckoEngine` reports unavailable on
  Linux; see `docs/GECKO-RESEARCH.md`.
- Plugin runtime, public JS API, plugin permissions, developer console and
  marketplace are **not implemented**. No fake plugin execution is exposed.
- Workspaces (named tab sets) are not implemented.
- Profiles exist in the data model and the settings UI lists them, but creating
  or switching profiles requires a restart flow that is not wired yet.
- Tab reordering exists in the model but is not wired to drag-and-drop in the
  strip.
- No custom web-content context menu yet.
- Site permission prompts are not wired to the product UI yet. Chromium
  permissions are not auto-granted; the adapter forwards requests.
- Downloads are implemented in the service and panel but need an end-to-end
  test with a real download.
- Tabs are not suspended/frozen; every tab keeps a live page.
- Zoom is per-page and not persisted per origin yet.
- Accessibility labels and keyboard focus traversal need a dedicated pass.
- Crash reporting, updater, spellcheck dictionary management, and media
  indicators are not implemented.
- No automated WebEngine integration test yet; rendering is verified manually
  under Xvfb.
- No screenshot/smoke-test command-line mode yet.

## Next concrete tasks (ordered)

1. **Download round-trip test** against a local HTTP server; verify sanitized
   names, collision handling, cancellation, and persistence.
2. **Permission broker + prompt UI.** Wire `permissionRequested` to
   `PermissionManager`, store per-origin decisions, test grant/deny persistence.
3. **Context menu.** Engine-neutral request wrapper and a custom QML menu with
   only actions the active engine supports.
4. **Profile management UI.** Create/rename/switch with an explicit restart and
   per-profile isolation tests.
5. **Plugin runtime skeleton with real sandboxing.** Manifest validation,
   disabled by default, QJSEngine facade with read-only tab snapshots, permission
   checks at the C++ boundary.
6. **WebEngine integration test** under Xvfb: real page load, title
   propagation, JS round-trip.
7. **Tab drag reorder and overflow polish.**
8. **Accessibility and reduced-motion portal integration.**
9. **Gecko spike** per the Phase 4 research plan, behind a build flag and never
   in the default build.

## Build/run notes

- CMake used for this environment was bootstrapped under `.tools/` because the
  host image does not package `cmake`. Use any CMake ≥ 3.22.
- The app is a normal user process; never run it as root and never pass
  `--no-sandbox`.
- Configure and build:
  `cmake -S kestrel -B kestrel/build -G Ninja -DKESTREL_BUILD_TESTS=ON`
  followed by `cmake --build kestrel/build`.
- Isolated run: `./build/kestrel --data-root ./run-data`
  (or `KESTREL_DATA_DIR=./run-data ./build/kestrel`).
- Version/help: `./build/kestrel --version`, `./build/kestrel --help`.
- Tests: `ctest --test-dir kestrel/build --output-on-failure`.
- Install: `cmake --install kestrel/build --prefix "$HOME/.local"`, then
  `update-desktop-database "$HOME/.local/share/applications"`.
- Manual UI verification was done on Xvfb `:99` with screenshots; the host
  display `:0` is also available.
- Screenshots for the README were cropped from the verified Xvfb runs and
  stored in `docs/images/`.
