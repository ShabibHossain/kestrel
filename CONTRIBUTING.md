# Contributing to Kestrel

Kestrel is an early-stage browser project. Contributions are welcome, but the
project prefers smaller, verifiable changes over large speculative patches.

## Ground rules

- Do not weaken Chromium security: no `--no-sandbox`, no disabled site
  isolation, no disabled web security features. A change that requires this is
  rejected.
- Do not fake features. An unavailable engine or feature must report itself as
  unavailable. A UI control that does nothing is a bug.
- Themes, layouts, and motion are data. Visual values belong in theme tokens,
  not in component code.
- Every profile stays isolated: no shared cookies, history, or SQLite state
  between profiles.
- Never run the browser as root during development.

## Development setup

```sh
cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DKESTREL_BUILD_TESTS=ON
cmake --build build -j"$(nproc)"
ctest --test-dir build --output-on-failure
./build/kestrel --data-root ./run-data
```

`run-data/`, `build/`, and logs are ignored by git. Use an isolated data root
for manual testing.

## Repository layout

```
app/            composition root, controller, entry point
core/           navigation, profiles, sessions, storage, tabs, permissions
customization/  themes, layouts, motion, component registry
engines/        engine contracts + Chromium adapter + Gecko placeholder
services/       search, history, bookmarks, downloads, settings
ui/qml/         application shell, widgets, panels, dialogs, pages
data/           versioned defaults and JSON schemas
docs/           architecture, design system, Gecko research, plugin spec
tests/          Qt Test suites (headless)
assets/         bundled Inter fonts and application icon
packaging/      desktop entry
```

## Code and QML style

- C++20, Qt 6.8+. Keep engine-specific types out of the shell and services.
- Use `Kestrel::` for C++ library types; QML imports the app modules from
  `qrc:/ui/qml/...`.
- QML components read colors, radii, typography, and durations from `Theme`
  and `Motion`; never hardcode a palette in a widget. Shell files that import
  `QtQuick.Layouts` use `LayoutManager` for the layout engine.
- Keep normalization in C++: QML receives plain properties and signals, not
  `QWebEnginePage` or `QWebEngineView`.
- New public behavior needs a test or an explicit note in `DEVELOPMENT.md`
  explaining why it is verified manually.
- Error paths must be visible: report startup/load failures instead of showing
  a blank functional shell.

## Tests

Run the whole suite before sending a change:

```sh
ctest --test-dir build --output-on-failure
```

Tests use a temporary SQLite database and a fake engine; they never touch the
real profile directory. UI changes that cannot be unit-tested should include a
manual verification note (commands and observed result) in the pull request.

## Security-sensitive changes

The following need extra care and review:

- engine initialization and Chromium flags
- URL classification and anything that can execute script
- downloads and path handling
- site permission storage and prompts
- profile separation and WebEngine storage paths
- plugin/component allow-lists

See `docs/ARCHITECTURE.md` §7 and `docs/PLUGIN-API.md` for the intended
security model.

## Commits and pull requests

- Keep commits focused and describe the behavior that changed.
- Update the docs that the change makes stale (`README.md`, `DEVELOPMENT.md`,
  `docs/`).
- State what was tested and what was not. Honest limitations are expected.
- Mention screenshots or a short recording for visible UI changes.

## License

By contributing you agree that your contribution is provided under the MIT
license used by this repository. Bundled third-party assets keep their own
licenses; see `assets/fonts/LICENSE.txt`.
