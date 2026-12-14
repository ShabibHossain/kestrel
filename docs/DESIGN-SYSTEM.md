# Kestrel design system

The default look is **not** a Chrome reskin. Kestrel's identity is a quiet,
warm, editorial desktop surface with precise motion and a rust accent drawn
from the kestrel's plumage. It is intentionally calm: no oversized cards, no
neon gradients, no dashboard density.

## Principles

1. **Chrome recedes, content leads.** Interface surfaces are warm paper or deep
   night; only the active tab and focused field lift. Borders are hairlines,
   not boxes.
2. **One accent, used sparingly.** Rust (`#B4552D` light, `#E58A5B` dark)
   marks focus, progress, and active navigation. Never decorate with it.
3. **Typography carries hierarchy.** Inter at 13px base, tight display tracking,
   medium weights for controls. No faux-bold everywhere.
4. **Rounding is soft but not pill-shaped everywhere.** 7–16px on panels,
   fields, and tabs; full pills only for the address field and status chips.
5. **Motion clarifies, never delays.** 90–260ms, custom beziers, springs for
   tab insertion and panel overshoot. Everything is globally and per-context
   disable-able through the motion engine.
6. **Depth is restrained.** One soft shadow for floating surfaces; 1px inner
   highlight in dark mode; no glass blur pretending to be native.

## Theme token contract

Themes supply every visual value. QML components must not contain literal
colors, timings, radii, or font sizes. The authoritative list is validated by
`ThemeManager`; the core set includes:

- Surfaces: `bg`, `surface`, `surfaceRaised`, `chrome`, `chromeElevated`,
  `field`, `overlay`, `scrim`
- Text: `textPrimary`, `textSecondary`, `textMuted`, `textInverted`
- Structure: `border`, `borderStrong`, `divider`, `focusRing`
- Semantics: `accent`, `accentHover`, `accentSoft`, `onAccent`, `danger`,
  `warning`, `success`
- Tabs: `tabActive`, `tabHover`, `tabInactive`, `tabText`
- Geometry: `radiusSm`, `radiusMd`, `radiusLg`, `radiusPill`, `spaceXs`,
  `spaceSm`, `spaceMd`, `spaceLg`, `spaceXl`
- Type: `fontFamily`, `fontMono`, `fontSizeXs`, `fontSizeSm`, `fontSizeBase`,
  `fontSizeMd`, `fontSizeLg`, `fontSizeXl`, `fontSizeDisplay`,
  `fontWeightRegular`, `fontWeightMedium`, `fontWeightSemibold`
- Motion: `motionDurationInstant`, `motionDurationFast`,
  `motionDurationNormal`, `motionDurationSlow`, `motionCurveStandard`,
  `motionCurveEmphasized`, `motionCurveExit`, `motionSpringTabs`,
  `motionSpringPanel`
- Shadow: `shadowColor`, `shadowBlur`, `shadowOffsetY`

## Bundled themes

| id | identity | use |
|---|---|---|
| `aurora-light` | warm ivory paper, rust accent, slate ink | default daylight |
| `midnight` | blue-black chrome, ember accent, low-contrast hairlines | default dark |
| `beige` | 1990s desktop beige, square tabs, burgundy accent, serif display | retro |
| `slate` | cool flat gray, cyan accent, zero shadows | flat/minimal |

## Bundled layouts

| id | behavior |
|---|---|
| `standard` | horizontal tabs, floating pill address bar, 52px toolbar |
| `vertical` | 232px left tab rail, tabs as stacked cards, content gains height |
| `compact` | 34px tabs, 42px toolbar, smaller controls, max content |

Layouts may point component ids at different validated QML files. They cannot
load arbitrary files, remote QML, or plugin code without installation and
permission checks.

## Motion vocabulary

- Hover/press: 90–130ms ease-out
- Tab open/close/selection: spring + 140ms fill fade
- Panel slide: 220ms emphasized bezier, 24px travel
- Menu/popover: 130ms out, 90ms in
- Page progress: 180ms linear width update
- Nothing animates when `Motion.enabled` is false; durations resolve to zero.

## Accessibility

- Minimum interactive target 28×28px (32×32 default).
- Text contrast targets WCAG AA on chrome surfaces.
- Focus ring is a 2px accent outline plus 1px offset, never removed.
- `prefers-reduced-motion` / desktop animation settings map to the global
  motion switch (planned integration with the platform portal).
- Tooltips and accessible names are required on icon-only controls (planned:
  QML Accessible attached properties on every control).
