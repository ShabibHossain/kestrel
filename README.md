# Kestrel

**A browser you can reshape.**

Kestrel is a Linux desktop browser built on Chromium (Qt WebEngine) with a
fully custom Qt Quick interface and a first-class customization platform.
Themes, layouts, motion, and interface components are independent systems so
that the browser's visual identity is never hardcoded into a widget.

> Status: **0.1.0 "Fledgling"** — the first functional milestone is implemented
> and verified: a real browser window, Chromium page rendering, address-bar
> navigation/search, tabs, session restore, themes and settings. See
> [DEVELOPMENT.md](DEVELOPMENT.md) for exactly what works and what does not.
> Gecko is researched and adapter-shaped, but **not implemented**; see
> [docs/GECKO-RESEARCH.md](docs/GECKO-RESEARCH.md).

![Kestrel start page in the Aurora theme](docs/images/start-page-aurora.png)

## What works today

- A real Qt Quick desktop shell (frameless window, custom window controls)
- Chromium rendering through Qt WebEngine, with process isolation untouched
- Multiple tabs, tab switching, session restore, navigation, zoom, address bar
  search
- Bookmarks, history, downloads, and profile-scoped storage in SQLite
- Theme, layout, animation, and component engines with live switching and
  persistence
- Bundled Aurora (light), Midnight (dark), Beige (retro), and Slate (flat) themes
- Switchable search engines (DuckDuckGo, Startpage, Wikipedia, Google, Bing)
  plus per-profile custom engines, with an address-bar provider picker
- Motion controls for the whole interface: master switch, reduce motion, speed
  multiplier, and independent toggles for tabs, panels, menus, and hover states
- A versioned internal `Kestrel` QML API for the shell
- Qt Test unit tests for address resolution, settings, themes/layouts, motion,
  search providers, and tabs

## Build

Requirements:

- Linux, C++20 compiler
- CMake ≥ 3.22
- Qt 6.8+ with Qt Quick, Qt Quick Controls 2 (for platform dialogs only),
  Qt WebEngine Quick, Qt Sql, Qt Test
- Ninja (recommended)

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build
./build/kestrel
```

## Install

Per-user install (no root), including the desktop launcher and icon:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
cmake --install build --prefix "$HOME/.local"
update-desktop-database "$HOME/.local/share/applications" 2>/dev/null || true
```

The launcher appears in the application menu as **Kestrel**; the executable is
`~/.local/bin/kestrel`. Distribution prerequisites, system-wide installation,
uninstall, data locations, and troubleshooting are covered in
[INSTALL.md](INSTALL.md).

## Screenshots

| Browsing | Theme switching |
| --- | --- |
| ![Chromium page rendered in Kestrel](docs/images/browsing.png) | ![Midnight theme applied in Settings](docs/images/settings-midnight.png) |

| Library and history |
| --- |
| ![Bookmarks and history in the library panel](docs/images/library-history.png) |

The runtime data directory follows the XDG data location, normally
`~/.local/share/Kestrel/Kestrel`. For isolated development runs:

```sh
./build/kestrel --data-root ./run-data
# or
KESTREL_DATA_DIR=./run-data ./build/kestrel
```

## Tests

```sh
cmake -S . -B build -G Ninja -DKESTREL_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

The current suites cover address classification, settings validation and
persistence, theme/layout loading and switching, motion categories and speed,
bundled and custom search providers, and tab lifecycle with a fake engine. A
real WebEngine integration test is planned but not included yet; browser
rendering is verified manually under Xvfb.

## Documentation

- [Installation and packaging](INSTALL.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Design system](docs/DESIGN-SYSTEM.md)
- [Gecko research](docs/GECKO-RESEARCH.md)
- [Plugin API specification](docs/PLUGIN-API.md) (planned, not implemented)
- [Development log](DEVELOPMENT.md)
- [Changelog](CHANGELOG.md)
- [Contributing](CONTRIBUTING.md)

## License

Source is provided under the MIT license (see `LICENSE`). Bundled Inter font is
licensed under the SIL Open Font License 1.1 (`assets/fonts/LICENSE.txt`).
