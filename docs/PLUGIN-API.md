# Kestrel plugin API (specification)

Status: **specification only — not implemented in 0.1.0.**

Kestrel 0.1.0 has no plugin runtime, no JavaScript API, and no marketplace.
The application deliberately does not ship a stub that pretends to run plugins.
This document defines the contract the runtime must satisfy before any plugin
support is exposed. It is the reference for the Phase 3 work listed in
[../DEVELOPMENT.md](../DEVELOPMENT.md).

## 1. Design goals

1. **Capability-based.** A plugin receives only what its manifest requests and
   the user approves. There is no ambient access to Qt objects or the shell.
2. **Boundary-enforced.** Every permission check happens in C++ before a value
   or action crosses into JavaScript. UI-side checks are advisory only.
3. **Versioned.** Both the manifest and the JavaScript API carry versions.
   Incompatible plugins are rejected, never best-effort loaded.
4. **Data-only UI contribution.** Plugins may contribute themes, layouts,
   component metadata, and package-scoped QML. They may not inject arbitrary
   remote URLs or filesystem paths.
5. **Default off.** Plugins are disabled until explicitly enabled per profile.

## 2. Package layout

A plugin is an unpacked directory installed under the profile's plugin root:

```
<profile-data>/plugins/<plugin-id>/
  plugin.json
  main.js
  ui/                 (optional, package-scoped QML)
  assets/             (optional images/fonts declared in the manifest)
```

The runtime validates that every declared path stays inside the package
directory, rejects symlinks that escape it, and records a content hash at
enable time. Remote installation is a later feature and must reuse the same
validation plus a signature check.

## 3. Manifest (`plugin.json`)

```json
{
  "schemaVersion": 1,
  "id": "org.example.focus-tools",
  "name": "Focus Tools",
  "version": "1.0.0",
  "apiVersion": 1,
  "author": "Example Author",
  "description": "Adds a reading-width command.",
  "main": "main.js",
  "permissions": ["tabs.read", "commands.register", "settings.read"],
  "commands": [
    { "id": "focus.toggleReadingWidth", "title": "Toggle reading width" }
  ],
  "contributes": {
    "themes": ["themes/paper.json"],
    "layouts": ["layouts/compact.json"],
    "components": {
      "startPage": "ui/StartPage.qml"
    }
  }
}
```

Validation rules:

- `id` is reverse-DNS, lowercase, and immutable after installation.
- `schemaVersion` and `apiVersion` are integers. The runtime supports one
  schema version and a bounded API version range.
- `main` and all `contributes` paths are relative, normalized, and inside the
  package.
- Unknown permission strings reject the manifest; unknown manifest keys are
  reported but do not grant anything.
- Duplicate ids are rejected. Updating a plugin requires an explicit version
  bump and user confirmation if permissions changed.

## 4. Permissions

| Permission | Grants | Notes |
| --- | --- | --- |
| `tabs.read` | Read-only tab snapshots (id, url, title, active, loading) | No page objects |
| `tabs.create` | Open a new tab with a URL | URL passes address classification |
| `navigation.read` | Navigation and title events | No raw WebEngine objects |
| `downloads.read` | Download state events | No filesystem handles |
| `bookmarks.read` | Read bookmark metadata | Per profile |
| `history.read` | Read history metadata | Per profile; prompts once |
| `settings.read` | Read namespaced plugin settings | Not other plugins |
| `settings.write` | Write namespaced plugin settings | Never core settings |
| `commands.register` | Register commands in the app menu | Title and id validated |
| `ui.contribute` | Register package-scoped QML components/themes/layouts | Allow-listed ids only |

Not granted by this API: filesystem, network, process execution, raw
`QObject *`, `QQmlEngine`, `QWebEnginePage`, SQL, clipboard, cookies, passwords,
or access to other profiles.

## 5. JavaScript API (planned surface)

The runtime embeds `QJSEngine` with a facade object. The facade exposes plain
values and narrow functions only:

```js
// main.js (illustrative; not executed in 0.1.0)
kestrel.apiVersion;              // 1
kestrel.plugin.id;

const tabs = kestrel.tabs.snapshot();       // requires tabs.read
kestrel.commands.register("focus.toggleReadingWidth", () => {
  const active = kestrel.tabs.active();     // plain object or null
  if (active)
    kestrel.tabs.open(active.url);          // requires tabs.create
});

kestrel.events.on("tab.activated", (tab) => {
  // tab is a copied snapshot, never a live object
});

kestrel.settings.set("readingWidth", 68);   // namespaced, requires settings.write
```

Rules:

- All objects are copies. No live `QObject` is exposed.
- Event names and payload shapes are versioned with `apiVersion`.
- Exceptions thrown by plugin code are caught and logged; they never unwind
  into browser code.
- Each plugin gets its own execution context, timer budget, and cancellation
  token. A hung plugin is disabled for the session rather than blocking the UI.
- `console` output is captured in a developer console, not written to the
  terminal in release builds.

## 6. Lifecycle

1. **Discover** manifests under the plugin root; parse and validate.
2. **Present** name, author, requested permissions, and contributed surfaces.
3. **Enable** per profile after approval; persist the decision in SQLite.
4. **Load** `main.js` in an isolated context and register declared surfaces.
5. **Run** with event delivery and command invocation.
6. **Disable/uninstall** revokes permissions, removes contributed UI, cancels
   work, and deletes package data after confirmation.

Enablement is profile-scoped. A plugin enabled in one profile must not observe
another profile's tabs, history, or settings.

## 7. UI contributions

- QML paths must resolve under `qrc:/plugins/installed/<plugin-id>/` or the
  package directory through a component provider that enforces the plugin id.
- The existing `ComponentRegistry` allow-list is extended with a
  package-scoped prefix; layouts cannot authorize arbitrary origins.
- Contributed QML runs inside the shell's engine but receives only the plugin
  facade. It cannot import `QtWebEngine` or access another plugin's context.
- Themes and layouts are validated with the same schemas as bundled data.
  Invalid contributions are rejected with a visible issue.

## 8. Failure and security rules

- A failed manifest, hash mismatch, or permission denial disables the plugin;
  there is no partial load.
- Plugin code never runs before the user enables it.
- No plugin API may weaken Chromium sandboxing, site isolation, or web security
  settings. Such a request is a runtime bug and must fail closed.
- Plugin data is stored under the plugin's namespace and included in profile
  reset/removal.
- Logging must not print secrets or full URLs beyond what the user can already
  see in the UI.

## 9. Testing requirements before implementation is declared complete

- Manifest validation: duplicate ids, traversal, unknown permissions,
  version mismatch.
- Permission enforcement at the C++ boundary, including calls made by
  contributed QML.
- Profile isolation: two profiles, same plugin id, no shared state.
- Event payloads are copies; mutating them does not change browser state.
- Hung/throwing plugin cannot block navigation or tab close.
- Component contributions cannot escape their package prefix.
- Enable/disable/uninstall removes all contributed UI and stored data.

Until these tests pass and the runtime exists, plugin support remains a
specification. `docs/ARCHITECTURE.md` describes the same model at the system
level.
