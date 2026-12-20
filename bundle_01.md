# AI Bundle Part 1/3
> File: `bundle_01.md` | Next: https://raw.githubusercontent.com/AoiChan-VN/Workflows/refs/heads/main/bundle_02.md
> Generated: 2026-12-20 16:44:38 UTC | Engine: Godot 4.8-stable (official)
> Integrity: Verify the final line `END_OF_PART` below before proceeding.

---
## FILE: `res://__generated__/audit_report.md`
- lines: 27 | bytes: 1629 | sha256: `9fbb424ec7ab`

```markdown
# Static Project Audit Report (Auto-Generated)

- **Project:** `AOI-Studio`
- **Source files scanned:** 17
- **Rendering method:** `gl_compatibility` (mobile: `gl_compatibility`)
- **Features:** `PackedStringArray("4.8", "GL Compatibility")`
- **Main scene:** ``
- **3D Physics engine:** `Jolt Physics`
- **Errors:** 0 | **Warnings:** 12

## Errors
- None.

## Warnings
- [WARN] [project.godot] application/run/main_scene is NOT set.
- [WARN] [project.godot] No [autoload] section configured (expected: ["EventBus", "StateStore", "CommandBus", "PersistenceService"]).
- [WARN] [project.godot] Expected autoload 'EventBus' missing from [autoload].
- [WARN] [project.godot] Expected autoload 'StateStore' missing from [autoload].
- [WARN] [project.godot] Expected autoload 'CommandBus' missing from [autoload].
- [WARN] [project.godot] Expected autoload 'PersistenceService' missing from [autoload].
- [WARN] [res://tools/project_bootstrap.gd] Large script (718 lines > 500). Consider splitting responsibilities.
- [WARN] [res://tools/project_bootstrap.gd] Line 124: Referenced path not found on disk: res://scenes/main/workspace.tscn
- [WARN] [res://tools/project_bootstrap.gd] Line 191: Referenced path not found on disk: res://scenes/main/workspace.tscn
- [WARN] [res://tools/project_bootstrap.gd] Line 268: Referenced path not found on disk: res://scenes/main/workspace.tscn
- [WARN] [res://tools/project_bootstrap.gd] Line 286: Referenced path not found on disk: res://scenes/viewport/viewport.tscn
- [WARN] [res://tools/project_bootstrap.gd] Line 409: Referenced path not found on disk: res://src/input/gesture_arbitrator.gd

```

---
## FILE: `res://__generated__/scene_index.md`
- lines: 5 | bytes: 217 | sha256: `43958cc19204`

```markdown
# Verified Scene Tree Index (Auto-Generated from `.tscn`)

> Source of truth for exact NodePaths, `%UniqueName`, `process_mode`, `render_target_update_mode`, scripts, and signal connections.

_No `.tscn` files found._
```

---
## FILE: `res://project.godot`
- lines: 46 | bytes: 1062 | sha256: `2fe382c242e9`

```ini
; Engine configuration file.
; It's best edited using the editor UI and not directly,
; since the parameters that go here are not all obvious.
;
; Format:
;   [section] ; section goes between []
;   param=value ; assign values to parameters

config_version=5

[application]

config/name="AOI-Studio"
config/description="Ứng dụng chỉnh sửa mô hình 3D."
config/version="1.0.0"
config/features=PackedStringArray("4.8", "GL Compatibility")
config/icon="res://icon.svg"

[display]

window/size/viewport_width=1920
window/size/viewport_height=1080
window/stretch/mode="canvas_items"
window/stretch/aspect="expand"
window/handheld/orientation=4

[gui]

timers/tooltip_delay_sec=0.35

[input_devices]

pointing/android/enable_long_press_as_right_click=true
joypads/ignore_joypad_on_unfocused_application=true

[physics]

3d/physics_engine="Jolt Physics"

[rendering]

rendering_device/driver.windows="d3d12"
renderer/rendering_method="gl_compatibility"
renderer/rendering_method.mobile="gl_compatibility"
lights_and_shadows/multi_bounce_occlusion/enabled=true

```

---
## FILE: `res://docs/00_PROJECT_CHARTER.md`
- lines: 34 | bytes: 2493 | sha256: `c0cf757118df`

```markdown
# 00 — Project Charter: AOI-Studio (v2.0)

- **Generated:** 2026-12-20 16:42:17 UTC
- **Engine:** `Godot 4.8-stable (official)` (stable, released Dec 10, 2026)
- **Product:** Mobile-first & desktop-capable 3D Studio Editor (Blender-inspired dark ergonomics)
- **Status:** Clean-room v2.0 canonical architecture (supersedes legacy `Godot4.8.md` & `_bundle/`)

## 1. Core Architectural Goals
- Single Source of Truth across `project.godot`, `docs/00..08`, `data/`, and live `.tscn` trees.
- Unidirectional state/command/event core with full Undo/Redo coalescing.
- Zero runtime hacks: scripts attached directly in `.tscn`, zero `set_script()` wiring, zero deep NodePaths.
- First-class touch + desktop parity (Android Safe Area, multi-touch GestureArbitrator, keyboard shortcuts).
- Zero-dependency startup: runs cleanly with atomic JSON persistence fallback when `godot-sqlite` is absent.
- Vector-only icon policy (`res://assets/icons/*.svg` via `IconRegistry`) — zero emoji glyphs in UI.

## 2. Locked Technical Decisions
| Area | Locked Value | Notes |
| :--- | :--- | :--- |
| Renderer (desktop & mobile) | `gl_compatibility` (`GL Compatibility`) | Flip both `project.godot` and `ai_bundle_config.json` together if upgrading to `mobile` (Vulkan/Metal) |
| 3D Physics | `Jolt Physics` (5.6.0 in Godot 4.8) | Use non-allocating space state queries for picking/gizmos |
| Main Scene | `res://scenes/main/workspace.tscn` | Single root workspace shell |
| Autoload Order | `EventBus` -> `StateStore` -> `CommandBus` -> `PersistenceService` | Strict init order, zero cycles |
| Node Lookup | `%UniqueName` or `@export` typed reference | Hardcoded relative `A/B/C` paths banned |
| GUI Focus Strategy | `Balloon` (Godot 4.8 default) | Explicitly test keyboard/gamepad tabbing across docks |
| Unfocused Gamepad | Ignored (`true`, Godot 4.8 default) | Revisit only for multi-window local tests |
| Multi-bounce AO | Enabled (`true` in new 4.8 projects) | Verify frame budget on low-end mobile GPUs |
| Fullscreen Shortcut | `Alt+Enter` -> `ui_toggle_fullscreen` | Do not bind a duplicate handler |
| Bundle Part Limit | `28000` UTF-8 bytes | Prevents truncation during web/AI context reads |

## 3. Source of Truth Priority
1. Live `project.godot` and `.tscn` node trees (auto-verified in `__generated__/scene_index.md`).
2. `docs/00..08_*.md` architectural intent & hard invariants.
3. Source code (`src/`), SQL schema (`data/schemas/database.sql`), tokens (`data/tokens/design_tokens.json`).

```

---
## FILE: `res://docs/01_SYSTEM_ARCHITECTURE.md`
- lines: 49 | bytes: 3068 | sha256: `80b8b437e77b`

````markdown
# 01 — System Architecture & Layer Contracts

## 1. Unidirectional Data Flow
```text
Touch / Mouse / Keyboard / Gamepad
             |
             v
     GestureArbitrator / UI Controllers
             |
             v
         CommandBus  ---->  UndoableCommand (execute() / undo() -> bool)
             |                     |
             |                     v
             |               SceneDocument (pure data model)
             |                     |
             v                     v
     PersistenceService        StateStore (selection, tool, panel state, dirty rev)
     (SQLite / JSON Atomic)        |
                                   v
                                EventBus (typed signals)
                                   |
             +---------------------+---------------------+
             v                     v                     v
        UI Docks/Panels     Viewport & Gizmos     Toast / Status / History
```

## 2. Layer Dependency Matrix
| Layer | Directory | Allowed | Strictly Forbidden |
| :--- | :--- | :--- | :--- |
| Core | `src/core/` | Godot core, `src/commands/` | Any `scenes/`, `src/ui/`, `get_tree().current_scene` |
| Commands | `src/commands/` | `SceneDocument`, `UndoableCommand` | UI nodes, disk I/O |
| Input | `src/input/` | `InputEvent`, `EventBus`, `StateStore` | Direct mutation of `SceneDocument` |
| Theme | `src/theme/` | `design_tokens.json`, `Theme`, SVGs | `SceneDocument`, `CommandBus` |
| Viewport | `src/viewport/` | `EventBus`, `StateStore`, `CommandBus`, 3D | Coupling to inspector/sidebar NodePaths |
| UI | `src/ui/` | Buses, `ThemeBuilder`, `IconRegistry` | Mutating `SceneDocument` outside `CommandBus` |

## 3. Autoload Responsibilities
1. **`EventBus`** (`src/core/event_bus.gd`): Pure typed signal broker; zero autoload dependencies.
2. **`StateStore`** (`src/core/state_store.gd`): Session/UI state (selection IDs, active tool, snap config, active dock, dirty flag, safe-area inset rect). Emits changes via `EventBus`.
3. **`CommandBus`** (`src/core/command_bus.gd`): Validates & executes `UndoableCommand` instances, maintains bounded undo/redo stacks, supports drag/slider coalescing (`can_merge_with` / `merge_with`), tracks revision vs `saved_revision`.
4. **`PersistenceService`** (`src/core/persistence_service.gd`): Owns `PersistenceAdapter` interface with two interchangeable backends:
   - **Primary (optional plugin):** SQLite backend honoring `data/schemas/database.sql` (`PRAGMA foreign_keys = ON`).
   - **Default built-in fallback:** Atomic JSON store (`write temp -> flush -> rename`, backup `.bak`) so Day-1 builds work without `godot-sqlite`.

## 4. Command Safety Rules
- `execute(doc)` and `undo(doc)` must return `bool`; returning `false` leaves state unchanged and never enters undo history.
- Coalesce continuous transforms (gizmo drags, `SpinBox` scrubbing) into one undo entry using a transaction token or time window.
- Never throw unhandled nulls; report failures via tagged logs (`[Core]`, `[Command]`, `[Persist]`, `[Input]`, `[UI]`) + `EventBus` toast.

````

---
## FILE: `res://docs/02_SCENE_BLUEPRINTS.md`
- lines: 65 | bytes: 4796 | sha256: `9838bab85329`

````markdown
# 02 — Modular Scene Blueprints & UI Contracts

> Exact live NodePaths are always verified in `__generated__/scene_index.md`. Attach scripts directly in `.tscn` (never via runtime `set_script()`).

## 1. Main Workspace (`res://scenes/main/workspace.tscn`)
Root: `Control` (`Workspace`, full-rect anchors, applies Safe Area padding from `StateStore`).
```text
Workspace (Control)
├── %SafeAreaMargin (MarginContainer)   # Driven by DisplayServer.get_display_safe_area(screen)
│   └── Layout (VBoxContainer)
│       ├── TopBar (instance: topbar.tscn)          # MenuBar + save/undo/redo + project title
│       ├── MainSplit (HSplitContainer)             # Collapses cleanly to drawer/sheets on narrow mobile
│       │   ├── LeftDock (instance: sidebar.tscn)   # Hierarchy + AssetBrowser
│       │   ├── Center (VBoxContainer)
│       │   │   ├── ToolBar (instance: toolbar.tscn)
│       │   │   └── SceneView (instance: scene_view.tscn)
│       │   └── RightDock (TabContainer)            # Inspector + PropertiesHost
│       ├── TimelineDock (instance: timeline.tscn)  # Hidden & process_mode=DISABLED when collapsed
│       └── StatusBar (instance: statusbar.tscn)
└── OverlayLayer (CanvasLayer)                      # Popup, Preferences, Palette, Splash, AdjustLastOp, Toast, Tooltip
```

## 2. 3D Viewport (`res://scenes/viewport/viewport.tscn`)
```text
ViewportHost (SubViewportContainer)     # stretch = true
├── %RenderTarget (SubViewport)         # render_target_update_mode = WHEN_VISIBLE (2)!
│   ├── WorldRoot (Node3D)              # Instanced SceneDocument entities
│   ├── PreviewRoot (Node3D)            # Infinite grid, selection outline, transform gizmos
│   └── CameraRig (Node3D)              # Orbit / pan / zoom camera
└── Navigation (Control)                # mouse_filter = IGNORE (2) on container wrapper
    ├── %Compass (Control)              # Sync visible + process_mode together!
    └── %TouchPad (Control)             # Sync visible + process_mode together!
```

## 3. Core Component Scenes (`res://scenes/ui/`)
| Scene | Role | Key `%UniqueName` Nodes |
| :--- | :--- | :--- |
| `menubar.tscn` | File / Edit / View / Tools menus | `%MenuContainer` |
| `topbar.tscn` | Quick actions, undo/redo, dirty dot | `%ProjectTitle`, `%DirtyDot`, `%MenuHost` |
| `toolbar.tscn` | Select / Move / Rotate / Scale / Snap | `%ToolButtons`, `%SnapToggle` |
| `sidebar.tscn` | Collapsible dock host (`TabBar` sizing) | `%DockTabs` |
| `hierarchy.tscn` | Outliner (`Tree` with sticky foldable headers!) | `%EntityTree`, `%SearchEdit` |
| `asset_browser.tscn` | Asset library + `FuzzySearch` filter | `%AssetList`, `%FilterEdit` |
| `inspector.tscn` | Active entity summary | `%HeaderLabel`, `%SectionHost` |
| `properties.tscn` | Lightweight tab host ONLY (no 32 KB monolith!) | `%TabBar`, `%PageHost` |
| `scene_view.tscn` | Viewport frame + overlay badges | `%ViewportSlot`, `%CameraModeLabel` |
| `timeline.tscn` | Animation scrub & keyframes (collapsible) | `%ScrubSlider`, `%KeyList` |
| `statusbar.tscn` | Selection count, renderer, FPS, dirty status | `%StatusText`, `%RendererLabel` |
| `preferences.tscn` | Settings modal (data-driven category tabs) | `%CategoryList`, `%SettingHost` |
| `splash_screen.tscn` | Quick start & recent projects | `%RecentList`, `%NewProjectBtn` |
| `adjust_last_operation.tscn` | Compact contextual redo-params popover | `%ParamsHost`, `%TitleLabel` |
| `palette.tscn` | Command palette powered by `FuzzySearch` | `%QueryEdit`, `%ResultList` |
| `popup.tscn` | Reusable dialog (always explicit `title`) | `%TitleLabel`, `%BodyHost`, `%ConfirmBtn`, `%CancelBtn` |
| `toast.tscn` | Non-blocking notification (replaces `OS.alert`) | `%MessageLabel`, `%SeverityStripe` |
| `tooltip.tscn` | Hover/long-press tooltip (unified names!) | `%TitleLabel`, `%DescriptionLabel`, `%ShortcutLabel`, `%Divider` |
| `keycap.tscn` | Shortcut badge (`resize_font_to_fit = true`) | `%KeyLabel` |

## 4. Modular Properties Rule (`res://scenes/ui/properties/`)
Split Blender-style 15-category properties into small lazy-loaded sub-scenes (`tab_transform.tscn`, `tab_material.tscn`, `tab_light.tscn`, `tab_camera.tscn`, `tab_physics.tscn`, `tab_constraints.tscn`, etc.) hosted inside `properties.tscn`. Keep every `.tscn` under **12 KB**.

## 5. Control Hygiene
- Decorative panels/overlays must set `mouse_filter = MOUSE_FILTER_IGNORE (2)` so full-rect overlays never swallow viewport input.
- Collapsible panels must flip `visible` and `process_mode` together (`DISABLED = 4` when hidden, `INHERIT = 0` when shown).
- Zero emoji glyphs in UI buttons/tabs/labels; load crisp monochrome SVGs via `IconRegistry`.

````

---
## FILE: `res://docs/03_DATA_AND_TOKENS.md`
- lines: 28 | bytes: 2299 | sha256: `d2c87ede8a2f`

```markdown
# 03 — Unified Data Schema (10 Tables) & Design Tokens

## 1. Persistence Schema (`res://data/schemas/database.sql`)
All tables enforce `PRAGMA foreign_keys = ON`. Schema unifies studio scene data with proven app/keymap tables:
1. `schema_meta` — forward migration tracking (`schema_version`).
2. `app_settings` — global UI/editor preferences (never mixed with undo history).
3. `recent_projects` — MRU launcher list indexed by `last_opened_at DESC`.
4. `keymap_bindings` — composite `PRIMARY KEY (preset_name, action_id, context_scope)`.
5. `projects` — studio project metadata (`id`, `name`, `renderer`, timestamps).
6. `scenes` — project scenes (`id`, `project_id`, `name`, `is_main`).
7. `entities` — scene graph nodes (`parent_id` FK, `transform_json`, `sort_order`, `visible`, `locked`).
8. `entity_components` — modular JSON payload (`UNIQUE (entity_id, component_type)`).
9. `assets` — project asset catalog (`UNIQUE (project_id, res_path)`, optional `sha256`).
10. `command_history` — optional persisted undo log (`scene_id`, `revision`, `payload_json`).

**Atomic Fallback (`PersistenceAdapter` JSON backend):**
- Write serialized JSON to `<path>.tmp`, verify write succeeded & non-empty, rotate old `<path>` to `<path>.bak`, rename `<path>.tmp` -> `<path>`.
- Wrap multi-row SQLite mutations inside `BEGIN ... COMMIT` with explicit `ROLLBACK` on error.

## 2. Design Tokens (`res://data/tokens/design_tokens.json`)
Neutral dark studio palette (Blender-inspired) managed centrally by `ThemeBuilder`:
- **Colors:** `bg_base (#1D1F23)`, `bg_surface (#282828)`, `bg_elevated (#32353B)`, `border_subtle (#3C3F46)`, `border_focus (#4772B3)`, `text_primary (#E6E8EC)`, `text_secondary (#B4B8C0)`, `text_muted (#7C828E)`, `accent (#4772B3)`, `accent_hover (#5A84C4)`, `danger (#E05252)`, `warning (#D9A036)`, `success (#3FA870)`.
- **Spacing (4px rhythm):** `xs=4`, `sm=8`, `md=12`, `lg=16`, `xl=24`.
- **Touch metrics:** `touch_min_px=44`, `hit_padding=6`.
- **Typography:** `caption=11`, `body=13`, `subtitle=15`, `title=18`, `min_auto=10` (mapped to `minimum_font_size`).
- **Layout:** `topbar_h=40`, `toolbar_h=38`, `statusbar_h=24`, `dock_min_w=240`.
- **Avoid per-node `add_theme_*_override` sprawl:** route styling through `Theme` variations built by `ThemeBuilder`.

```

---
## FILE: `res://docs/04_GODOT_48_STANDARDS.md`
- lines: 35 | bytes: 3466 | sha256: `d356a1c490db`

```markdown
# 04 — Godot 4.8-stable Engineering Standards (Verified Dec 2026)

## 1. Critical Godot 4.8-stable API & Breaking Rules
- **Auto-resizing labels (`Label` / `RichTextLabel`):** Use **`resize_font_to_fit`**, **`minimum_font_size`**, **`maximum_font_size`** (read live value via `get_rendered_font_size()`). **DO NOT** use deprecated beta-1 names (`auto_font_size`, `min_font_size`, `max_font_size`) — they do not exist in 4.8-stable!
- **No `"""` triple-quoted comments:** Godot 4.8 warns on string literals used as comments. Use `#` / `##` exclusively.
- **No inner-class self-inheritance (`GH-121171`):** A script cannot extend its own nested class.
- **`SpinBox` formatting (`GH-103998`):** Prefer the new `format` string (for units/precision like `"%.2f m"`) instead of deprecated `prefix`/`suffix`.
- **`ClassDB.can_instantiate()` (`GH-123379`):** No longer checks global script `class_name`s. Use `ProjectSettings.get_global_class_list()` for script classes.
- **Dialogs (`GH-105550`):** Default dialog titles were reworked — always assign explicit `title` text.
- **`OS.alert()` on Android (`GH-120800`):** Blocking call — use non-blocking `toast.tscn` / `popup.tscn` overlays instead.
- **Export options (`GH-120721`):** Options without `PROPERTY_USAGE_STORAGE` are no longer saved.
- **`LookAtModifier3D.is_interpolating()` (`GH-121391`):** Fixed inverted return value from earlier versions.
- **Release export debugging (`GH-122213`):** Local debugger fails on release exports; always test with debug exports.
- **Editor tools/plugins (`GH-113051`):** `ScriptEditor` now inherits `EditorDock`; avoid deprecated `get_editor_main_screen()` APIs.
- **Networking (`GH-120725`):** `mbedTLS 4.1.0` / PSA Crypto — re-test any TLS endpoints if added later.

## 2. Modern Godot 4.8 Features to Leverage
- **`Tree` sticky foldable items (`GH-115697`):** Use in `hierarchy.tscn` so expanded parent headers stay pinned while scrolling.
- **`FuzzySearch` (native class):** Use in `palette.tscn` and `asset_browser.tscn` instead of bespoke fuzzy matchers.
- **`TabBar` `tab_sizing` (`GH-113385`):** Cleaner responsive dock/properties tabs.
- **Non-allocating physics space queries:** Reuse query parameters/results during continuous gizmo/ray picking.
- **Rendering portability:**
  - Decals now render in `Compatibility` renderer; sky shader `SCREEN_UV` bug is fixed (`GH-121676`).
  - If writing depth/NDC shaders across renderers, guard with `#if CURRENT_RENDERER == RENDERER_COMPATIBILITY` (`[-1, 1]` vs `[0, 1]` Z-range).
  - `hint_normal_roughness_texture` is Forward+ only (unavailable in Mobile and Compatibility).
  - Optional 4.8 optimizations: `rendering/textures/streaming/enabled` (`StreamedTexture2D`, 512 MB default budget) and `rendering/lights_and_shadows/contact_shadow/enabled` (verify support on target renderer).
- **`Theme` UI sound events (`GH-111455`):** Optional subtle feedback via central Theme.

## 3. GDScript Style & Quality Rules
- Strict typing everywhere; never write `var x := dict.get("k")` without an explicit type.
- Target `<= 500` lines per `.gd` file; extract focused helpers/commands early.
- Connect signals via `Callable`; disconnect autoload listeners in `_exit_tree()` on transient nodes.
- Use `snake_case` files/vars/funcs, `PascalCase` classes/nodes, `_snake_case` privates, `UPPER_SNAKE_CASE` constants, past-tense `snake_case` signals.
- Do not shadow built-ins (`str`, `len`, `hash`, `range`, `type`, `print`).

```

---
## FILE: `res://docs/05_MOBILE_TOUCH_AND_INPUT.md`
- lines: 25 | bytes: 2135 | sha256: `0b99f163d2d1`

```markdown
# 05 — Mobile, Touch, Safe Area & Multi-Device Input

## 1. GestureArbitrator (`res://src/input/gesture_arbitrator.gd`)
- Track active touch indices in a dictionary (`touch_id -> Vector2`).
- **Filter emulated mouse events:** ignore mouse events where `event.device == InputEvent.DEVICE_ID_EMULATION` (`-1`) while touch gestures are active so single drags never double-apply.
- Arbitration states: `IDLE` -> `PENDING_TAP` -> `ORBIT_1F` | `PAN_2F` | `PINCH_ZOOM_2F` | `GIZMO_DRAG`.
- Gizmo handle hits always take priority over camera orbit inside the viewport.
- Do **not** add duplicate-touch-press suppression hacks — Godot 4.8 fixed duplicate button press firing (`GH-120864`).

## 2. Native Godot 4.8 Touch Controls
- Godot 4.8 includes built-in touch support for `TextEdit`, `CodeEdit`, `TabBar`, and `PopupMenu` — prefer native controls over custom touch wrappers.
- Enforce `custom_minimum_size >= Vector2(44, 44)` on primary mobile action buttons (`touch_min_px`).

## 3. Android Safe Area & Display Cutouts
- Use Godot 4.8's screen-aware APIs: `DisplayServer.get_display_safe_area(screen)` and `DisplayServer.get_display_cutouts(screen)` (pass current window screen index).
- Apply insets on `%SafeAreaMargin` in `workspace.tscn` whenever window size or orientation changes (`get_viewport().size_changed`).
- Keep background fill edge-to-edge behind notches/bars; inset interactive chrome only.
- Use Godot 4.8's integrated Android SDK Manager when setting up export templates.

## 4. Control Quirks to Handle Correctly
- **`PopupMenu` checkable items:** `hide_on_checkable_item_selection` defaults to `true`. Set to `false` when multi-selecting toggles and flip check state inside `id_pressed`.
- **`OptionButton` two-way sync:** Setting `option_button.selected = idx` does **not** emit `item_selected` (safe for state->UI sync without feedback loops).
- **`Balloon` focus navigation (`GH-120631`):** Test D-pad/keyboard traversal across docks whenever layout changes.
- **`Alt+Enter` fullscreen:** Handled natively by `ui_toggle_fullscreen` (`display/window/size/enable_toggle_fullscreen_shortcut`); do not duplicate.

```

---
## FILE: `res://docs/06_RISK_REGISTER.md`
- lines: 21 | bytes: 2276 | sha256: `12c14ecd57b1`

```markdown
# 06 — Risk Register & Legacy Defect Elimination

| ID | Legacy Failure / Hidden Risk | Mitigation in v2.0 | Detection Gate |
| :--- | :--- | :--- | :--- |
| R-01 | Bundles 50-54.7 KB truncated by web reader | Hard `28000 B` UTF-8 cap + 2-pass build | Disk size & `END_OF_PART` verify |
| R-02 | Duplicate `_bundle/project_bundle.md` snapshot | Auto-exclude `_bundle/`, `ai_bundles/`, `ai_export/` | Exporter dir filter |
| R-03 | `Next:` URL pointed to `ai_bundles/` vs root | Single `base_raw_url` in `ai_bundle_config.json` | Single generator source |
| R-04 | Spec said `Mobile`, project ran `GL Compatibility` | Lock `gl_compatibility` (`GL Compatibility`) across all files | Auditor ERROR on mismatch |
| R-05 | Missing `[autoload]` & `run/main_scene` | Explicit M1/M2 contract in `project.godot` | Auditor WARN/ERROR |
| R-06 | `Tooltip` path drift (`Body/` vs `Margin/Content/`) | 100% `%UniqueName` + live `scene_index.md` | Auditor flags deep `get_node` |
| R-07 | Monolithic 32.7 KB `properties.tscn` | Split lazy sub-panels in `scenes/ui/properties/` | Target `< 12 KB` per `.tscn` |
| R-08 | `SubViewport` `UPDATE_ALWAYS (4)` wasted battery | Default `UPDATE_WHEN_VISIBLE (2)` | Auditor flags `ALWAYS (4)` |
| R-09 | `Compass` & `TouchPad` stuck `process_mode = 4` | Sync `visible` + `process_mode` in code | Auditor flags `DISABLED (4)` |
| R-10 | Runtime `set_script()` hack from old spec | Attach scripts directly in `.tscn` from Day 1 | Ban `.set_script(` in audit |
| R-11 | Beta-1 `auto_font_size` API crash in 4.8-stable | Use `resize_font_to_fit`, `minimum_font_size`, `maximum_font_size` | Code review / audit regex |
| R-12 | Godot 4.8 `"""` comment warning / inner-class bug | `#` comments only; flat inheritance | Auditor regex + compiler |
| R-13 | `OS.alert()` freezes Android UI thread | Non-blocking `toast.tscn` / `popup.tscn` | Ban `OS.alert(` in UI code |
| R-14 | Double touch/emulated mouse drags | Filter `DEVICE_ID_EMULATION (-1)` in `GestureArbitrator` | Unit/device touch test |
| R-15 | Depth/sky shader Z-range bug across renderers | Use `CURRENT_RENDERER == RENDERER_COMPATIBILITY` guard | Shader review on switch |
| R-16 | Secret/token leak to public GitHub repo | `.gitignore` + secret prefix scanner | Auditor ERROR (redacted) |

```

---
## FILE: `res://docs/07_ROADMAP_MILESTONES.md`
- lines: 34 | bytes: 2504 | sha256: `d57074d19359`

```markdown
# 07 — Implementation Roadmap & Definition of Done

## M0 — Foundation & Verified Context (Current)
- [x] Folder skeleton, docs `00..08`, starter `database.sql` (10 tables), `design_tokens.json`, `.gitignore`.
- [ ] Set `project.godot` renderer = `gl_compatibility` (desktop + mobile) and Jolt Physics 3D.
- [ ] Run `ai_bundle_exporter.gd` -> `Verified: YES`, push `ai_export/`.

## M1 — Core Engine Layer (Headless-Testable)
- Implement `event_bus.gd`, `state_store.gd`, `undoable_command.gd`, `command_bus.gd`, `scene_document.gd`.
- Register autoloads in `project.godot` (`EventBus`, `StateStore`, `CommandBus`, `PersistenceService` stub).
- Write `res://tests/` unit tests for execute, undo, redo, validation failure rollback, and coalescing.
- **DoD:** Zero compiler warnings, `ERRORS: 0`, core tests pass headless.

## M2 — Design System & Workspace Shell
- Implement `theme_builder.gd` (reads `design_tokens.json`), `icon_registry.gd` (SVG only, zero emoji).
- Build `workspace.tscn` (set as `run/main_scene`), `topbar`, `menubar`, `toolbar`, `sidebar`, `hierarchy` (sticky `Tree` headers), `inspector`, `statusbar`, `palette` (`FuzzySearch`), `toast`, `popup`, `tooltip`, `keycap` (`resize_font_to_fit`), `splash_screen`.
- **DoD:** Workspace launches at desktop + phone aspect ratios with Safe Area padding applied.

## M3 — 3D Viewport, GestureArbitrator & Gizmos
- Build `viewport.tscn` (`UPDATE_WHEN_VISIBLE = 2`) and `viewport_gizmos.gd` (sync `visible` + `process_mode`).
- Implement `gesture_arbitrator.gd` (orbit/pan/pinch/gizmo priority, filters `DEVICE_ID_EMULATION = -1`).
- Build `properties.tscn` host + initial modular sub-scenes (`tab_transform.tscn`, `tab_material.tscn`).
- **DoD:** Touch + mouse orbit/pan/zoom/transform undo work smoothly without double events.

## M4 — Persistence, Preferences & Keymaps
- Implement `persistence_service.gd` with JSON atomic fallback (`tmp -> bak -> rename`) + optional SQLite adapter (`database.sql`).
- Wire `preferences.tscn`, `recent_projects`, `keymap_bindings`, dirty indicator, and New/Open/Save/Save As.
- **DoD:** Round-trip save/load preserves scene graph, components, settings, and keymaps.

## M5 — QA, Profiling & Release Hardening
- Resolve or justify every `[WARN]` in `__generated__/audit_report.md`.
- Profile draw calls, VRAM (consider `rendering/textures/streaming/enabled`), and `multi_bounce_occlusion` cost.
- Test debug export on target Android device (remember: local debugger fails on release exports).

```

<!-- END_OF_PART: bundle_01.md | PART: 1/3 | BYTES: 27637/28000 | ENTRIES: 11 | NEXT: bundle_02.md -->
