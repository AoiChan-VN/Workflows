# AI Bundle Part 1/5
> File: `bundle_01.md` | Next: https://raw.githubusercontent.com/AoiChan-VN/Workflows/refs/heads/main/bundle_02.md
> Generated: 2026-12-20 15:50:41 UTC | Engine: Godot 4.8-stable (official)
> Integrity: Verify the final line `END_OF_PART` below before proceeding.

---
## FILE: `res://__generated__/audit_report.md`
- lines: 55 | bytes: 5134 | sha256: `e07af50eb07a`

```markdown
# Static Project Audit Report (Auto-Generated)

- **Project:** `AOI-Studio`
- **Source files scanned:** 18
- **Rendering method:** `gl_compatibility` (mobile: `gl_compatibility`)
- **Features:** `PackedStringArray("4.8", "GL Compatibility")`
- **Main scene:** ``
- **3D Physics engine:** `Jolt Physics`
- **Errors:** 3 | **Warnings:** 38

## Errors
- [ERROR] [res://tools/ai_bundler_export.gd] Line 710: Beta-1 font property name! Use resize_font_to_fit / minimum_font_size / maximum_font_size.
- [ERROR] [res://tools/project_bootstrap.gd] Line 370: Beta-1 font property name! Use resize_font_to_fit / minimum_font_size / maximum_font_size.
- [ERROR] [res://tools/project_bootstrap.gd] Line 451: Beta-1 font property name! Use resize_font_to_fit / minimum_font_size / maximum_font_size.

## Warnings
- [WARN] [project.godot] application/run/main_scene is NOT set.
- [WARN] [project.godot] No [autoload] section configured (expected: ["EventBus", "StateStore", "CommandBus", "PersistenceService"]).
- [WARN] [project.godot] Expected autoload 'EventBus' missing from [autoload].
- [WARN] [project.godot] Expected autoload 'StateStore' missing from [autoload].
- [WARN] [project.godot] Expected autoload 'CommandBus' missing from [autoload].
- [WARN] [project.godot] Expected autoload 'PersistenceService' missing from [autoload].
- [WARN] [res://tools/ai_bundler_export.gd] Large script (1103 lines > 500). Consider splitting responsibilities.
- [WARN] [res://tools/ai_bundler_export.gd] Line 460: Referenced path not found on disk: res://_bundle
- [WARN] [res://tools/ai_bundler_export.gd] Line 460: Referenced path not found on disk: res://ai_bundles
- [WARN] [res://tools/ai_bundler_export.gd] Line 712: OS.alert() blocks on Android in Godot 4.8. Use toast.tscn / popup.tscn.
- [WARN] [res://tools/ai_bundler_export.gd] Line 713: OS.alert() blocks on Android in Godot 4.8. Use toast.tscn / popup.tscn.
- [WARN] [res://tools/ai_bundler_export.gd] Line 714: Runtime set_script() discouraged in v2.0. Attach scripts directly in .tscn.
- [WARN] [res://tools/ai_bundler_export.gd] Line 741: Referenced path not found on disk: res://tools/ai_bundle_exporter.gd
- [WARN] [res://tools/project_bootstrap.gd] Large script (717 lines > 500). Consider splitting responsibilities.
- [WARN] [res://tools/project_bootstrap.gd] Line 25: Referenced path not found on disk: res://assets/icons
- [WARN] [res://tools/project_bootstrap.gd] Line 28: Referenced path not found on disk: res://src/input
- [WARN] [res://tools/project_bootstrap.gd] Line 35: Referenced path not found on disk: res://scenes/ui/properties
- [WARN] [res://tools/project_bootstrap.gd] Line 42: Referenced path not found on disk: res://assets/icons
- [WARN] [res://tools/project_bootstrap.gd] Line 45: Referenced path not found on disk: res://src/input
- [WARN] [res://tools/project_bootstrap.gd] Line 52: Referenced path not found on disk: res://scenes/ui/properties
- [WARN] [res://tools/project_bootstrap.gd] Line 91: Referenced path not found on disk: res://docs/04_GODOT_48_STANDARDS.md
- [WARN] [res://tools/project_bootstrap.gd] Line 92: Referenced path not found on disk: res://docs/05_MOBILE_TOUCH_AND_INPUT.md
- [WARN] [res://tools/project_bootstrap.gd] Line 93: Referenced path not found on disk: res://docs/06_RISK_REGISTER.md
- [WARN] [res://tools/project_bootstrap.gd] Line 94: Referenced path not found on disk: res://docs/07_ROADMAP_MILESTONES.md
- [WARN] [res://tools/project_bootstrap.gd] Line 95: Referenced path not found on disk: res://docs/08_AI_WORKFLOW_GUIDE.md
- [WARN] [res://tools/project_bootstrap.gd] Line 124: Referenced path not found on disk: res://scenes/main/workspace.tscn
- [WARN] [res://tools/project_bootstrap.gd] Line 128: Referenced path not found on disk: res://tools/ai_bundle_exporter.gd
- [WARN] [res://tools/project_bootstrap.gd] Line 141: Referenced path not found on disk: res://tools/ai_bundle_exporter.gd
- [WARN] [res://tools/project_bootstrap.gd] Line 184: Referenced path not found on disk: res://assets/icons/
- [WARN] [res://tools/project_bootstrap.gd] Line 191: Referenced path not found on disk: res://scenes/main/workspace.tscn
- [WARN] [res://tools/project_bootstrap.gd] Line 268: Referenced path not found on disk: res://scenes/main/workspace.tscn
- [WARN] [res://tools/project_bootstrap.gd] Line 286: Referenced path not found on disk: res://scenes/viewport/viewport.tscn
- [WARN] [res://tools/project_bootstrap.gd] Line 321: Referenced path not found on disk: res://scenes/ui/properties/
- [WARN] [res://tools/project_bootstrap.gd] Line 376: OS.alert() blocks on Android in Godot 4.8. Use toast.tscn / popup.tscn.
- [WARN] [res://tools/project_bootstrap.gd] Line 409: Referenced path not found on disk: res://src/input/gesture_arbitrator.gd
- [WARN] [res://tools/project_bootstrap.gd] Line 450: Runtime set_script() discouraged in v2.0. Attach scripts directly in .tscn.
- [WARN] [res://tools/project_bootstrap.gd] Line 453: OS.alert() blocks on Android in Godot 4.8. Use toast.tscn / popup.tscn.
- [WARN] [res://tools/project_bootstrap.gd] Line 505: Referenced path not found on disk: res://tools/ai_bundle_exporter.gd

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
- lines: 36 | bytes: 2166 | sha256: `94947ba6bf52`

```markdown
# 00 — Project Charter: AOI-Studio v2

- **Created:** 2026-12-20 12:56:18 UTC
- **Engine:** `Godot 4.8-stable (official)` (strictly typed GDScript)
- **Status:** Clean v2 Architecture Blueprint (starting from blank project)

## 1. Vision & Scope
AOI-Studio v2 is a modular 3D scene/studio editor application built on Godot 4.8-stable with:
- Unidirectional event/command/state core (`EventBus`, `StateStore`, `CommandBus`, `PersistenceService`).
- Reversible editing workflow via `UndoableCommand` history.
- Token-driven UI theme (`design_tokens.json` -> `ThemeBuilder`).
- Dockable/panelized workspace shell with embedded 3D `SubViewport` and navigation gizmos.
- Local SQLite-ready persistence schema with explicit migrations and atomic transactions.

## 2. Locked Technical Decisions (Single Source of Truth)
| Decision | Locked Value | Rationale |
| :--- | :--- | :--- |
| Rendering method | `gl_compatibility` (`GL Compatibility`) | Must match `project.godot` AND `ai_bundle_config.json` exactly | 
| Mobile rendering method | `gl_compatibility` | Avoid accidental fallback mismatch across desktop/mobile | 
| Main scene | `res://scenes/main/workspace.tscn` | Single workspace entrypoint |
| Autoload order | `EventBus` -> `StateStore` -> `CommandBus` -> `PersistenceService` | Deterministic initialization |
| Scene node lookup | `%UniqueName` or `@export` Node | Prevents fragile NodePath drift |
| Context bundle cap | `28000 bytes` UTF-8 per part | Prevents web/URL truncation | 
| Controller unfocused input | Disabled by default (Godot 4.8 behavior) | Enable explicitly only if required |

## 3. Non-Goals (Out of Scope for M0-M2)
- Real-time multiplayer / cloud sync.
- Custom C++/GDExtension plugins until profiling proves a bottleneck.
- Ad-hoc UI-side state mutations bypassing `CommandBus`.

## 4. Source of Truth Hierarchy
1. Actual `project.godot` & `.tscn` trees (auto-audited into `__generated__/scene_index.md`).
2. `docs/00..07_*.md` architectural intent & invariants.
3. Source code in `src/` and schemas in `data/`.
If prose docs ever disagree with real `.tscn` or `project.godot`, **fix the mismatch immediately** before coding features.

```

---
## FILE: `res://docs/01_SYSTEM_ARCHITECTURE.md`
- lines: 51 | bytes: 3096 | sha256: `510e82631601`

````markdown
# 01 — System Architecture & Module Boundaries

## 1. High-Level Data Flow (Unidirectional)
```text
User Input (UI Panels / Shortcuts / Viewport Gizmos)
        |
        v
  CommandBus  ----> UndoableCommand (execute() / undo() -> bool)
        |                 |
        |                 v
        |           SceneDocument (pure data model)
        |                 |
        v                 v
  PersistenceService   StateStore (UI/session state, selection, active tool)
                          |
                          v
                       EventBus (typed signals)
                          |
          +---------------+---------------+
          v               v               v
     UI Panels     Viewport/Gizmos   Status/Toast/History
```

## 2. Module Responsibilities & Dependency Rules
| Layer | Folder | Allowed Dependencies | Forbidden Dependencies |
| :--- | :--- | :--- | :--- |
| Core | `src/core/` | Godot built-ins, `src/commands/` | Any `scenes/`, `src/ui/`, `get_tree().current_scene` |
| Commands | `src/commands/` | `src/core/scene_document.gd`, `UndoableCommand` | UI nodes, direct file I/O |
| Theme | `src/theme/` | `data/tokens/design_tokens.json`, `Theme` API | `SceneDocument`, `CommandBus` |
| Viewport | `src/viewport/` | `EventBus`, `StateStore`, `CommandBus`, 3D nodes | Specific inspector/sidebar UI paths |
| UI | `src/ui/` | `EventBus`, `StateStore`, `CommandBus`, `ThemeBuilder`, `IconRegistry` | Direct mutation of `SceneDocument` bypassing `CommandBus` |

## 3. Autoload Initialization Order
1. `EventBus` (`res://src/core/event_bus.gd`): Pure signal hub; zero dependencies on other autoloads.
2. `StateStore` (`res://src/core/state_store.gd`): Holds reactive app state (selection, active tool, panel visibility, dirty flag, active scene id). Emits through `EventBus`.
3. `CommandBus` (`res://src/core/command_bus.gd`): Executes `UndoableCommand` instances, maintains bounded undo/redo stacks, supports coalescing/batching for drags/sliders.
4. `PersistenceService` (`res://src/core/persistence_service.gd`): Save/load queue, schema version check, atomic writes, backup rotation.

## 4. Command Lifecycle Contract
- Every `UndoableCommand` subclass implements:
  - `execute(doc: SceneDocument) -> bool` (returns `false` on validation failure without leaving partial state).
  - `undo(doc: SceneDocument) -> bool` (restores exact prior snapshot).
  - `can_merge_with(other: UndoableCommand) -> bool` and `merge_with(other: UndoableCommand) -> void` (optional, for slider/gizmo drag coalescing).
  - `get_label() -> String` (for Undo/Redo UI display).
- Failed commands **must not** enter the undo stack.
- Undo stack cleared on new project load; dirty flag updated whenever stack revision != last_saved_revision.

## 5. Error Handling Strategy
- Never swallow `Error` or `false` silently; log contextual tag (`[Core]`, `[Command]`, `[Persistence]`, `[UI]`) and emit a user-facing notification via `EventBus` for recoverable failures.
- All persistence operations validate foreign keys and write atomically (transaction or temp file + rename).

````

---
## FILE: `res://docs/02_SCENE_BLUEPRINTS.md`
- lines: 58 | bytes: 3924 | sha256: `46dc8d7196d1`

````markdown
# 02 — Scene Blueprints & UI Contracts

> Note: This file defines the **intended structure & contracts**. Once `.tscn` files are built, exact live NodePaths are auto-verified in `__generated__/scene_index.md`.

## 1. Main Workspace (`res://scenes/main/workspace.tscn`)
Root: `Control` (`Workspace`, anchors full rect, script `res://src/ui/workspace_controller.gd`).
```text
Workspace (Control)
├── TopBar (PanelContainer)           # MenuBar + quick actions + project title
├── MainSplit (HSplitContainer)
│   ├── LeftDock (TabContainer)       # Hierarchy + AssetBrowser
│   ├── CenterColumn (VBoxContainer)
│   │   ├── ToolBar (PanelContainer)  # Select / Move / Rotate / Scale / Snap toggles
│   │   └── SceneView (Control)       # Hosts embedded viewport.tscn
│   └── RightDock (TabContainer)      # Inspector + Properties
├── StatusBar (PanelContainer)        # Selection count, FPS/renderer, dirty indicator
└── OverlayLayer (CanvasLayer)        # Modal Popup, Command Palette, Toast stack, Tooltip
```

## 2. 3D Viewport (`res://scenes/viewport/viewport.tscn`)
```text
ViewportHost (SubViewportContainer)   # stretch = true
├── %RenderTarget (SubViewport)       # render_target_update_mode = WHEN_VISIBLE (2)!
│   ├── WorldRoot (Node3D)            # Spawned SceneDocument entities
│   ├── PreviewRoot (Node3D)          # Grid, gizmo handles, placement preview
│   └── CameraRig (Node3D)            # Orbit / pan / zoom camera controller
└── Navigation (Control)              # Mouse filter PASS
    ├── %Compass (Control)            # Sync visible + process_mode together!
    └── %TouchPad (Control)           # Sync visible + process_mode together!
```
**Viewport Mandatory Rules:**
- Use `render_target_update_mode = 2` (`UPDATE_WHEN_VISIBLE`) by default; only switch to `4` (`UPDATE_ALWAYS`) with written justification.
- Never leave `Compass` or `TouchPad` with `process_mode = 4` (`DISABLED`) in `.tscn` unless toggled explicitly to `PROCESS_MODE_INHERIT (0)` in `viewport_gizmos.gd` when enabled.
- Test touch buttons without legacy duplicate-press hacks (fixed in Godot 4.8-stable).

## 3. Shared Component Scene List (`res://scenes/ui/`)
| Scene | Purpose | Key `%UniqueName` Contract |
| :--- | :--- | :--- |
| `menubar.tscn` | File / Edit / View / Tools menus | `%MenuContainer` |
| `topbar.tscn` | Header bar, save state, play/preview | `%ProjectTitle`, `%DirtyDot` |
| `toolbar.tscn` | Active tool & snap toggles | `%ToolButtons`, `%SnapToggle` |
| `sidebar.tscn` | Collapsible dock host | `%DockTabs` |
| `hierarchy.tscn` | Scene entity tree | `%EntityTree`, `%SearchEdit` |
| `asset_browser.tscn` | Project asset grid/list | `%AssetList`, `%FilterEdit` |
| `inspector.tscn` | Selected entity summary | `%HeaderLabel`, `%SectionHost` |
| `properties.tscn` | Detailed transform/component fields | `%TransformSection`, `%ConstraintsToggle` |
| `scene_view.tscn` | Viewport framing + view overlays | `%ViewportSlot`, `%CameraModeLabel` |
| `statusbar.tscn` | Bottom info strip | `%StatusText`, `%RendererLabel` |
| `palette.tscn` | Quick command palette modal | `%QueryEdit`, `%ResultList` |
| `popup.tscn` | Generic confirmation/dialog | `%TitleLabel`, `%BodyHost`, `%ConfirmBtn`, `%CancelBtn` |
| `toast.tscn` | Ephemeral notification | `%MessageLabel`, `%SeverityStripe` |
| `tooltip.tscn` | Hover tooltip (avoids old path drift!) | `%TitleLabel`, `%DescriptionLabel`, `%ShortcutLabel`, `%Divider` |
| `keycap.tscn` | Keyboard shortcut badge | `%KeyLabel` |

## 4. Layout & Font Hygiene (Godot 4.8)
- All dynamic labels prone to tight containers (`Keycap`, `Toast`, `StatusBar`, `ToolBar`) may use Godot 4.8's `auto_font_size` with explicit `min_font_size` / `max_font_size` instead of custom resize scripts.
- Every interactive control exposes keyboard focus or shortcut hint cleanly.

````

---
## FILE: `res://docs/03_DATA_AND_TOKENS.md`
- lines: 31 | bytes: 2181 | sha256: `e46713c16ebc`

```markdown
# 03 — Data Persistence Schema & Design Tokens Contract

## 1. Persistence Schema (`res://data/schemas/database.sql`)
Core relational model (SQLite-compatible, `PRAGMA foreign_keys = ON`):
- `schema_meta`: tracks `schema_version` for safe forward migrations.
- `projects`: top-level studio project metadata (`id`, `name`, `renderer`, timestamps).
- `scenes`: scenes belonging to a project (`id`, `project_id`, `name`, `is_main`).
- `entities`: scene graph nodes with self-referencing `parent_id`, `transform_json`, `sort_order`, `visible`, `locked`.
- `entity_components`: modular key/JSON payload attached per entity (unique `(entity_id, component_type)`).
- `assets`: registered asset metadata (`id`, `project_id`, `res_path`, `kind`, `sha256`).
- `command_history`: optional serialized undo log scoped by `scene_id` + `revision`.
- `app_settings`: UI/session preferences **separated** from project undo history.

**Persistence Invariants:**
- Always enable `PRAGMA foreign_keys = ON` on connection open.
- Never commit transient UI hover/selection state in the same transaction as `entities`.
- Wrap multi-row edits in `BEGIN ... COMMIT` with explicit `ROLLBACK` on error.
- Store UTC ISO-8601 timestamps consistently.

## 2. Design Tokens (`res://data/tokens/design_tokens.json`)
`ThemeBuilder` builds the global Godot `Theme` strictly from `design_tokens.json` — no random hardcoded hex colors inside UI scripts.
- `colors`: semantic roles (`bg_base`, `bg_surface`, `bg_elevated`, `border_subtle`, `border_focus`, `text_primary`, `text_secondary`, `text_muted`, `accent`, `accent_hover`, `danger`, `warning`, `success`).
- `spacing`: 4px-base rhythm (`xs=4`, `sm=8`, `md=12`, `lg=16`, `xl=24`).
- `radius`: corner radii (`sm=4`, `md=6`, `lg=10`).
- `typography`: font sizes (`caption=11`, `body=13`, `subtitle=15`, `title=18`, `min_auto=10`).
- `layout`: chrome dimensions (`topbar_h=38`, `toolbar_h=36`, `statusbar_h=24`, `dock_min_w=240`).

## 3. Versioning Rule
- When changing `database.sql`, bump `schema_version` and write an explicit migration note.
- When adding UI colors/sizes, add the semantic key to `design_tokens.json` first, then expose via `ThemeBuilder`.

```

---
## FILE: `res://docs/04_CODING_STANDARDS_GODOT48.md`
- lines: 36 | bytes: 2328 | sha256: `b36b47c1a255`

```markdown
# 04 — Godot 4.8-stable Coding Standards

## 1. Strict GDScript Typing & Godot 4.8 Compliance
- Always type parameters, return values, and variables (avoid untyped `:=` from `Dictionary.get()` or `Variant`).
- **NO `"""` triple-quote string literals as comments** — Godot 4.8-stable warns on string literals used as comments. Use `#` and `##` doc comments exclusively.
- **NO inner class acting as base class for its own outer script** (Godot 4.8 error/restriction).
- **Touch input:** do not keep legacy duplicate-press workarounds; Godot 4.8 fixed duplicate touch button press firing.
- **Controller focus:** new Godot 4.8 projects ignore controller input when unfocused — document explicitly if changing this setting.
- **Text fitting:** prefer `Label` / `RichTextLabel` `auto_font_size` (`min_font_size`, `max_font_size`) over ad-hoc manual resize loops.

## 2. File & Function Hygiene
- Target `<= 500` lines per `.gd` script (audited automatically by `ai_bundle_exporter.gd`).
- Avoid shadowing built-ins (`str`, `len`, `hash`, `range`, `type`, `print`).
- Prefer early returns over deep nesting.
- One `UndoableCommand` subclass per focused operation (or grouped closely by domain).

## 3. Scene Node Access
- Preferred: `@onready var title_label: Label = %TitleLabel` or `@export var title_label: Label`.
- Discouraged (flagged by auditor): `get_node("Margin/Content/Title")` or `$"A/B/C"` deep relative paths.
- Always guard nullable nodes when scenes can be instanced partially in tests.

## 4. Signals & Lifecycle
- Connect signals via `Callable` (`sig.connect(_on_event)`), never legacy string names.
- Disconnect listeners in `_exit_tree()` when subscribing to long-lived autoloads (`EventBus`, `StateStore`) from transient controls/popups.
- Never emit `EventBus` signals inside constructors (`_init`).

## 5. Naming Conventions
| Item | Style | Example |
| :--- | :--- | :--- |
| Files / folders | `snake_case` | `command_bus.gd`, `asset_browser.tscn` |
| `class_name` / nodes | `PascalCase` | `UndoableCommand`, `RenderTarget` |
| Functions / vars | `snake_case` | `execute_command()`, `active_tool` |
| Private members | `_snake_case` | `_undo_stack`, `_apply_theme()` |
| Constants | `UPPER_SNAKE_CASE` | `MAX_UNDO_DEPTH` |
| Signals | past-tense `snake_case` | `selection_changed`, `command_executed` |

```

---
## FILE: `res://docs/05_RISK_REGISTER.md`
- lines: 21 | bytes: 2193 | sha256: `85f0ddb6be13`

```markdown
# 05 — Risk Register & Legacy Pitfall Prevention

This register explicitly prevents every defect encountered in the previous project snapshot:

| ID | Legacy Issue / Potential Failure | Prevention Mechanism | Verification Gate |
| :--- | :--- | :--- | :--- |
| R-01 | Bundle files exceeded web-fetch limit (~50-54 KB truncated) | Hard `MAX_PART_BYTES = 28000` UTF-8 cap + 2-pass build | Post-write byte check + `END_OF_PART` | 
| R-02 | Duplicate snapshot `_bundle/project_bundle.md` wasted 3 parts | Exclude `_bundle/`, `ai_bundles/`, `ai_export/` | Automated dir exclusion in exporter |
| R-03 | `Next:` URL pointed to `ai_bundles/` while repo used root | Single `base_raw_url` in `ai_bundle_config.json` | Manifest + header generated from 1 constant |
| R-04 | Spec said `Mobile`, `project.godot` ran `GL Compatibility` | Lock `gl_compatibility` (`GL Compatibility`) in Charter + config | Auditor ERROR on renderer/feature mismatch | 
| R-05 | Missing `[autoload]` and `run/main_scene` in `project.godot` | Explicit autoload contract in Milestone M1 | Auditor WARN/ERROR on missing entries |
| R-06 | Spec wrote `Tooltip` `Body/...`, scene used `Margin/Content/...` | Use `%UniqueName` + auto-generated `scene_index.md` | Auditor flags deep `get_node("A/B")` |
| R-07 | `SubViewport` left at `render_target_update_mode = 4` (`ALWAYS`) | Default to `WHEN_VISIBLE (2)` | Auditor flags `rt_update=ALWAYS(4)` |
| R-08 | `Compass` & `TouchPad` both had `process_mode = 4` (`DISABLED`) | Toggle `visible` + `process_mode` together in code | Auditor flags every `process_mode=DISABLED(4)` |
| R-09 | Godot 4.8 `"""` comment warnings & nested inheritance bug | Coding rules doc + regex check | Auditor flags standalone `"""` lines |
| R-10 | Accidental API key/token commit to public GitHub repo | `.gitignore` + secret prefix scanner | Auditor ERROR (redacts secret value) |
| R-11 | Out-of-sync duplicate `class_name` or dead `res://` strings | Project-wide `.gd` + `.tscn` scan | Auditor ERROR/WARN per milestone |

## Rule When Updating This Register
Whenever a real bug escapes into a build, record a new `R-XX` entry explaining **how to automate detection** so it can never recur silently.

```

---
## FILE: `res://docs/06_ROADMAP_MILESTONES.md`
- lines: 36 | bytes: 2184 | sha256: `c1a5314925bb`

```markdown
# 06 — Implementation Roadmap & Milestones

## M0 — Project Foundation & Tooling (Current)
- [x] Folder skeleton & blueprint docs (`docs/00..07_*.md`).
- [x] Starter `database.sql`, `design_tokens.json`, `.gitignore`, `ai_bundle_config.json`.
- [ ] Configure `project.godot` renderer (`gl_compatibility`) matching `ai_bundle_config.json`.
- [ ] First verified export (`ai_export/00_MANIFEST.md` + `bundle_XX.md`, all <= 28 KB).

## M1 — Core Event, State, Command & Document Layer
- Build `event_bus.gd`, `state_store.gd`, `undoable_command.gd`, `command_bus.gd`, `scene_document.gd`.
- Register autoloads in `project.godot` (`EventBus`, `StateStore`, `CommandBus`, `PersistenceService` stub).
- Add minimal headless unit tests under `res://tests/` verifying execute/undo/redo/coalescing.
- **DoD:** `ERRORS: 0`, zero warnings in Godot 4.8, core tests pass.

## M2 — Theme System & Workspace Shell
- Build `theme_builder.gd` reading `data/tokens/design_tokens.json` + `icon_registry.gd`.
- Build `workspace.tscn` as `run/main_scene` with dock panels using `%UniqueName`.
- Build `tooltip.tscn`, `toast.tscn`, `popup.tscn`, `keycap.tscn`, `palette.tscn`.
- **DoD:** Workspace launches cleanly with theme applied; zero hardcoded deep NodePaths.

## M3 — 3D Viewport, Camera Rig & Gizmos
- Build `viewport.tscn` with `SubViewport` set to `UPDATE_WHEN_VISIBLE (2)`.
- Implement `viewport_gizmos.gd` synchronizing `visible` + `process_mode` on `Compass` and `TouchPad`.
- Connect transform gizmo drags into coalesced `UndoableCommand` calls.
- **DoD:** Smooth orbit/pan/zoom/selection with undoable transforms.

## M4 — Persistence & Command Catalog
- Implement `persistence_service.gd` against `data/schemas/database.sql` (migrations + atomic saves).
- Wire New/Open/Save/Save As, dirty indicator, and recovery prompt.
- **DoD:** Round-trip save/load preserves full scene graph + components.

## M5 — QA, Performance & Hardening
- Verify every `[WARN]` in `__generated__/audit_report.md` is fixed or explicitly justified.
- Test target resolution scaling, keyboard shortcuts, and mobile/touch input paths.
- Profile FPS & draw calls on target renderer (`gl_compatibility`).

```

---
## FILE: `res://docs/07_AI_WORKFLOW_GUIDE.md`
- lines: 27 | bytes: 1386 | sha256: `c0576e6e7bae`

```markdown
# 07 — AI Collaboration & Context Export Workflow

## 1. Export Before Every Major Prompt
1. Open `res://tools/ai_bundle_exporter.gd` in Godot Script Editor.
2. Press **`Ctrl+Shift+X`** (`File -> Run`).
3. Confirm Output console shows:
   - `[OK] bundle_XX.md (... / 28000 bytes)` for every part.
   - `[OK] 00_MANIFEST.md (... / 20000 bytes)`.
   - `Verified: YES`.
4. Review any `[ERROR]` or `[WARN]` in `ai_export/` (`__generated__/audit_report.md`).

## 2. Publish to GitHub
- Push the contents of `res://ai_export/` to the exact location matching `base_raw_url`:
  `https://raw.githubusercontent.com/AoiChan-VN/Workflows/refs/heads/main`
- Never commit `.godot/`, old `_bundle/`, or secrets.

## 3. Reading Protocol in Chat
1. Paste `00_MANIFEST.md` URL first.
2. Paste **one Batch per turn** directly from the `## Copy-Paste Batch URLs` section.
   *(Important: the chat web reader only opens URLs pasted directly in the user message.)*
3. Verify `<!-- END_OF_PART: ... -->` on every single file before moving to the next batch.
4. Never ask to rewrite code based on a `[CHUNK k/N]` file until all chunks `1..N` are read.
5. Always treat `__generated__/scene_index.md` as authoritative for `.tscn` NodePaths.

## 4. Safe Change Loop
1. Read full context -> 2. Agree on small milestone diff -> 3. Edit code -> 4. Run in Godot 4.8 -> 5. Re-export bundle -> 6. Verify `ERRORS: 0`.

```

<!-- END_OF_PART: bundle_01.md | PART: 1/5 | BYTES: 27564/28000 | ENTRIES: 11 | NEXT: bundle_02.md -->
