# Installing Kestrel

Kestrel 0.1.0 targets Linux desktops with Qt 6.8 or newer and Qt WebEngine
Quick. It is built with CMake and runs as an ordinary user process.

> Kestrel never disables the Chromium sandbox and must not be run as root.
> `--no-sandbox` is not a supported option.

## 1. Prerequisites

- Linux (X11 or Wayland through Qt)
- CMake ≥ 3.22 and Ninja
- A C++20 compiler (GCC 13+ or Clang 16+)
- Qt 6.8+ with these modules:
  - Qt Core, Gui, Qml, Quick, Quick Controls 2
  - Qt WebEngine Core and WebEngine Quick
  - Qt SQL, Qt Test (tests only)

Qt WebEngine pulls in the platform libraries it needs (NSS, fontconfig, X11
and Wayland client libraries). Install them through your distribution's Qt
WebEngine package rather than copying Chromium binaries.

### Arch Linux

```sh
sudo pacman -S --needed base-devel cmake ninja qt6-base qt6-declarative \
  qt6-webengine qt6-tools
```

### Fedora

```sh
sudo dnf install gcc-c++ cmake ninja-build qt6-qtbase-devel \
  qt6-qtdeclarative-devel qt6-qtwebengine-devel
```

### Debian / Ubuntu

Qt 6.8 or newer is required. Distributions still shipping Qt 6.4/6.6 will
build the C++ but cannot link the WebEngine permission API used by Kestrel.
Use a distribution with Qt ≥ 6.8 or install a newer Qt through the official
Qt online installer and point CMake at it with `CMAKE_PREFIX_PATH`.

```sh
sudo apt build-dep .
# or, on a distribution with Qt 6.8:
sudo apt install build-essential cmake ninja-build qt6-base-dev \
  qt6-declarative-dev qt6-webengine-dev
```

### Verifying Qt

```sh
cmake --version
qmake6 -query QT_VERSION   # or: qtpaths6 --qt-query QT_VERSION
```

If the host does not provide CMake, any CMake 3.22+ installation works,
including a locally extracted one:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
```

## 2. Build and test

```sh
cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DKESTREL_BUILD_TESTS=ON
cmake --build build -j"$(nproc)"
ctest --test-dir build --output-on-failure
```

The test suite is headless and uses the `offscreen` Qt platform:

- `tst_addressresolver`
- `tst_settings`
- `tst_customization`
- `tst_tabs`

## 3. Install

### Per-user install (recommended, no root)

```sh
cmake --install build --prefix "$HOME/.local"
update-desktop-database "$HOME/.local/share/applications" 2>/dev/null || true
```

This installs:

```
~/.local/bin/kestrel
~/.local/share/applications/kestrel.desktop
~/.local/share/icons/hicolor/{scalable,16x16,...,512x512}/apps/kestrel.*
~/.local/share/doc/Kestrel/{README.md,DEVELOPMENT.md,LICENSE,docs/...}
```

The launcher should appear in the desktop application menu as **Kestrel**.
If `~/.local/bin` is not on your `PATH`, launch it directly:

```sh
"$HOME/.local/bin/kestrel"
```

Add the directory to `PATH` in your shell configuration if you want the
`kestrel` command everywhere:

```sh
export PATH="$HOME/.local/bin:$PATH"
```

### System-wide install (requires root)

Use a prefix owned by your package manager or an administrator:

```sh
sudo cmake --install build --prefix /usr/local
sudo update-desktop-database /usr/local/share/applications
sudo gtk-update-icon-cache -f /usr/local/share/icons/hicolor 2>/dev/null || true
```

Do not copy the binary out of the build tree without its desktop files; the
browser itself needs only the executable because QML, data defaults, and fonts
are embedded, but the launcher and icon require the files above.

## 4. Run

```sh
kestrel
```

Isolated development or testing run:

```sh
kestrel --data-root ./run-data
# or
KESTREL_DATA_DIR=./run-data kestrel
```

Other options:

```sh
kestrel --version
kestrel --help
```

## 5. Data location

Profiles, SQLite databases, themes, layouts, and WebEngine storage live under:

```
~/.local/share/Kestrel/Kestrel/
  profiles/
    <profile-id>/
      profile.json
      kestrel.db
      webengine/
      themes/
      layouts/
```

`--data-root` replaces the parent directory for that run. Back up the whole
directory to keep history, bookmarks, settings, sessions, and site data.

## 6. Uninstall

For a per-user install:

```sh
xargs -a build/install_manifest.txt rm -f
update-desktop-database "$HOME/.local/share/applications" 2>/dev/null || true
```

The `install_manifest.txt` lists exactly the files CMake installed. Removing
the empty directories afterwards is optional. Profile data is intentionally
left in place; delete `~/.local/share/Kestrel` only if you want to remove all
browsing data.

For `/usr/local`, run the same command with the appropriate permissions, or
let your package manager uninstall the files.

## 7. Troubleshooting

### CMake cannot find Qt

Point it at the Qt installation:

```sh
cmake -S . -B build -G Ninja \
  -DCMAKE_PREFIX_PATH="$HOME/Qt/6.8.0/gcc_64"
```

### Qt WebEngine fails to start under a minimal session

WebEngine expects a working display or a headless setup. For scripted UI
verification, run under Xvfb:

```sh
Xvfb :99 -screen 0 1440x960x24 &
DISPLAY=:99 kestrel --data-root /tmp/kestrel-test
```

Do not work around startup failures with `--no-sandbox`.

### GPU/WebGL messages on a virtual display

`ContextResult::kTransientFailure`/`WebGL blocklisted` messages are common
under Xvfb and do not prevent normal page rendering. They are Chromium GPU
probe messages, not Kestrel errors.

### Window has no title bar decoration

Kestrel draws its own frameless chrome. Window managers that do not support
`_NET_ACTIVE_WINDOW` (for example a bare Xvfb without a WM) may log activation
warnings; the window still renders and accepts keyboard input when focused.

### Blank page or renderer crash

Check the terminal output for the page error surface, and try a new tab. The
browser keeps Chromium's process isolation and reports renderer termination in
the tab; it does not silently replace a crashed page with fake content.

## 8. Development notes

- The build directory is disposable: `rm -rf build` and reconfigure.
- All shell resources are embedded through `resources.qrc`; running from the
  build tree works without copying `ui/` or `data/`.
- Architecture, theming, Gecko research, and the plugin specification are in
  `docs/`.
- `DEVELOPMENT.md` records what is actually implemented, verified, and still
  deferred.
