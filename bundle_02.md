# AI Bundle Part 2/3
> File: `bundle_02.md` | Next: https://raw.githubusercontent.com/AoiChan-VN/Workflows/refs/heads/main/bundle_03.md
> Generated: 2026-12-20 16:44:38 UTC | Engine: Godot 4.8-stable (official)
> Integrity: Verify the final line `END_OF_PART` below before proceeding.

---
## FILE: `res://docs/08_AI_WORKFLOW_GUIDE.md`
- lines: 18 | bytes: 975 | sha256: `aaaea5ff8d45`

```markdown
# 08 — AI Context Export & Reading Protocol

## 1. Before Starting Any Milestone
1. Run `res://tools/ai_bundle_exporter.gd` (`Ctrl+Shift+X`).
2. Confirm every output line reports `[OK] ... (<= 28000 bytes)` and `Verified: YES`.
3. Push ONLY `res://ai_export/` contents to the folder matching `base_raw_url`:
   `https://raw.githubusercontent.com/AoiChan-VN/Workflows/refs/heads/main`

## 2. Chat Reading Rules
1. Paste `00_MANIFEST.md` raw URL first.
2. Paste **1 Batch per turn** directly in your message (chat reader only opens URLs present in the user prompt).
3. Confirm the last line `<!-- END_OF_PART: bundle_XX.md | ... -->` on every link before continuing.
4. Never conclude on a `[CHUNK k/N]` file until all chunks `1..N` are read.
5. Always treat `__generated__/scene_index.md` as truth for live `.tscn` NodePaths.

## 3. Iteration Loop
Read full context -> Plan small diff -> Implement in Godot 4.8 -> Run tests/device check -> Re-export -> Confirm `ERRORS: 0`.

```

---
## FILE: `res://data/schemas/database.sql`
- lines: 100 | bytes: 3231 | sha256: `8f518a6cab53`

```sql
-- AOI-Studio v2.0 Unified Schema (10 tables, SQLite-compatible)
PRAGMA foreign_keys = ON;

CREATE TABLE IF NOT EXISTS schema_meta (
    key TEXT PRIMARY KEY,
    value TEXT NOT NULL,
    updated_at TEXT NOT NULL
);
INSERT OR IGNORE INTO schema_meta (key, value, updated_at)
VALUES ('schema_version', '1', CURRENT_TIMESTAMP);

CREATE TABLE IF NOT EXISTS app_settings (
    key TEXT PRIMARY KEY,
    value_json TEXT NOT NULL,
    updated_at TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS recent_projects (
    project_path TEXT PRIMARY KEY,
    project_name TEXT NOT NULL,
    last_opened_at TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS keymap_bindings (
    preset_name TEXT NOT NULL,
    action_id TEXT NOT NULL,
    context_scope TEXT NOT NULL,
    binding_json TEXT NOT NULL,
    updated_at TEXT NOT NULL,
    PRIMARY KEY (preset_name, action_id, context_scope)
);

CREATE TABLE IF NOT EXISTS projects (
    id TEXT PRIMARY KEY,
    name TEXT NOT NULL,
    renderer TEXT NOT NULL,
    created_at TEXT NOT NULL,
    updated_at TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS scenes (
    id TEXT PRIMARY KEY,
    project_id TEXT NOT NULL,
    name TEXT NOT NULL,
    is_main INTEGER NOT NULL DEFAULT 0 CHECK (is_main IN (0, 1)),
    updated_at TEXT NOT NULL,
    FOREIGN KEY (project_id) REFERENCES projects(id) ON DELETE CASCADE
);

CREATE TABLE IF NOT EXISTS entities (
    id TEXT PRIMARY KEY,
    scene_id TEXT NOT NULL,
    parent_id TEXT,
    name TEXT NOT NULL,
    entity_type TEXT NOT NULL DEFAULT 'node3d',
    transform_json TEXT NOT NULL DEFAULT '{}',
    sort_order INTEGER NOT NULL DEFAULT 0,
    visible INTEGER NOT NULL DEFAULT 1 CHECK (visible IN (0, 1)),
    locked INTEGER NOT NULL DEFAULT 0 CHECK (locked IN (0, 1)),
    FOREIGN KEY (scene_id) REFERENCES scenes(id) ON DELETE CASCADE,
    FOREIGN KEY (parent_id) REFERENCES entities(id) ON DELETE CASCADE
);

CREATE TABLE IF NOT EXISTS entity_components (
    id TEXT PRIMARY KEY,
    entity_id TEXT NOT NULL,
    component_type TEXT NOT NULL,
    payload_json TEXT NOT NULL DEFAULT '{}',
    UNIQUE (entity_id, component_type),
    FOREIGN KEY (entity_id) REFERENCES entities(id) ON DELETE CASCADE
);

CREATE TABLE IF NOT EXISTS assets (
    id TEXT PRIMARY KEY,
    project_id TEXT NOT NULL,
    res_path TEXT NOT NULL,
    kind TEXT NOT NULL,
    sha256 TEXT,
    created_at TEXT NOT NULL,
    UNIQUE (project_id, res_path),
    FOREIGN KEY (project_id) REFERENCES projects(id) ON DELETE CASCADE
);

CREATE TABLE IF NOT EXISTS command_history (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    scene_id TEXT NOT NULL,
    revision INTEGER NOT NULL,
    command_type TEXT NOT NULL,
    label TEXT NOT NULL,
    payload_json TEXT NOT NULL,
    created_at TEXT NOT NULL,
    FOREIGN KEY (scene_id) REFERENCES scenes(id) ON DELETE CASCADE
);

CREATE INDEX IF NOT EXISTS idx_recent_opened ON recent_projects(last_opened_at DESC);
CREATE INDEX IF NOT EXISTS idx_scenes_project ON scenes(project_id);
CREATE INDEX IF NOT EXISTS idx_entities_scene_parent ON entities(scene_id, parent_id, sort_order);
CREATE INDEX IF NOT EXISTS idx_components_entity ON entity_components(entity_id);
CREATE INDEX IF NOT EXISTS idx_history_scene_rev ON command_history(scene_id, revision);

```

---
## FILE: `res://data/tokens/design_tokens.json`
- lines: 52 | bytes: 855 | sha256: `1ce011afacb1`

```json
{
	"colors": {
		"accent": "#4772B3",
		"accent_hover": "#5A84C4",
		"bg_base": "#1D1F23",
		"bg_elevated": "#32353B",
		"bg_surface": "#282828",
		"border_focus": "#4772B3",
		"border_subtle": "#3C3F46",
		"danger": "#E05252",
		"success": "#3FA870",
		"text_muted": "#7C828E",
		"text_primary": "#E6E8EC",
		"text_secondary": "#B4B8C0",
		"warning": "#D9A036"
	},
	"layout": {
		"dock_min_w": 240,
		"statusbar_h": 24,
		"toolbar_h": 38,
		"topbar_h": 40
	},
	"meta": {
		"architecture_version": "2.0",
		"icon_policy": "svg_only_no_emoji",
		"name": "AOI-Studio"
	},
	"radius": {
		"lg": 10,
		"md": 6,
		"sm": 4
	},
	"spacing": {
		"lg": 16,
		"md": 12,
		"sm": 8,
		"xl": 24,
		"xs": 4
	},
	"touch": {
		"hit_padding": 6,
		"touch_min_px": 44
	},
	"typography": {
		"body": 13,
		"caption": 11,
		"min_auto": 10,
		"subtitle": 15,
		"title": 18
	}
}

```

---
## FILE: `res://tools/ai_bundle_config.json`
- lines: 18 | bytes: 433 | sha256: `d2527fa19c25`

```json
{
	"base_raw_url": "https://raw.githubusercontent.com/AoiChan-VN/Workflows/refs/heads/main",
	"expected_autoloads": [
		"EventBus",
		"StateStore",
		"CommandBus",
		"PersistenceService"
	],
	"expected_renderer": "gl_compatibility",
	"include_self": false,
	"max_manifest_bytes": 20000,
	"max_part_bytes": 28000,
	"max_script_lines_warn": 500,
	"output_dir": "res://ai_export",
	"strict_fail_on_error": false,
	"urls_per_batch": 3
}

```

---
## FILE: `res://tools/project_bootstrap.gd` [CHUNK 1/2]
- lines: 718 | bytes: 38273 | sha256: `d5c2abaae2fc`

````gdscript
@tool
extends EditorScript

const PROJECT_NAME := "AOI-Studio"
const ARCH_VERSION := "2.0"

const TARGET_RENDERER := "gl_compatibility"
const GITHUB_RAW_BASE_URL := "https://raw.githubusercontent.com/AoiChan-VN/Workflows/refs/heads/main"
const OUTPUT_DIR := "res://ai_export"
const MAX_PART_BYTES := 28000
const OVERWRITE_EXISTING := false # TODO: Change back to false after running 1x sync
const GENERATE_STARTER_DATA := true
const AUTO_RUN_EXPORTER := true

const RENDERER_LABEL_MAP := {
	"gl_compatibility": "GL Compatibility",
	"mobile": "Mobile",
	"forward_plus": "Forward Plus",
}

const FOLDERS: Array[String] = [
	"res://docs",
	"res://data/schemas",
	"res://data/tokens",
	"res://assets/icons",
	"res://src/core",
	"res://src/commands",
	"res://src/input",
	"res://src/theme",
	"res://src/ui",
	"res://src/viewport",
	"res://scenes/main",
	"res://scenes/viewport",
	"res://scenes/ui",
	"res://scenes/ui/properties",
	"res://tests",
	"res://tools",
	"res://ai_export",
]

const GITKEEP_DIRS: Array[String] = [
	"res://assets/icons",
	"res://src/core",
	"res://src/commands",
	"res://src/input",
	"res://src/theme",
	"res://src/ui",
	"res://src/viewport",
	"res://scenes/main",
	"res://scenes/viewport",
	"res://scenes/ui",
	"res://scenes/ui/properties",
	"res://tests",
]

var _created: int = 0
var _skipped: int = 0
var _overwritten: int = 0


func _run() -> void:
	_created = 0
	_skipped = 0
	_overwritten = 0

	if not RENDERER_LABEL_MAP.has(TARGET_RENDERER):
		push_error("[Bootstrap] Invalid TARGET_RENDERER '%s'. Use: gl_compatibility | mobile | forward_plus" % TARGET_RENDERER)
		return

	var generated_at: String = Time.get_datetime_string_from_system(true, true) + " UTC"
	var renderer_label: String = str(RENDERER_LABEL_MAP[TARGET_RENDERER])
	var engine_ver: String = str(Engine.get_version_info().get("string", "4.8-stable"))

	print("================================================================")
	print("[Bootstrap v%s] '%s' | Godot %s | renderer=%s" % [ARCH_VERSION, PROJECT_NAME, engine_ver, TARGET_RENDERER])

	for dir_path in FOLDERS:
		var err: Error = DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path(dir_path))
		if err != OK:
			push_error("[Bootstrap] Failed creating dir %s (err=%d)" % [dir_path, err])
			return

	for keep_dir in GITKEEP_DIRS:
		_write_if_allowed(keep_dir.path_join(".gitkeep"), "")

	# Canonical Blueprint Documentation (00..08)
	_write_if_allowed("res://docs/00_PROJECT_CHARTER.md", _doc_00_charter(generated_at, engine_ver, renderer_label))
	_write_if_allowed("res://docs/01_SYSTEM_ARCHITECTURE.md", _doc_01_architecture())
	_write_if_allowed("res://docs/02_SCENE_BLUEPRINTS.md", _doc_02_scene_blueprints())
	_write_if_allowed("res://docs/03_DATA_AND_TOKENS.md", _doc_03_data_and_tokens())
	_write_if_allowed("res://docs/04_GODOT_48_STANDARDS.md", _doc_04_godot48_standards())
	_write_if_allowed("res://docs/05_MOBILE_TOUCH_AND_INPUT.md", _doc_05_mobile_input())
	_write_if_allowed("res://docs/06_RISK_REGISTER.md", _doc_06_risk_register(renderer_label))
	_write_if_allowed("res://docs/07_ROADMAP_MILESTONES.md", _doc_07_roadmap())
	_write_if_allowed("res://docs/08_AI_WORKFLOW_GUIDE.md", _doc_08_ai_workflow())

	# Tool Config & .gitignore
	var cfg_dict := {
		"base_raw_url": GITHUB_RAW_BASE_URL.trim_suffix("/"),
		"output_dir": OUTPUT_DIR,
		"max_part_bytes": MAX_PART_BYTES,
		"max_manifest_bytes": 20000,
		"urls_per_batch": 3,
		"expected_renderer": TARGET_RENDERER,
		"expected_autoloads": ["EventBus", "StateStore", "CommandBus", "PersistenceService"],
		"max_script_lines_warn": 500,
		"include_self": false,
		"strict_fail_on_error": false,
	}
	_write_if_allowed("res://tools/ai_bundle_config.json", JSON.stringify(cfg_dict, "\t") + "\n")
	_write_if_allowed("res://.gitignore", _build_gitignore())

	# Starter Contracts (Schema + Design Tokens)
	if GENERATE_STARTER_DATA:
		_write_if_allowed("res://data/schemas/database.sql", _build_starter_sql())
		_write_if_allowed("res://data/tokens/design_tokens.json", _build_starter_tokens())

	print("[Bootstrap] Done -> created: %d | overwritten: %d | skipped: %d" % [_created, _overwritten, _skipped])
	print("[Bootstrap] Align Project Settings (M0):")
	print("  - Renderer (desktop + mobile): %s (%s)" % [TARGET_RENDERER, renderer_label])
	print("  - Physics 3D: Jolt Physics (5.6.0 in Godot 4.8)")
	print("  - GUI Focus Strategy: Balloon (4.8 default)")
	print("  - Ignore Joypad on Unfocused Application: true (4.8 default)")
	print("  - Main Scene (M2): res://scenes/main/workspace.tscn")
	print("  - Autoload order (M1): EventBus, StateStore, CommandBus, PersistenceService")

	if AUTO_RUN_EXPORTER:
		var exporter_path := "res://tools/ai_bundle_exporter.gd"
		if FileAccess.file_exists(exporter_path):
			print("[Bootstrap] Invoking %s ..." % exporter_path)
			var res: Resource = ResourceLoader.load(exporter_path, "", ResourceLoader.CACHE_MODE_IGNORE)
			if res is GDScript:
				var exporter: Object = (res as GDScript).new()
				if exporter != null and exporter.has_method("_run"):
					exporter.call("_run")
				else:
					push_warning("[Bootstrap] Exporter script missing _run().")
			else:
				push_warning("[Bootstrap] Exporter could not load as GDScript.")
		else:
			print("[Bootstrap] Save res://tools/ai_bundle_exporter.gd and run it to build %s/." % OUTPUT_DIR)

	EditorInterface.get_resource_filesystem().scan()
	print("================================================================")


func _write_if_allowed(res_path: String, content: String) -> void:
	var exists: bool = FileAccess.file_exists(res_path)
	if exists and not OVERWRITE_EXISTING:
		_skipped += 1
		print("  [SKIP] %s" % res_path)
		return
	var f: FileAccess = FileAccess.open(res_path, FileAccess.WRITE)
	if f == null:
		push_error("[Bootstrap] Write error on %s (err=%d)" % [res_path, FileAccess.get_open_error()])
		return
	f.store_string(content)
	f.close()
	if exists:
		_overwritten += 1
		print("  [UPDATE] %s" % res_path)
	else:
		_created += 1
		print("  [CREATE] %s (%d bytes)" % [res_path, content.to_utf8_buffer().size()])


# ---------------- Canonical Blueprint Docs (00..08) ----------------

func _doc_00_charter(generated_at: String, engine_ver: String, renderer_label: String) -> String:
	var lines: Array[String] = [
		"# 00 — Project Charter: %s (v%s)" % [PROJECT_NAME, ARCH_VERSION],
		"",
		"- **Generated:** %s" % generated_at,
		"- **Engine:** `Godot %s` (stable, released Dec 10, 2026)" % engine_ver,
		"- **Product:** Mobile-first & desktop-capable 3D Studio Editor (Blender-inspired dark ergonomics)",
		"- **Status:** Clean-room v2.0 canonical architecture (supersedes legacy `Godot4.8.md` & `_bundle/`)",
		"",
		"## 1. Core Architectural Goals",
		"- Single Source of Truth across `project.godot`, `docs/00..08`, `data/`, and live `.tscn` trees.",
		"- Unidirectional state/command/event core with full Undo/Redo coalescing.",
		"- Zero runtime hacks: scripts attached directly in `.tscn`, zero `set_script()` wiring, zero deep NodePaths.",
		"- First-class touch + desktop parity (Android Safe Area, multi-touch GestureArbitrator, keyboard shortcuts).",
		"- Zero-dependency startup: runs cleanly with atomic JSON persistence fallback when `godot-sqlite` is absent.",
		"- Vector-only icon policy (`res://assets/icons/*.svg` via `IconRegistry`) — zero emoji glyphs in UI.",
		"",
		"## 2. Locked Technical Decisions",
		"| Area | Locked Value | Notes |",
		"| :--- | :--- | :--- |",
		"| Renderer (desktop & mobile) | `%s` (`%s`) | Flip both `project.godot` and `ai_bundle_config.json` together if upgrading to `mobile` (Vulkan/Metal) |" % [TARGET_RENDERER, renderer_label],
		"| 3D Physics | `Jolt Physics` (5.6.0 in Godot 4.8) | Use non-allocating space state queries for picking/gizmos |",
		"| Main Scene | `res://scenes/main/workspace.tscn` | Single root workspace shell |",
		"| Autoload Order | `EventBus` -> `StateStore` -> `CommandBus` -> `PersistenceService` | Strict init order, zero cycles |",
		"| Node Lookup | `%UniqueName` or `@export` typed reference | Hardcoded relative `A/B/C` paths banned |",
		"| GUI Focus Strategy | `Balloon` (Godot 4.8 default) | Explicitly test keyboard/gamepad tabbing across docks |",
		"| Unfocused Gamepad | Ignored (`true`, Godot 4.8 default) | Revisit only for multi-window local tests |",
		"| Multi-bounce AO | Enabled (`true` in new 4.8 projects) | Verify frame budget on low-end mobile GPUs |",
		"| Fullscreen Shortcut | `Alt+Enter` -> `ui_toggle_fullscreen` | Do not bind a duplicate handler |",
		"| Bundle Part Limit | `%d` UTF-8 bytes | Prevents truncation during web/AI context reads |" % MAX_PART_BYTES,
		"",
		"## 3. Source of Truth Priority",
		"1. Live `project.godot` and `.tscn` node trees (auto-verified in `__generated__/scene_index.md`).",
		"2. `docs/00..08_*.md` architectural intent & hard invariants.",
		"3. Source code (`src/`), SQL schema (`data/schemas/database.sql`), tokens (`data/tokens/design_tokens.json`).",
	]
	return "\n".join(lines) + "\n"


func _doc_01_architecture() -> String:
	var lines: Array[String] = [
		"# 01 — System Architecture & Layer Contracts",
		"",
		"## 1. Unidirectional Data Flow",
		"```text",
		"Touch / Mouse / Keyboard / Gamepad",
		"             |",
		"             v",
		"     GestureArbitrator / UI Controllers",
		"             |",
		"             v",
		"         CommandBus  ---->  UndoableCommand (execute() / undo() -> bool)",
		"             |                     |",
		"             |                     v",
		"             |               SceneDocument (pure data model)",
		"             |                     |",
		"             v                     v",
		"     PersistenceService        StateStore (selection, tool, panel state, dirty rev)",
		"     (SQLite / JSON Atomic)        |",
		"                                   v",
		"                                EventBus (typed signals)",
		"                                   |",
		"             +---------------------+---------------------+",
		"             v                     v                     v",
		"        UI Docks/Panels     Viewport & Gizmos     Toast / Status / History",
		"```",
		"",
		"## 2. Layer Dependency Matrix",
		"| Layer | Directory | Allowed | Strictly Forbidden |",
		"| :--- | :--- | :--- | :--- |",
		"| Core | `src/core/` | Godot core, `src/commands/` | Any `scenes/`, `src/ui/`, `get_tree().current_scene` |",
		"| Commands | `src/commands/` | `SceneDocument`, `UndoableCommand` | UI nodes, disk I/O |",
		"| Input | `src/input/` | `InputEvent`, `EventBus`, `StateStore` | Direct mutation of `SceneDocument` |",
		"| Theme | `src/theme/` | `design_tokens.json`, `Theme`, SVGs | `SceneDocument`, `CommandBus` |",
		"| Viewport | `src/viewport/` | `EventBus`, `StateStore`, `CommandBus`, 3D | Coupling to inspector/sidebar NodePaths |",
		"| UI | `src/ui/` | Buses, `ThemeBuilder`, `IconRegistry` | Mutating `SceneDocument` outside `CommandBus` |",
		"",
		"## 3. Autoload Responsibilities",
		"1. **`EventBus`** (`src/core/event_bus.gd`): Pure typed signal broker; zero autoload dependencies.",
		"2. **`StateStore`** (`src/core/state_store.gd`): Session/UI state (selection IDs, active tool, snap config, active dock, dirty flag, safe-area inset rect). Emits changes via `EventBus`.",
		"3. **`CommandBus`** (`src/core/command_bus.gd`): Validates & executes `UndoableCommand` instances, maintains bounded undo/redo stacks, supports drag/slider coalescing (`can_merge_with` / `merge_with`), tracks revision vs `saved_revision`.",
		"4. **`PersistenceService`** (`src/core/persistence_service.gd`): Owns `PersistenceAdapter` interface with two interchangeable backends:",
		"   - **Primary (optional plugin):** SQLite backend honoring `data/schemas/database.sql` (`PRAGMA foreign_keys = ON`).",
		"   - **Default built-in fallback:** Atomic JSON store (`write temp -> flush -> rename`, backup `.bak`) so Day-1 builds work without `godot-sqlite`.",
		"",
		"## 4. Command Safety Rules",
		"- `execute(doc)` and `undo(doc)` must return `bool`; returning `false` leaves state unchanged and never enters undo history.",
		"- Coalesce continuous transforms (gizmo drags, `SpinBox` scrubbing) into one undo entry using a transaction token or time window.",
		"- Never throw unhandled nulls; report failures via tagged logs (`[Core]`, `[Command]`, `[Persist]`, `[Input]`, `[UI]`) + `EventBus` toast.",
	]
	return "\n".join(lines) + "\n"


func _doc_02_scene_blueprints() -> String:
	var lines: Array[String] = [
		"# 02 — Modular Scene Blueprints & UI Contracts",
		"",
		"> Exact live NodePaths are always verified in `__generated__/scene_index.md`. Attach scripts directly in `.tscn` (never via runtime `set_script()`).",
		"",
		"## 1. Main Workspace (`res://scenes/main/workspace.tscn`)",
		"Root: `Control` (`Workspace`, full-rect anchors, applies Safe Area padding from `StateStore`).",
		"```text",
		"Workspace (Control)",
		"├── %SafeAreaMargin (MarginContainer)   # Driven by DisplayServer.get_display_safe_area(screen)",
		"│   └── Layout (VBoxContainer)",
		"│       ├── TopBar (instance: topbar.tscn)          # MenuBar + save/undo/redo + project title",
		"│       ├── MainSplit (HSplitContainer)             # Collapses cleanly to drawer/sheets on narrow mobile",
		"│       │   ├── LeftDock (instance: sidebar.tscn)   # Hierarchy + AssetBrowser",
		"│       │   ├── Center (VBoxContainer)",
		"│       │   │   ├── ToolBar (instance: toolbar.tscn)",
		"│       │   │   └── SceneView (instance: scene_view.tscn)",
		"│       │   └── RightDock (TabContainer)            # Inspector + PropertiesHost",
		"│       ├── TimelineDock (instance: timeline.tscn)  # Hidden & process_mode=DISABLED when collapsed",
		"│       └── StatusBar (instance: statusbar.tscn)",
		"└── OverlayLayer (CanvasLayer)                      # Popup, Preferences, Palette, Splash, AdjustLastOp, Toast, Tooltip",
		"```",
		"",
		"## 2. 3D Viewport (`res://scenes/viewport/viewport.tscn`)",
		"```text",
		"ViewportHost (SubViewportContainer)     # stretch = true",
		"├── %RenderTarget (SubViewport)         # render_target_update_mode = WHEN_VISIBLE (2)!",
		"│   ├── WorldRoot (Node3D)              # Instanced SceneDocument entities",
		"│   ├── PreviewRoot (Node3D)            # Infinite grid, selection outline, transform gizmos",
		"│   └── CameraRig (Node3D)              # Orbit / pan / zoom camera",
		"└── Navigation (Control)                # mouse_filter = IGNORE (2) on container wrapper",
		"    ├── %Compass (Control)              # Sync visible + process_mode together!",
		"    └── %TouchPad (Control)             # Sync visible + process_mode together!",
		"```",
		"",
		"## 3. Core Component Scenes (`res://scenes/ui/`)",
		"| Scene | Role | Key `%UniqueName` Nodes |",
		"| :--- | :--- | :--- |",
		"| `menubar.tscn` | File / Edit / View / Tools menus | `%MenuContainer` |",
		"| `topbar.tscn` | Quick actions, undo/redo, dirty dot | `%ProjectTitle`, `%DirtyDot`, `%MenuHost` |",
		"| `toolbar.tscn` | Select / Move / Rotate / Scale / Snap | `%ToolButtons`, `%SnapToggle` |",
		"| `sidebar.tscn` | Collapsible dock host (`TabBar` sizing) | `%DockTabs` |",
		"| `hierarchy.tscn` | Outliner (`Tree` with sticky foldable headers!) | `%EntityTree`, `%SearchEdit` |",
		"| `asset_browser.tscn` | Asset library + `FuzzySearch` filter | `%AssetList`, `%FilterEdit` |",
		"| `inspector.tscn` | Active entity summary | `%HeaderLabel`, `%SectionHost` |",
		"| `properties.tscn` | Lightweight tab host ONLY (no 32 KB monolith!) | `%TabBar`, `%PageHost` |",
		"| `scene_view.tscn` | Viewport frame + overlay badges | `%ViewportSlot`, `%CameraModeLabel` |",
		"| `timeline.tscn` | Animation scrub & keyframes (collapsible) | `%ScrubSlider`, `%KeyList` |",
		"| `statusbar.tscn` | Selection count, renderer, FPS, dirty status | `%StatusText`, `%RendererLabel` |",
		"| `preferences.tscn` | Settings modal (data-driven category tabs) | `%CategoryList`, `%SettingHost` |",
		"| `splash_screen.tscn` | Quick start & recent projects | `%RecentList`, `%NewProjectBtn` |",
		"| `adjust_last_operation.tscn` | Compact contextual redo-params popover | `%ParamsHost`, `%TitleLabel` |",
		"| `palette.tscn` | Command palette powered by `FuzzySearch` | `%QueryEdit`, `%ResultList` |",
		"| `popup.tscn` | Reusable dialog (always explicit `title`) | `%TitleLabel`, `%BodyHost`, `%ConfirmBtn`, `%CancelBtn` |",
		"| `toast.tscn` | Non-blocking notification (replaces `OS.alert`) | `%MessageLabel`, `%SeverityStripe` |",
		"| `tooltip.tscn` | Hover/long-press tooltip (unified names!) | `%TitleLabel`, `%DescriptionLabel`, `%ShortcutLabel`, `%Divider` |",
		"| `keycap.tscn` | Shortcut badge (`resize_font_to_fit = true`) | `%KeyLabel` |",
		"",
		"## 4. Modular Properties Rule (`res://scenes/ui/properties/`)",
		"Split Blender-style 15-category properties into small lazy-loaded sub-scenes (`tab_transform.tscn`, `tab_material.tscn`, `tab_light.tscn`, `tab_camera.tscn`, `tab_physics.tscn`, `tab_constraints.tscn`, etc.) hosted inside `properties.tscn`. Keep every `.tscn` under **12 KB**.",
		"",
		"## 5. Control Hygiene",
		"- Decorative panels/overlays must set `mouse_filter = MOUSE_FILTER_IGNORE (2)` so full-rect overlays never swallow viewport input.",
		"- Collapsible panels must flip `visible` and `process_mode` together (`DISABLED = 4` when hidden, `INHERIT = 0` when shown).",
		"- Zero emoji glyphs in UI buttons/tabs/labels; load crisp monochrome SVGs via `IconRegistry`.",
	]
	return "\n".join(lines) + "\n"


func _doc_03_data_and_tokens() -> String:
	var lines: Array[String] = [
		"# 03 — Unified Data Schema (10 Tables) & Design Tokens",
		"",
		"## 1. Persistence Schema (`res://data/schemas/database.sql`)",
		"All tables enforce `PRAGMA foreign_keys = ON`. Schema unifies studio scene data with proven app/keymap tables:",
		"1. `schema_meta` — forward migration tracking (`schema_version`).",
		"2. `app_settings` — global UI/editor preferences (never mixed with undo history).",
		"3. `recent_projects` — MRU launcher list indexed by `last_opened_at DESC`.",
		"4. `keymap_bindings` — composite `PRIMARY KEY (preset_name, action_id, context_scope)`.",
		"5. `projects` — studio project metadata (`id`, `name`, `renderer`, timestamps).",
		"6. `scenes` — project scenes (`id`, `project_id`, `name`, `is_main`).",
		"7. `entities` — scene graph nodes (`parent_id` FK, `transform_json`, `sort_order`, `visible`, `locked`).",
		"8. `entity_components` — modular JSON payload (`UNIQUE (entity_id, component_type)`).",
		"9. `assets` — project asset catalog (`UNIQUE (project_id, res_path)`, optional `sha256`).",
		"10. `command_history` — optional persisted undo log (`scene_id`, `revision`, `payload_json`).",
		"",
		"**Atomic Fallback (`PersistenceAdapter` JSON backend):**",
		"- Write serialized JSON to `<path>.tmp`, verify write succeeded & non-empty, rotate old `<path>` to `<path>.bak`, rename `<path>.tmp` -> `<path>`.",
		"- Wrap multi-row SQLite mutations inside `BEGIN ... COMMIT` with explicit `ROLLBACK` on error.",
		"",
		"## 2. Design Tokens (`res://data/tokens/design_tokens.json`)",
		"Neutral dark studio palette (Blender-inspired) managed centrally by `ThemeBuilder`:",
		"- **Colors:** `bg_base (#1D1F23)`, `bg_surface (#282828)`, `bg_elevated (#32353B)`, `border_subtle (#3C3F46)`, `border_focus (#4772B3)`, `text_primary (#E6E8EC)`, `text_secondary (#B4B8C0)`, `text_muted (#7C828E)`, `accent (#4772B3)`, `accent_hover (#5A84C4)`, `danger (#E05252)`, `warning (#D9A036)`, `success (#3FA870)`.",
		"- **Spacing (4px rhythm):** `xs=4`, `sm=8`, `md=12`, `lg=16`, `xl=24`.",
		"- **Touch metrics:** `touch_min_px=44`, `hit_padding=6`.",
		"- **Typography:** `caption=11`, `body=13`, `subtitle=15`, `title=18`, `min_auto=10` (mapped to `minimum_font_size`).",
		"- **Layout:** `topbar_h=40`, `toolbar_h=38`, `statusbar_h=24`, `dock_min_w=240`.",
		"- **Avoid per-node `add_theme_*_override` sprawl:** route styling through `Theme` variations built by `ThemeBuilder`.",
	]
	return "\n".join(lines) + "\n"


func _doc_04_godot48_standards() -> String:
	var lines: Array[String] = [
		"# 04 — Godot 4.8-stable Engineering Standards (Verified Dec 2026)",
		"",
		"## 1. Critical Godot 4.8-stable API & Breaking Rules",
		"- **Auto-resizing labels (`Label` / `RichTextLabel`):** Use **`resize_font_to_fit`**, **`minimum_font_size`**, **`maximum_font_size`** (read live value via `get_rendered_font_size()`). **DO NOT** use deprecated beta-1 names (`auto" + "_font_size`, `min" + "_font_size`, `max" + "_font_size`) — they do not exist in 4.8-stable!",
		"- **No `\"\"\"` triple-quoted comments:** Godot 4.8 warns on string literals used as comments. Use `#` / `##` exclusively.",
		"- **No inner-class self-inheritance (`GH-121171`):** A script cannot extend its own nested class.",
		"- **`SpinBox` formatting (`GH-103998`):** Prefer the new `format` string (for units/precision like `\"%.2f m\"`) instead of deprecated `prefix`/`suffix`.",
		"- **`ClassDB.can_instantiate()` (`GH-123379`):** No longer checks global script `class_name`s. Use `ProjectSettings.get_global_class_list()` for script classes.",
		"- **Dialogs (`GH-105550`):** Default dialog titles were reworked — always assign explicit `title` text.",
````

<!-- END_OF_PART: bundle_02.md | PART: 2/3 | BYTES: 27852/28000 | ENTRIES: 5 | NEXT: bundle_03.md -->
