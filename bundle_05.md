# AI Bundle Part 5/5
> File: `bundle_05.md` | Next: NONE
> Generated: 2026-12-20 15:50:41 UTC | Engine: Godot 4.8-stable (official)
> Integrity: Verify the final line `END_OF_PART` below before proceeding.

---
## FILE: `res://tools/project_bootstrap.gd` [CHUNK 3/3]
- lines: 717 | bytes: 38167 | sha256: `8b450f638b15`

````gdscript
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
- lines: 4 | bytes: 46 | sha256: `d6194b1a1762`

```text
# Godot 4+ specific ignores
.godot/
/android/

```

<!-- END_OF_PART: bundle_05.md | PART: 5/5 | BYTES: 3984/28000 | ENTRIES: 4 | NEXT: NONE -->
