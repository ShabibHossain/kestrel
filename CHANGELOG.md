# Changelog

All notable changes to Kestrel are recorded here. The project uses semantic
versioning once its API is public; until then, minor versions mark milestones.

## [0.1.0] — 2026-12-14 — "Fledgling"

First functional milestone: a working Qt Quick browser shell with real
Chromium rendering, tabs, navigation, persistence, and a data-driven
customization system.

### Added

- Qt 6 / C++20 / CMake project with a static `kestrel_core` library, the
  `kestrel` executable, and Qt Test suites.
- Frameless QML desktop shell with custom window controls, tab strip, toolbar,
  address bar, start page, library panel, downloads panel, app menu, settings,
  permission prompt, context menu, and about dialog.
- Engine-neutral `IBrowserEngine`, `IBrowserPage`, `EngineDownloadRequest`, and
  `EnginePermissionRequest` contracts.
- Chromium adapter driven through a documented QML bridge
  (`ChromiumView.qml`), with per-tab pages and a shared persistent
  `WebEngineProfile`.
- Truthful `GeckoEngine` placeholder that reports unavailable on Linux.
- SQLite storage with transactional migrations, per-profile databases, WAL
  mode, and foreign keys.
- Address classification for direct URLs, bare hosts, host:port input,
  loopback/IP hosts, search queries, `about:blank`, and the internal new-tab
  address. Script schemes are rejected.
- Tab lifecycle: create, close, activate, reorder, close-others,
  close-to-right, next/previous, background tabs, and session restore.
- History, bookmarks, downloads service with sanitized file names and
  collision handling, permissions storage, and search provider configuration.
- Session save/restore across launches.
- Four themes (Aurora, Beige, Midnight, Slate) and four layouts (Classic,
  Compact, Standard, Vertical), loaded and validated from JSON with user
  override folders.
- Theme, layout, motion, and component managers exposed to QML as `Theme`,
  `LayoutManager`, `Motion`, and `Components`.
- Live theme/layout/accent/motion switching with persistence.
- Settings dialog (Appearance, Browsing, Privacy, Profiles, Engines) and a
  start page with recent history.
- `--data-root`, `--version`, and `--help` command-line options.
- Per-user CMake install with desktop entry and hicolor application icons.

### Verified

- `example.com` and `qt.io` render under Xvfb; titles and favicons reach the
  tab strip.
- Address-bar navigation, tab creation/switching, history and bookmark
  visibility in the library.
- Theme switching to Midnight survives a full restart.
- Session restore after `Ctrl+Q` restores the tab and reloads its URL.
- Clean build with no compiler warnings; all four test suites pass.

### Known limitations

- Gecko rendering is not implemented.
- No plugin runtime, workspaces, permission prompt UI, drag-and-drop tab
  reorder, or in-app profile relaunch yet.
- Downloads have not been exercised end to end with a real file.
- No automated WebEngine integration test yet.
- Tabs stay live; no tab suspension.
- Zoom is per page and not persisted per origin.

### Fixed during the milestone

- Scalar settings were persisted as SQL `NULL`; they are now stored in a
  one-member JSON object and round-trip correctly.
- Runtime `accentSoft` was emitted as CSS `rgba()`, which QML could not parse;
  it is now a valid `#AARRGGBB` color.
- `host:port` input was misclassified as an unknown scheme.
- Missing QML module imports and the `Layout` name collision with
  `QtQuick.Layouts` (`LayoutManager` used instead).
- MOC/type-completeness warnings and QVariant conversion errors.
