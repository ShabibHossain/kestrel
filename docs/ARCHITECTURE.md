# Kestrel Architecture

Status: living document. It describes both the implemented 0.1.0 architecture
and the extension points reserved for later phases. Anything marked **planned**
is not implemented.

## 1. Goals and constraints

Kestrel is a Linux desktop browser whose interface is a replaceable product of
four independent systems: **themes**, **layouts**, **motion**, and
**components**. A fifth system, the **plugin runtime**, will let trusted
packages extend behavior under explicit permissions.

Hard constraints:

1. Chromium's sandbox and process model are never weakened to make UI work.
2. Website content and browser UI are separate worlds. The UI never receives
   raw engine internals; it talks through `IBrowserPage` and validated models.
3. Visual identity lives in theme tokens, not in QML component constants.
4. Configuration is validated before it is applied. Broken third-party packages
   fail closed and cannot take down the browser.
5. Engines are replaceable behind an adapter. The shell does not import a
   Chromium-specific header.
6. Third-party QML/JS never gets unrestricted access to C++ objects.

## 2. Process and layer model

```
┌─────────────────────────────────────────────────────────────────────┐
│ UI process (Qt Quick)                                               │
│  ui/qml: shell, tabs, toolbar, panels, dialogs, start page          │
│            │ binds tokens / layout / motion / component registry    │
│  core/browser: BrowserController (facade, validation, actions)      │
│  services: bookmarks, history, downloads, search, settings          │
│  customization: ThemeManager, LayoutManager, MotionManager,         │
│                 ComponentRegistry                                   │
│  core/profiles + core/storage: SQLite, profile-scoped data          │
│  engines/engine-manager: registry, capability negotiation           │
│            │                                                        │
│  engines/api: IBrowserEngine, IBrowserPage (engine-neutral)         │
│            │                                                        │
│  engines/chromium: ChromiumEngine + ChromiumPage + QML view bridge  │
└────────────┬────────────────────────────────────────────────────────┘
             │ Qt WebEngine IPC
┌────────────▼────────────────────────────────────────────────────────┐
│ Chromium: browser process sandbox, renderer/GPU/network processes   │
└─────────────────────────────────────────────────────────────────────┘
```

The UI process owns the application model. Chromium owns untrusted document
execution. The Chromium adapter creates a QML `WebEngineView` per tab and
mediates every operation through public QML properties/methods and Qt signals.
No Chromium widget is exposed to shell code.

**Why the adapter drives QML rather than subclassing `WebEngineView`:** Qt does
not install the private `QQuickWebEngineView` headers, and private APIs are not
an acceptable foundation. The adapter therefore owns a small, auditable QML
bridge (`engines/chromium/qml/ChromiumView.qml`) and communicates through
documented properties (`url`, `title`, `zoomFactor`, …), documented methods
(`goBack`, `goForward`, `reload`, `runJavaScript`, …), and documented signals.
The engine-neutral interface stays in C++.

## 3. Module boundaries

| Module | Responsibility | Must not know about |
|---|---|---|
| `core/storage` | SQLite connection, WAL, migrations | UI, Chromium |
| `core/profiles` | profile discovery, active profile, profile data root | rendering |
| `core/sessions` | persist/restore open tab set | QML |
| `core/tabs` | tab lifecycle and `QAbstractListModel` roles | Chromium types |
| `core/browser` | application facade used by QML | WebEngine widgets |
| `core/navigation` | input classification, URL/search resolution | UI |
| `core/permissions` | persistent site permission decisions | engine implementations |
| `services/*` | product features over storage | QML file paths |
| `engines/api` | `IBrowserEngine`, `IBrowserPage`, capabilities | Chromium headers |
| `engines/chromium` | Qt WebEngine adapter | QML shell, product services |
| `engines/gecko` | reserved adapter; reports unavailable | Chromium headers |
| `engines/engine-manager` | engine registration and capability negotiation | concrete engine internals |
| `customization/themes` | token loading, validation, accent derivation | individual components |
| `customization/layouts` | region manifests and safe component overrides | QML internals |
| `customization/animations` | duration/curve/spring policy, reduction | individual animations |
| `customization/components` | component id → validated QML URL | widget implementation |
| `plugins/*` | manifest discovery, permissions, sandboxed JS (**planned**) | raw C++ browser internals |
| `ui/qml` | presentation and interaction | SQLite, WebEngine, file system |

Dependency direction is one-way: `ui → core/browser → services/core →
engines/api`. `engines/chromium` depends on `engines/api`, never the reverse.
Customization managers depend on settings and storage, not on tabs.

## 4. Engine abstraction

`IBrowserEngine` is intentionally small and capability-driven:

- identity (`id`, `name`, version)
- availability and initialization against a profile directory
- page creation
- declared `EngineCapabilities` (JavaScript, downloads, permissions,
  persistent profiles, DevTools, site isolation, window embedding)
- UI view provision via `IBrowserPage::view()` (a `QQuickItem *`)

`IBrowserPage` provides navigation, back/forward, reload/stop, zoom, JavaScript
execution with a completion callback, and normalized signals:

```
urlChanged(QUrl)
titleChanged(QString)
iconChanged(QUrl)
loadingChanged(bool)
loadProgressChanged(int)
canGoBackChanged(bool)
canGoForwardChanged(bool)
loadFinished(bool, QString error)
renderProcessTerminated(int status, int code)
downloadRequested(QObject *engineRequest)
permissionRequested(EnginePermissionRequest *)
```

Engine-specific extras are exposed only when the corresponding capability is
present. The shell asks the capability map, not the engine type, before showing
an action. A future Gecko adapter can therefore omit or implement capabilities
without conditionals leaking into UI code.

### Gecko

Qt WebEngine is Chromium. Gecko cannot be embedded through it. Gecko has no
supported Linux embedding ABI equivalent to Qt WebEngine. The realistic paths
(out-of-process native window embedding driven by a remote protocol, or an
unsupported `libxul`/Gecko embedding build) are documented in
[GECKO-RESEARCH.md](GECKO-RESEARCH.md). `GeckoEngine` exists as an unavailable
adapter with an explicit reason. It advertises no capabilities and cannot be
selected. No mock rendering is presented as working.

## 5. Customization systems

### 5.1 Theme engine

A theme is a validated JSON document:

```json
{
  "schemaVersion": 1,
  "id": "aurora-light",
  "name": "Aurora",
  "variant": "light",
  "author": "Kestrel",
  "tokens": {
    "bg": "#F2EEE7",
    "surface": "#FBF9F5",
    "accent": "#B4552D",
    "radiusMd": 11,
    "fontFamily": "Inter",
    "motionDurationFast": 110
  }
}
```

Rules:

- All core color/typography/geometry/motion tokens are required.
- Colors must be parseable; numeric tokens are range-checked.
- Unknown tokens are preserved and available to components.
- Invalid themes are rejected with an issue list; the last valid theme remains.
- User themes override bundled themes by id.
- `accentColor` is a user setting, not a theme edit: the manager derives a
  readable foreground and hover color from it.

QML reads `Theme.tokens.<token>`. This keeps every visual value replaceable and
makes theme switches reactive.

### 5.2 Layout engine

A layout is a validated region manifest:

```json
{
  "schemaVersion": 1,
  "id": "standard",
  "name": "Standard",
  "regions": {
    "tabStrip": { "position": "top", "visible": true, "height": 42 },
    "toolbar": { "height": 52, "visible": true },
    "library": { "width": 336 }
  },
  "tabs": { "style": "rounded", "minWidth": 120, "maxWidth": 220 },
  "addressBar": { "style": "pill" },
  "components": {
    "tabStrip": "qrc:/ui/qml/shell/TabStrip.qml"
  }
}
```

The shell reads `LayoutManager.active.regions…` and reflows. (`Layout` is also
exposed under that name, but QML files that import `QtQuick.Layouts` must use
`LayoutManager` because `Layout` is an attached type there.) `components` may
only override ids with paths that pass `ComponentRegistry`'s origin allow-list.
Arbitrary file paths and remote URLs are rejected.

### 5.3 Motion engine

Motion is policy, not decoration sprinkled through QML. `Motion.durations`,
`Motion.curves`, and `Motion.springs` are derived from:

1. theme motion tokens,
2. global animation settings,
3. speed multiplier,
4. per-category overrides (reserved; schema currently allows the multiplier
   and global switch).

When animations are disabled, every duration becomes `0` and QML bindings
update through the emitted change signal. Components never hardcode timing.
Spring specifications are exposed as `{spring, damping, mass}` maps for
`SpringAnimation`.

### 5.4 Component system

`ComponentRegistry` maps stable ids (`tabStrip`, `toolbar`, `addressBar`,
`startPage`, …) to validated QML URLs. The shell loads components through
`Loader` with `Components.paths.<id>`. Core components are registered at
startup. Layouts may override an id within the allow-list. Plugin-registered
components (planned) will additionally require package signature/installation
status and component permissions.

This is the seam that makes tab management, address bar, and panels replaceable
without changing browser core.

### 5.5 Scripting / plugin engine (**planned**)

The public API is versioned (`apiVersion` in the manifest). The runtime will be
a restricted `QJSEngine` facade exposing only:

- read-only tab snapshots and a narrow command surface
- browser events (`tab.created`, `tab.closed`, `tab.activated`,
  `navigation.committed`, `download.finished`)
- component/theme/layout registration metadata
- namespaced settings

It will not expose `QSqlDatabase`, `QWebEnginePage`, arbitrary `QObject *`
pointers, the filesystem, or network primitives. UI contributed by plugins will
be loaded from a package-scoped allow-list, not arbitrary URLs. Permission
checks happen at the C++ API boundary, not in JS. See
[PLUGIN-API.md](PLUGIN-API.md).

## 6. Data model

One SQLite database per profile at
`<data-root>/profiles/<id>/kestrel.db`, WAL mode, foreign keys on. Schema
migrations are transactional and guarded by `PRAGMA user_version`.

Core tables: `history`, `bookmarks`, `downloads`, `settings`, `permissions`,
`sessions`, `session_tabs`, `meta`.

Website data (cookies, cache, local storage) is stored under the profile's
`webengine/` directory and never in QML-accessible locations.

## 7. Security decisions

1. **Chromium sandbox:** no `--no-sandbox`, no disabled site isolation, no
   disabled web security flags. The app must fail rather than silently weaken
   Chromium.
2. **Profile isolation:** each profile has distinct SQLite and WebEngine storage.
3. **Configuration validation:** themes/layouts/settings pass typed validators.
   Unknown layout component paths are rejected.
4. **Input handling:** search/URL classification rejects unsupported schemes
   for engine navigation where appropriate; downloads are confined to the
   configured download directory with sanitized file names.
5. **UI/content separation:** only the engine adapter holds WebEngine objects.
   The rest of QML sees a `QQuickItem` and engine-neutral properties.
6. **Plugin boundary (planned):** permission-gated facade, no raw pointers, no
   filesystem/network primitives, package-scoped QML origins, explicit user
   consent for sensitive capabilities.
7. **Secrets:** cookies and credentials are never copied into the application
   database or logs. Developer tools/console (planned) are local-only.

## 8. Threading and lifecycle

- Qt main thread: UI, engine control, SQLite access (short queries), managers.
- Chromium: browser/renderer/GPU/network processes managed by Qt WebEngine.
- `runJavaScript` completions are marshalled back to the adapter's pending
  request table; callbacks are always delivered on the main thread.
- Tabs and pages are deleted through `deleteLater()` after model removal so QML
  never observes a dangling pointer.
- Session save happens on `aboutToQuit`; restore happens before the first
  window is shown, creating pages only for persisted real URLs.

## 9. Extension points reserved now

- `IBrowserEngine` + capability map (second engine)
- `EnginePermissionRequest` (engine-neutral prompts)
- `PluginManager` manifest types and API version constant (**skeleton**)
- `ComponentRegistry` override mechanism
- `WorkspaceManager` directory (**planned**): named tab sets
- Layout schema `components` map
- Theme tokens for arbitrary component-specific values
- Profile index file for multi-profile switching (data exists; UI planned)

## 10. Deliberate non-goals for 0.1.0

- Gecko rendering
- Plugin execution and marketplace
- Chrome Web Store compatibility
- Built-in ad blocker
- Sync service
- Custom QML per-layout (layouts select from validated components only)
- Arbitrary user CSS injected into web content
- Disabling any Chromium security control

These are excluded to keep the first milestone honest, buildable, and secure.
