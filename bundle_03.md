# AI Bundle Part 3/3
> File: `bundle_03.md` | Next: NONE
> Generated: 2026-12-20 16:44:38 UTC | Engine: Godot 4.8-stable (official)
> Integrity: Verify the final line `END_OF_PART` below before proceeding.

---
## FILE: `res://tools/project_bootstrap.gd` [CHUNK 2/2]
- lines: 718 | bytes: 38273 | sha256: `d5c2abaae2fc`

````gdscript
		"- **`OS." + "alert()` on Android (`GH-120800`):** Blocking call — use non-blocking `toast.tscn` / `popup.tscn` overlays instead.",
		"- **Export options (`GH-120721`):** Options without `PROPERTY_USAGE_STORAGE` are no longer saved.",
		"- **`LookAtModifier3D.is_interpolating()` (`GH-121391`):** Fixed inverted return value from earlier versions.",
		"- **Release export debugging (`GH-122213`):** Local debugger fails on release exports; always test with debug exports.",
		"- **Editor tools/plugins (`GH-113051`):** `ScriptEditor` now inherits `EditorDock`; avoid deprecated `get_editor_main_screen()` APIs.",
		"- **Networking (`GH-120725`):** `mbedTLS 4.1.0` / PSA Crypto — re-test any TLS endpoints if added later.",
		"",
		"## 2. Modern Godot 4.8 Features to Leverage",
		"- **`Tree` sticky foldable items (`GH-115697`):** Use in `hierarchy.tscn` so expanded parent headers stay pinned while scrolling.",
		"- **`FuzzySearch` (native class):** Use in `palette.tscn` and `asset_browser.tscn` instead of bespoke fuzzy matchers.",
		"- **`TabBar` `tab_sizing` (`GH-113385`):** Cleaner responsive dock/properties tabs.",
		"- **Non-allocating physics space queries:** Reuse query parameters/results during continuous gizmo/ray picking.",
		"- **Rendering portability:**",
		"  - Decals now render in `Compatibility` renderer; sky shader `SCREEN_UV` bug is fixed (`GH-121676`).",
		"  - If writing depth/NDC shaders across renderers, guard with `#if CURRENT_RENDERER == RENDERER_COMPATIBILITY` (`[-1, 1]` vs `[0, 1]` Z-range).",
		"  - `hint_normal_roughness_texture` is Forward+ only (unavailable in Mobile and Compatibility).",
		"  - Optional 4.8 optimizations: `rendering/textures/streaming/enabled` (`StreamedTexture2D`, 512 MB default budget) and `rendering/lights_and_shadows/contact_shadow/enabled` (verify support on target renderer).",
		"- **`Theme` UI sound events (`GH-111455`):** Optional subtle feedback via central Theme.",
		"",
		"## 3. GDScript Style & Quality Rules",
		"- Strict typing everywhere; never write `var x := dict.get(\"k\")` without an explicit type.",
		"- Target `<= 500` lines per `.gd` file; extract focused helpers/commands early.",
		"- Connect signals via `Callable`; disconnect autoload listeners in `_exit_tree()` on transient nodes.",
		"- Use `snake_case` files/vars/funcs, `PascalCase` classes/nodes, `_snake_case` privates, `UPPER_SNAKE_CASE` constants, past-tense `snake_case` signals.",
		"- Do not shadow built-ins (`str`, `len`, `hash`, `range`, `type`, `print`).",
	]
	return "\n".join(lines) + "\n"


func _doc_05_mobile_input() -> String:
	var lines: Array[String] = [
		"# 05 — Mobile, Touch, Safe Area & Multi-Device Input",
		"",
		"## 1. GestureArbitrator (`res://src/input/gesture_arbitrator.gd`)",
		"- Track active touch indices in a dictionary (`touch_id -> Vector2`).",
		"- **Filter emulated mouse events:** ignore mouse events where `event.device == InputEvent.DEVICE_ID_EMULATION` (`-1`) while touch gestures are active so single drags never double-apply.",
		"- Arbitration states: `IDLE` -> `PENDING_TAP` -> `ORBIT_1F` | `PAN_2F` | `PINCH_ZOOM_2F` | `GIZMO_DRAG`.",
		"- Gizmo handle hits always take priority over camera orbit inside the viewport.",
		"- Do **not** add duplicate-touch-press suppression hacks — Godot 4.8 fixed duplicate button press firing (`GH-120864`).",
		"",
		"## 2. Native Godot 4.8 Touch Controls",
		"- Godot 4.8 includes built-in touch support for `TextEdit`, `CodeEdit`, `TabBar`, and `PopupMenu` — prefer native controls over custom touch wrappers.",
		"- Enforce `custom_minimum_size >= Vector2(44, 44)` on primary mobile action buttons (`touch_min_px`).",
		"",
		"## 3. Android Safe Area & Display Cutouts",
		"- Use Godot 4.8's screen-aware APIs: `DisplayServer.get_display_safe_area(screen)` and `DisplayServer.get_display_cutouts(screen)` (pass current window screen index).",
		"- Apply insets on `%SafeAreaMargin` in `workspace.tscn` whenever window size or orientation changes (`get_viewport().size_changed`).",
		"- Keep background fill edge-to-edge behind notches/bars; inset interactive chrome only.",
		"- Use Godot 4.8's integrated Android SDK Manager when setting up export templates.",
		"",
		"## 4. Control Quirks to Handle Correctly",
		"- **`PopupMenu` checkable items:** `hide_on_checkable_item_selection` defaults to `true`. Set to `false` when multi-selecting toggles and flip check state inside `id_pressed`.",
		"- **`OptionButton` two-way sync:** Setting `option_button.selected = idx` does **not** emit `item_selected` (safe for state->UI sync without feedback loops).",
		"- **`Balloon` focus navigation (`GH-120631`):** Test D-pad/keyboard traversal across docks whenever layout changes.",
		"- **`Alt+Enter` fullscreen:** Handled natively by `ui_toggle_fullscreen` (`display/window/size/enable_toggle_fullscreen_shortcut`); do not duplicate.",
	]
	return "\n".join(lines) + "\n"


func _doc_06_risk_register(renderer_label: String) -> String:
	var lines: Array[String] = [
		"# 06 — Risk Register & Legacy Defect Elimination",
		"",
		"| ID | Legacy Failure / Hidden Risk | Mitigation in v2.0 | Detection Gate |",
		"| :--- | :--- | :--- | :--- |",
		"| R-01 | Bundles 50-54.7 KB truncated by web reader | Hard `%d B` UTF-8 cap + 2-pass build |" % MAX_PART_BYTES + " Disk size & `END_OF_PART` verify |",
		"| R-02 | Duplicate `_bundle/project_bundle.md` snapshot | Auto-exclude `_bundle/`, `ai_bundles/`, `ai_export/` | Exporter dir filter |",
		"| R-03 | `Next:` URL pointed to `ai_bundles/` vs root | Single `base_raw_url` in `ai_bundle_config.json` | Single generator source |",
		"| R-04 | Spec said `Mobile`, project ran `GL Compatibility` | Lock `%s` (`%s`) across all files |" % [TARGET_RENDERER, renderer_label] + " Auditor ERROR on mismatch |",
		"| R-05 | Missing `[autoload]` & `run/main_scene` | Explicit M1/M2 contract in `project.godot` | Auditor WARN/ERROR |",
		"| R-06 | `Tooltip` path drift (`Body/` vs `Margin/Content/`) | 100% `%UniqueName` + live `scene_index.md` | Auditor flags deep `get_node` |",
		"| R-07 | Monolithic 32.7 KB `properties.tscn` | Split lazy sub-panels in `scenes/ui/properties/` | Target `< 12 KB` per `.tscn` |",
		"| R-08 | `SubViewport` `UPDATE_ALWAYS (4)` wasted battery | Default `UPDATE_WHEN_VISIBLE (2)` | Auditor flags `ALWAYS (4)` |",
		"| R-09 | `Compass` & `TouchPad` stuck `process_mode = 4` | Sync `visible` + `process_mode` in code | Auditor flags `DISABLED (4)` |",
		"| R-10 | Runtime `set_script()` hack from old spec | Attach scripts directly in `.tscn` from Day 1 | Ban `." + "set_script(` in audit |",
		"| R-11 | Beta-1 `auto" + "_font_size` API crash in 4.8-stable | Use `resize_font_to_fit`, `minimum_font_size`, `maximum_font_size` | Code review / audit regex |",
		"| R-12 | Godot 4.8 `\"\"\"` comment warning / inner-class bug | `#` comments only; flat inheritance | Auditor regex + compiler |",
		"| R-13 | `OS." + "alert()` freezes Android UI thread | Non-blocking `toast.tscn` / `popup.tscn` | Ban `OS." + "alert(` in UI code |",
		"| R-14 | Double touch/emulated mouse drags | Filter `DEVICE_ID_EMULATION (-1)` in `GestureArbitrator` | Unit/device touch test |",
		"| R-15 | Depth/sky shader Z-range bug across renderers | Use `CURRENT_RENDERER == RENDERER_COMPATIBILITY` guard | Shader review on switch |",
		"| R-16 | Secret/token leak to public GitHub repo | `.gitignore` + secret prefix scanner | Auditor ERROR (redacted) |",
	]
	return "\n".join(lines) + "\n"


func _doc_07_roadmap() -> String:
	var lines: Array[String] = [
		"# 07 — Implementation Roadmap & Definition of Done",
		"",
		"## M0 — Foundation & Verified Context (Current)",
		"- [x] Folder skeleton, docs `00..08`, starter `database.sql` (10 tables), `design_tokens.json`, `.gitignore`.",
		"- [ ] Set `project.godot` renderer = `%s` (desktop + mobile) and Jolt Physics 3D." % TARGET_RENDERER,
		"- [ ] Run `ai_bundle_exporter.gd` -> `Verified: YES`, push `ai_export/`.",
		"",
		"## M1 — Core Engine Layer (Headless-Testable)",
		"- Implement `event_bus.gd`, `state_store.gd`, `undoable_command.gd`, `command_bus.gd`, `scene_document.gd`.",
		"- Register autoloads in `project.godot` (`EventBus`, `StateStore`, `CommandBus`, `PersistenceService` stub).",
		"- Write `res://tests/` unit tests for execute, undo, redo, validation failure rollback, and coalescing.",
		"- **DoD:** Zero compiler warnings, `ERRORS: 0`, core tests pass headless.",
		"",
		"## M2 — Design System & Workspace Shell",
		"- Implement `theme_builder.gd` (reads `design_tokens.json`), `icon_registry.gd` (SVG only, zero emoji).",
		"- Build `workspace.tscn` (set as `run/main_scene`), `topbar`, `menubar`, `toolbar`, `sidebar`, `hierarchy` (sticky `Tree` headers), `inspector`, `statusbar`, `palette` (`FuzzySearch`), `toast`, `popup`, `tooltip`, `keycap` (`resize_font_to_fit`), `splash_screen`.",
		"- **DoD:** Workspace launches at desktop + phone aspect ratios with Safe Area padding applied.",
		"",
		"## M3 — 3D Viewport, GestureArbitrator & Gizmos",
		"- Build `viewport.tscn` (`UPDATE_WHEN_VISIBLE = 2`) and `viewport_gizmos.gd` (sync `visible` + `process_mode`).",
		"- Implement `gesture_arbitrator.gd` (orbit/pan/pinch/gizmo priority, filters `DEVICE_ID_EMULATION = -1`).",
		"- Build `properties.tscn` host + initial modular sub-scenes (`tab_transform.tscn`, `tab_material.tscn`).",
		"- **DoD:** Touch + mouse orbit/pan/zoom/transform undo work smoothly without double events.",
		"",
		"## M4 — Persistence, Preferences & Keymaps",
		"- Implement `persistence_service.gd` with JSON atomic fallback (`tmp -> bak -> rename`) + optional SQLite adapter (`database.sql`).",
		"- Wire `preferences.tscn`, `recent_projects`, `keymap_bindings`, dirty indicator, and New/Open/Save/Save As.",
		"- **DoD:** Round-trip save/load preserves scene graph, components, settings, and keymaps.",
		"",
		"## M5 — QA, Profiling & Release Hardening",
		"- Resolve or justify every `[WARN]` in `__generated__/audit_report.md`.",
		"- Profile draw calls, VRAM (consider `rendering/textures/streaming/enabled`), and `multi_bounce_occlusion` cost.",
		"- Test debug export on target Android device (remember: local debugger fails on release exports).",
	]
	return "\n".join(lines) + "\n"


func _doc_08_ai_workflow() -> String:
	var lines: Array[String] = [
		"# 08 — AI Context Export & Reading Protocol",
		"",
		"## 1. Before Starting Any Milestone",
		"1. Run `res://tools/ai_bundle_exporter.gd` (`Ctrl+Shift+X`).",
		"2. Confirm every output line reports `[OK] ... (<= %d bytes)` and `Verified: YES`." % MAX_PART_BYTES,
		"3. Push ONLY `res://ai_export/` contents to the folder matching `base_raw_url`:",
		"   `%s`" % GITHUB_RAW_BASE_URL.trim_suffix("/"),
		"",
		"## 2. Chat Reading Rules",
		"1. Paste `00_MANIFEST.md` raw URL first.",
		"2. Paste **1 Batch per turn** directly in your message (chat reader only opens URLs present in the user prompt).",
		"3. Confirm the last line `<!-- END_OF_PART: bundle_XX.md | ... -->` on every link before continuing.",
		"4. Never conclude on a `[CHUNK k/N]` file until all chunks `1..N` are read.",
		"5. Always treat `__generated__/scene_index.md` as truth for live `.tscn` NodePaths.",
		"",
		"## 3. Iteration Loop",
		"Read full context -> Plan small diff -> Implement in Godot 4.8 -> Run tests/device check -> Re-export -> Confirm `ERRORS: 0`.",
	]
	return "\n".join(lines) + "\n"


# ---------------- Starter Data & Git Config ----------------

func _build_gitignore() -> String:
	var lines: Array[String] = [
		"# Godot 4+ cache & temp files",
		".godot/",
		"*.tmp",
		"*.bak",
		"*.swp",
		"",
		"# Legacy bundle dumps (never commit)",
		"_bundle/",
		"ai_bundles/",
		"",
		"# Local exports & builds",
		"/android/",
		"build/",
		"builds/",
		"export/",
		"exports/",
		"*.pck",
		"*.apk",
		"*.aab",
		"*.exe",
		"",
		"# Uncomment if pushing ai_export/ to a separate AI-context repo",
		"# ai_export/",
		"",
		"# OS / IDE",
		".DS_Store",
		"Thumbs.db",
		".vscode/",
		".idea/",
	]
	return "\n".join(lines) + "\n"


func _build_starter_sql() -> String:
	var lines: Array[String] = [
		"-- AOI-Studio v2.0 Unified Schema (10 tables, SQLite-compatible)",
		"PRAGMA foreign_keys = ON;",
		"",
		"CREATE TABLE IF NOT EXISTS schema_meta (",
		"    key TEXT PRIMARY KEY,",
		"    value TEXT NOT NULL,",
		"    updated_at TEXT NOT NULL",
		");",
		"INSERT OR IGNORE INTO schema_meta (key, value, updated_at)",
		"VALUES ('schema_version', '1', CURRENT_TIMESTAMP);",
		"",
		"CREATE TABLE IF NOT EXISTS app_settings (",
		"    key TEXT PRIMARY KEY,",
		"    value_json TEXT NOT NULL,",
		"    updated_at TEXT NOT NULL",
		");",
		"",
		"CREATE TABLE IF NOT EXISTS recent_projects (",
		"    project_path TEXT PRIMARY KEY,",
		"    project_name TEXT NOT NULL,",
		"    last_opened_at TEXT NOT NULL",
		");",
		"",
		"CREATE TABLE IF NOT EXISTS keymap_bindings (",
		"    preset_name TEXT NOT NULL,",
		"    action_id TEXT NOT NULL,",
		"    context_scope TEXT NOT NULL,",
		"    binding_json TEXT NOT NULL,",
		"    updated_at TEXT NOT NULL,",
		"    PRIMARY KEY (preset_name, action_id, context_scope)",
		");",
		"",
		"CREATE TABLE IF NOT EXISTS projects (",
		"    id TEXT PRIMARY KEY,",
		"    name TEXT NOT NULL,",
		"    renderer TEXT NOT NULL,",
		"    created_at TEXT NOT NULL,",
		"    updated_at TEXT NOT NULL",
		");",
		"",
		"CREATE TABLE IF NOT EXISTS scenes (",
		"    id TEXT PRIMARY KEY,",
		"    project_id TEXT NOT NULL,",
		"    name TEXT NOT NULL,",
		"    is_main INTEGER NOT NULL DEFAULT 0 CHECK (is_main IN (0, 1)),",
		"    updated_at TEXT NOT NULL,",
		"    FOREIGN KEY (project_id) REFERENCES projects(id) ON DELETE CASCADE",
		");",
		"",
		"CREATE TABLE IF NOT EXISTS entities (",
		"    id TEXT PRIMARY KEY,",
		"    scene_id TEXT NOT NULL,",
		"    parent_id TEXT,",
		"    name TEXT NOT NULL,",
		"    entity_type TEXT NOT NULL DEFAULT 'node3d',",
		"    transform_json TEXT NOT NULL DEFAULT '{}',",
		"    sort_order INTEGER NOT NULL DEFAULT 0,",
		"    visible INTEGER NOT NULL DEFAULT 1 CHECK (visible IN (0, 1)),",
		"    locked INTEGER NOT NULL DEFAULT 0 CHECK (locked IN (0, 1)),",
		"    FOREIGN KEY (scene_id) REFERENCES scenes(id) ON DELETE CASCADE,",
		"    FOREIGN KEY (parent_id) REFERENCES entities(id) ON DELETE CASCADE",
		");",
		"",
		"CREATE TABLE IF NOT EXISTS entity_components (",
		"    id TEXT PRIMARY KEY,",
		"    entity_id TEXT NOT NULL,",
		"    component_type TEXT NOT NULL,",
		"    payload_json TEXT NOT NULL DEFAULT '{}',",
		"    UNIQUE (entity_id, component_type),",
		"    FOREIGN KEY (entity_id) REFERENCES entities(id) ON DELETE CASCADE",
		");",
		"",
		"CREATE TABLE IF NOT EXISTS assets (",
		"    id TEXT PRIMARY KEY,",
		"    project_id TEXT NOT NULL,",
		"    res_path TEXT NOT NULL,",
		"    kind TEXT NOT NULL,",
		"    sha256 TEXT,",
		"    created_at TEXT NOT NULL,",
		"    UNIQUE (project_id, res_path),",
		"    FOREIGN KEY (project_id) REFERENCES projects(id) ON DELETE CASCADE",
		");",
		"",
		"CREATE TABLE IF NOT EXISTS command_history (",
		"    id INTEGER PRIMARY KEY AUTOINCREMENT,",
		"    scene_id TEXT NOT NULL,",
		"    revision INTEGER NOT NULL,",
		"    command_type TEXT NOT NULL,",
		"    label TEXT NOT NULL,",
		"    payload_json TEXT NOT NULL,",
		"    created_at TEXT NOT NULL,",
		"    FOREIGN KEY (scene_id) REFERENCES scenes(id) ON DELETE CASCADE",
		");",
		"",
		"CREATE INDEX IF NOT EXISTS idx_recent_opened ON recent_projects(last_opened_at DESC);",
		"CREATE INDEX IF NOT EXISTS idx_scenes_project ON scenes(project_id);",
		"CREATE INDEX IF NOT EXISTS idx_entities_scene_parent ON entities(scene_id, parent_id, sort_order);",
		"CREATE INDEX IF NOT EXISTS idx_components_entity ON entity_components(entity_id);",
		"CREATE INDEX IF NOT EXISTS idx_history_scene_rev ON command_history(scene_id, revision);",
	]
	return "\n".join(lines) + "\n"


func _build_starter_tokens() -> String:
	var tokens := {
		"meta": {
			"name": PROJECT_NAME,
			"architecture_version": ARCH_VERSION,
			"icon_policy": "svg_only_no_emoji",
		},
		"colors": {
			"bg_base": "#1D1F23",
			"bg_surface": "#282828",
			"bg_elevated": "#32353B",
			"border_subtle": "#3C3F46",
			"border_focus": "#4772B3",
			"text_primary": "#E6E8EC",
			"text_secondary": "#B4B8C0",
			"text_muted": "#7C828E",
			"accent": "#4772B3",
			"accent_hover": "#5A84C4",
			"danger": "#E05252",
			"warning": "#D9A036",
			"success": "#3FA870",
		},
		"spacing": {
			"xs": 4,
			"sm": 8,
			"md": 12,
			"lg": 16,
			"xl": 24,
		},
		"radius": {
			"sm": 4,
			"md": 6,
			"lg": 10,
		},
		"touch": {
			"touch_min_px": 44,
			"hit_padding": 6,
		},
		"typography": {
			"caption": 11,
			"body": 13,
			"subtitle": 15,
			"title": 18,
			"min_auto": 10,
		},
		"layout": {
			"topbar_h": 40,
			"toolbar_h": 38,
			"statusbar_h": 24,
			"dock_min_w": 240,
		},
	}
	return JSON.stringify(tokens, "\t") + "\n"

````

---
## FILE: `res://.editorconfig`
- lines: 5 | bytes: 33 | sha256: `3b2c749c8a94`

```ini
root = true

[*]
charset = utf-8

```

---
## FILE: `res://.gitattributes`
- lines: 3 | bytes: 80 | sha256: `21b01a606c9f`

```text
# Normalize EOL for all files that Git considers text files.
* text=auto eol=lf

```

---
## FILE: `res://.gitignore`
- lines: 30 | bytes: 333 | sha256: `45bac9194543`

```text
# Godot 4+ cache & temp files
.godot/
*.tmp
*.bak
*.swp

# Legacy bundle dumps (never commit)
_bundle/
ai_bundles/

# Local exports & builds
/android/
build/
builds/
export/
exports/
*.pck
*.apk
*.aab
*.exe

# Uncomment if pushing ai_export/ to a separate AI-context repo
# ai_export/

# OS / IDE
.DS_Store
Thumbs.db
.vscode/
.idea/

```

<!-- END_OF_PART: bundle_03.md | PART: 3/3 | BYTES: 18073/28000 | ENTRIES: 4 | NEXT: NONE -->
