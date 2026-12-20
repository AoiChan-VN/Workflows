# AI Context Bundle — `bundle_04.md` (Part 4/9)
- Generated (UTC): `2026-12-20 09:23:30Z`
- Categories: Core/Commands
- Next part: `https://raw.githubusercontent.com/AoiChan-VN/Workflows/refs/heads/main/ai_bundles/bundle_05.md`
- Integrity check: xac nhan cuoi file co dong `<!-- END_OF_PART: bundle_04.md | ... -->`.

## Files in this part
- `res://src/core/persistence_service.gd`
- `res://src/core/scene_document.gd`

---

### `res://src/core/persistence_service.gd` [lines 1-670 of 670 | sha256: affb792258af]
```gdscript
extends Node

# Autoload: PersistenceService - Ho tro JsonAtomicAdapter (mac dinh) va SqliteAdapter (sqlite).

enum Backend {
	JSON_ATOMIC = 0,
	SQLITE = 1,
}

# Doi sang Backend.SQLITE khi da cai GDExtension godot-sqlite.
const ACTIVE_BACKEND: Backend = Backend.JSON_ATOMIC

const JSON_STATE_PATH: String = "user://state.json"
const SQLITE_DB_PATH: String = "user://aoi_studio.db"
const SCHEMA_SQL_PATH: String = "res://data/schemas/database.sql"
const MAX_UNPINNED_RECENTS: int = 30
const STATE_FORMAT_VERSION: int = 1


class JsonAtomicAdapter extends RefCounted:
	var file_path: String = JSON_STATE_PATH

	func _init(p_path: String = JSON_STATE_PATH) -> void:
		file_path = p_path

	func get_backend_name() -> String:
		return "JSON_ATOMIC"

	func load_state() -> Dictionary:
		var primary: Dictionary = _read_json_file(file_path)
		if bool(primary.get("ok", false)):
			primary["recovered"] = false
			return primary
		var bak_path: String = file_path + ".bak"
		if FileAccess.file_exists(bak_path):
			var backup: Dictionary = _read_json_file(bak_path)
			if bool(backup.get("ok", false)):
				backup["recovered"] = true
				return backup
		return {"ok": false, "data": {}, "error": str(primary.get("error", "State file missing")), "recovered": false}

	func save_state(payload: Dictionary) -> Dictionary:
		var tmp_path: String = file_path + ".tmp"
		var json_text: String = JSON.stringify(payload, "\t")
		var file: FileAccess = FileAccess.open(tmp_path, FileAccess.WRITE)
		if file == null:
			return {"ok": false, "error": "Cannot open temp file: %s" % error_string(FileAccess.get_open_error())}
		file.store_string(json_text)
		file.flush()
		var write_err: Error = file.get_error()
		file = null
		if write_err != OK or json_text.length() < 2:
			return {"ok": false, "error": "Write temp failed: %s" % error_string(write_err)}

		var target_global: String = ProjectSettings.globalize_path(file_path)
		var tmp_global: String = ProjectSettings.globalize_path(tmp_path)
		var bak_global: String = target_global + ".bak"
		var had_existing: bool = FileAccess.file_exists(file_path)

		if had_existing:
			var copy_err: Error = DirAccess.copy_absolute(target_global, bak_global)
			if copy_err != OK:
				return {"ok": false, "error": "Backup failed: %s" % error_string(copy_err)}
			var rm_err: Error = DirAccess.remove_absolute(target_global)
			if rm_err != OK:
				return {"ok": false, "error": "Replace remove failed: %s" % error_string(rm_err)}

		var rename_err: Error = DirAccess.rename_absolute(tmp_global, target_global)
		if rename_err != OK:
			if had_existing and FileAccess.file_exists(file_path + ".bak"):
				DirAccess.copy_absolute(bak_global, target_global)
			return {"ok": false, "error": "Atomic rename failed: %s" % error_string(rename_err)}
		return {"ok": true, "error": ""}

	func _read_json_file(path: String) -> Dictionary:
		if not FileAccess.file_exists(path):
			return {"ok": false, "data": {}, "error": "File does not exist"}
		var file: FileAccess = FileAccess.open(path, FileAccess.READ)
		if file == null:
			return {"ok": false, "data": {}, "error": error_string(FileAccess.get_open_error())}
		var text: String = file.get_as_text()
		file = null
		var parser: JSON = JSON.new()
		if parser.parse(text) != OK or not (parser.data is Dictionary):
			return {"ok": false, "data": {}, "error": "Corrupt JSON at line %d" % parser.get_error_line()}
		return {"ok": true, "data": parser.data as Dictionary, "error": ""}


class SqliteAdapter extends RefCounted:
	var db_path: String = SQLITE_DB_PATH
	var schema_path: String = SCHEMA_SQL_PATH

	func _init(p_db_path: String = SQLITE_DB_PATH, p_schema_path: String = SCHEMA_SQL_PATH) -> void:
		db_path = p_db_path
		schema_path = p_schema_path

	func is_available() -> bool:
		return ClassDB.class_exists(&"SQLite")

	func get_backend_name() -> String:
		return "SQLITE"

	func load_state() -> Dictionary:
		if not is_available():
			return {"ok": false, "data": {}, "error": "SQLite GDExtension not installed", "recovered": false}
		var db: Object = _open_db()
		if db == null:
			return {"ok": false, "data": {}, "error": "Failed to open SQLite database", "recovered": false}
		_apply_schema(db)

		var settings: Dictionary = {}
		var last_session: String = ""
		db.call("query", "SELECT setting_key, setting_value, value_type FROM app_settings;")
		var s_rows: Variant = db.get("query_result")
		if s_rows is Array:
			for raw_row: Variant in s_rows as Array:
				if raw_row is Dictionary:
					var row: Dictionary = raw_row as Dictionary
					var k: String = str(row.get("setting_key", ""))
					var v_str: String = str(row.get("setting_value", ""))
					if k == "__last_session_path":
						last_session = v_str
					elif not k.is_empty():
						settings[k] = StateStore.coerce_setting_value(k, v_str)

		var recents: Array[Dictionary] = []
		db.call("query", "SELECT file_path, title, template_type, thumbnail_path, file_size_bytes, is_pinned, last_opened_at FROM recent_projects ORDER BY is_pinned DESC, last_opened_at DESC;")
		var r_rows: Variant = db.get("query_result")
		if r_rows is Array:
			for raw_row: Variant in r_rows as Array:
				if raw_row is Dictionary:
					var row: Dictionary = raw_row as Dictionary
					recents.append({
						"file_path": str(row.get("file_path", "")),
						"title": str(row.get("title", "")),
						"template_type": str(row.get("template_type", "General")),
						"thumbnail_path": str(row.get("thumbnail_path", "")),
						"file_size_bytes": int(row.get("file_size_bytes", 0)),
						"is_pinned": int(row.get("is_pinned", 0)) != 0,
						"last_opened_at": int(row.get("last_opened_at", 0)),
					})

		var keymaps: Dictionary = {}
		db.call("query", "SELECT preset_name, action_id, context_scope, shortcut_display, description, is_custom FROM keymap_bindings;")
		var k_rows: Variant = db.get("query_result")
		if k_rows is Array:
			for raw_row: Variant in k_rows as Array:
				if raw_row is Dictionary:
					var row: Dictionary = raw_row as Dictionary
					var preset: String = str(row.get("preset_name", ""))
					var action_id: String = str(row.get("action_id", ""))
					var ctx: String = str(row.get("context_scope", ""))
					var comp_key: String = "%s|%s|%s" % [preset, action_id, ctx]
					keymaps[comp_key] = {
						"preset_name": preset,
						"action_id": action_id,
						"context_scope": ctx,
						"shortcut_display": str(row.get("shortcut_display", "")),
						"description": str(row.get("description", "")),
						"is_custom": int(row.get("is_custom", 0)) != 0,
					}

		db.call("close_db")
		return {
			"ok": true,
			"recovered": false,
			"error": "",
			"data": {
				"format_version": STATE_FORMAT_VERSION,
				"last_session_path": last_session,
				"app_settings": settings,
				"recent_projects": recents,
				"keymap_bindings": keymaps,
			},
		}

	func save_state(payload: Dictionary) -> Dictionary:
		if not is_available():
			return {"ok": false, "error": "SQLite GDExtension not installed"}
		var db: Object = _open_db()
		if db == null:
			return {"ok": false, "error": "Failed to open SQLite database"}
		_apply_schema(db)

		var now_ts: int = int(Time.get_unix_time_from_system())
		var settings: Dictionary = payload.get("app_settings", {}) as Dictionary
		for raw_k: Variant in settings.keys():
			var k: String = str(raw_k)
			var t_name: String = str(StateStore.SETTING_TYPES.get(k, "string"))
			var v_str: String = str(settings[raw_k])
			db.call(
				"query_with_bindings",
				"INSERT OR REPLACE INTO app_settings (setting_key, setting_value, value_type, updated_at) VALUES (?, ?, ?, ?);",
				[k, v_str, t_name, now_ts]
			)

		var last_session: String = str(payload.get("last_session_path", ""))
		db.call(
			"query_with_bindings",
			"INSERT OR REPLACE INTO app_settings (setting_key, setting_value, value_type, updated_at) VALUES (?, ?, ?, ?);",
			["__last_session_path", last_session, "string", now_ts]
		)

		db.call("query", "DELETE FROM recent_projects;")
		var recents_raw: Variant = payload.get("recent_projects", [])
		if recents_raw is Array:
			for raw_item: Variant in recents_raw as Array:
				if raw_item is Dictionary:
					var item: Dictionary = raw_item as Dictionary
					db.call(
						"query_with_bindings",
						"INSERT OR REPLACE INTO recent_projects (file_path, title, template_type, thumbnail_path, file_size_bytes, is_pinned, last_opened_at) VALUES (?, ?, ?, ?, ?, ?, ?);",
						[
							str(item.get("file_path", "")),
							str(item.get("title", "")),
							str(item.get("template_type", "General")),
							str(item.get("thumbnail_path", "")),
							int(item.get("file_size_bytes", 0)),
							1 if bool(item.get("is_pinned", false)) else 0,
							int(item.get("last_opened_at", now_ts)),
						]
					)

		var keymaps_raw: Variant = payload.get("keymap_bindings", {})
		if keymaps_raw is Dictionary:
			for raw_entry: Variant in (keymaps_raw as Dictionary).values():
				if raw_entry is Dictionary:
					var entry: Dictionary = raw_entry as Dictionary
					db.call(
						"query_with_bindings",
						"INSERT OR REPLACE INTO keymap_bindings (preset_name, action_id, context_scope, shortcut_display, description, is_custom, updated_at) VALUES (?, ?, ?, ?, ?, ?, ?);",
						[
							str(entry.get("preset_name", "")),
							str(entry.get("action_id", "")),
							str(entry.get("context_scope", "")),
							str(entry.get("shortcut_display", "")),
							str(entry.get("description", "")),
							1 if bool(entry.get("is_custom", false)) else 0,
							now_ts,
						]
					)

		db.call("close_db")
		return {"ok": true, "error": ""}

	func _open_db() -> Object:
		var db: Object = ClassDB.instantiate(&"SQLite")
		if db == null:
			return null
		db.set("path", db_path)
		var opened: Variant = db.call("open_db")
		if opened is bool and not bool(opened):
			return null
		return db

	func _apply_schema(db: Object) -> void:
		if not FileAccess.file_exists(schema_path):
			return
		var file: FileAccess = FileAccess.open(schema_path, FileAccess.READ)
		if file == null:
			return
		var content: String = file.get_as_text()
		file = null
		var cleaned_lines: PackedStringArray = []
		for line: String in content.split("\n"):
			var trimmed: String = line.strip_edges()
			if trimmed.is_empty() or trimmed.begins_with("--"):
				continue
			cleaned_lines.append(line)
		var joined: String = "\n".join(cleaned_lines)
		for raw_stmt: String in joined.split(";"):
			var stmt: String = raw_stmt.strip_edges()
			if not stmt.is_empty():
				db.call("query", stmt + ";")


var _json_adapter: JsonAtomicAdapter = JsonAtomicAdapter.new()
var _sqlite_adapter: SqliteAdapter = SqliteAdapter.new()
var _use_sqlite: bool = false

var _settings: Dictionary = {}
var _recent_projects: Array[Dictionary] = []
var _keymap_bindings: Dictionary = {}
var _last_session_path: String = ""
var _is_dirty: bool = false


func _ready() -> void:
	_use_sqlite = (ACTIVE_BACKEND == Backend.SQLITE and _sqlite_adapter.is_available())
	if ACTIVE_BACKEND == Backend.SQLITE and not _use_sqlite:
		push_warning("PersistenceService: Khong tim thay GDExtension SQLite, tu dong chuyen sang JsonAtomicAdapter.")
	load_all()
	if StateStore != null:
		StateStore.apply_settings_bulk(_settings, true)
	if CommandBus != null:
		CommandBus.set_max_steps(int(get_setting("undo_steps", 64)))
	if EventBus != null and not EventBus.setting_changed.is_connected(_on_state_setting_changed):
		EventBus.setting_changed.connect(_on_state_setting_changed)


func _exit_tree() -> void:
	if EventBus != null and EventBus.setting_changed.is_connected(_on_state_setting_changed):
		EventBus.setting_changed.disconnect(_on_state_setting_changed)


func _notification(what: int) -> void:
	if what == NOTIFICATION_APPLICATION_PAUSED and _is_dirty:
		save_all()


func get_active_backend_name() -> String:
	return _sqlite_adapter.get_backend_name() if _use_sqlite else _json_adapter.get_backend_name()


func load_all() -> bool:
	_settings = StateStore.DEFAULT_SETTINGS.duplicate(true)
	_recent_projects.clear()
	_keymap_bindings = _build_default_keymaps()
	_last_session_path = ""

	var res: Dictionary = _sqlite_adapter.load_state() if _use_sqlite else _json_adapter.load_state()
	if not bool(res.get("ok", false)):
		_is_dirty = false
		return false

	var data: Dictionary = res.get("data", {}) as Dictionary
	_last_session_path = str(data.get("last_session_path", ""))

	var loaded_settings: Variant = data.get("app_settings", {})
	if loaded_settings is Dictionary:
		for raw_key: Variant in (loaded_settings as Dictionary).keys():
			var key: String = str(raw_key)
			if StateStore.DEFAULT_SETTINGS.has(key):
				_settings[key] = StateStore.coerce_setting_value(key, (loaded_settings as Dictionary)[raw_key])

	var loaded_recents: Variant = data.get("recent_projects", [])
	if loaded_recents is Array:
		for raw_item: Variant in loaded_recents as Array:
			if raw_item is Dictionary:
				var item: Dictionary = raw_item as Dictionary
				var fp: String = str(item.get("file_path", "")).strip_edges()
				if not fp.is_empty():
					_recent_projects.append({
						"file_path": fp,
						"title": str(item.get("title", fp.get_file().get_basename())),
						"template_type": str(item.get("template_type", "General")),
						"thumbnail_path": str(item.get("thumbnail_path", "")),
						"file_size_bytes": maxi(0, int(item.get("file_size_bytes", 0))),
						"is_pinned": bool(item.get("is_pinned", false)),
						"last_opened_at": int(item.get("last_opened_at", 0)),
					})
	_sort_recent_projects()

	var loaded_keymaps: Variant = data.get("keymap_bindings", {})
	if loaded_keymaps is Dictionary:
		for raw_entry: Variant in (loaded_keymaps as Dictionary).values():
			if raw_entry is Dictionary:
				var entry: Dictionary = raw_entry as Dictionary
				var preset: String = str(entry.get("preset_name", ""))
				var action_id: String = str(entry.get("action_id", ""))
				var ctx: String = str(entry.get("context_scope", ""))
				if preset.is_empty() or action_id.is_empty() or ctx.is_empty():
					continue
				var comp_key: String = make_keymap_key(preset, action_id, ctx)
				_keymap_bindings[comp_key] = {
					"preset_name": preset,
					"action_id": action_id,
					"context_scope": ctx,
					"shortcut_display": str(entry.get("shortcut_display", "")),
					"description": str(entry.get("description", "")),
					"is_custom": bool(entry.get("is_custom", false)),
				}

	_is_dirty = false
	if bool(res.get("recovered", false)) and EventBus != null:
		EventBus.toast_requested.emit("Recovered settings from backup file.", "warning", 3.5)
	return true


func save_all() -> bool:
	var payload: Dictionary = {
		"format_version": STATE_FORMAT_VERSION,
		"last_session_path": _last_session_path,
		"app_settings": _settings.duplicate(true),
		"recent_projects": _recent_projects.duplicate(true),
		"keymap_bindings": _keymap_bindings.duplicate(true),
	}
	var res: Dictionary = _sqlite_adapter.save_state(payload) if _use_sqlite else _json_adapter.save_state(payload)
	if bool(res.get("ok", false)):
		_is_dirty = false
		if EventBus != null:
			EventBus.persistence_saved.emit(get_active_backend_name())
		return true
	var err_msg: String = str(res.get("error", "Unknown persistence error"))
	push_error("PersistenceService.save_all failed: %s" % err_msg)
	if EventBus != null:
		EventBus.persistence_failed.emit(err_msg)
		EventBus.toast_requested.emit("Save settings failed: %s" % err_msg, "error", 4.0)
	return false


func get_setting(key: String, default_value: Variant = null) -> Variant:
	if _settings.has(key):
		return _settings[key]
	if StateStore.DEFAULT_SETTINGS.has(key):
		return StateStore.DEFAULT_SETTINGS[key]
	return default_value


func get_all_settings() -> Dictionary:
	return _settings.duplicate(true)


func set_setting(key: String, value: Variant, auto_persist: bool = false) -> void:
	if not StateStore.DEFAULT_SETTINGS.has(key):
		return
	var typed_val: Variant = StateStore.coerce_setting_value(key, value)
	if _settings.has(key) and _settings[key] == typed_val:
		return
	_settings[key] = typed_val
	_is_dirty = true
	if StateStore != null:
		StateStore.set_setting(key, typed_val, true)
	if auto_persist:
		save_all()


func set_settings_bulk(values: Dictionary, auto_persist: bool = true) -> void:
	for raw_key: Variant in values.keys():
		var key: String = str(raw_key)
		if StateStore.DEFAULT_SETTINGS.has(key):
			_settings[key] = StateStore.coerce_setting_value(key, values[raw_key])
			_is_dirty = true
	if StateStore != null:
		StateStore.apply_settings_bulk(_settings, true)
	if auto_persist:
		save_all()


func get_recent_projects(limit: int = 20) -> Array[Dictionary]:
	_sort_recent_projects()
	var result: Array[Dictionary] = []
	var max_items: int = mini(maxi(0, limit), _recent_projects.size())
	for i: int in range(max_items):
		result.append(_recent_projects[i].duplicate(true))
	return result


func upsert_recent_project(
	file_path: String,
	title: String,
	template_type: String = "General",
	file_size_bytes: int = 0,
	thumbnail_path: String = ""
) -> void:
	var clean_path: String = file_path.strip_edges()
	if clean_path.is_empty():
		return
	var now_ts: int = int(Time.get_unix_time_from_system())
	var kept_pin: bool = false
	for i: int in range(_recent_projects.size() - 1, -1, -1):
		if str(_recent_projects[i].get("file_path", "")) == clean_path:
			kept_pin = bool(_recent_projects[i].get("is_pinned", false))
			_recent_projects.remove_at(i)
	_recent_projects.append({
		"file_path": clean_path,
		"title": title if not title.is_empty() else clean_path.get_file().get_basename(),
		"template_type": template_type,
		"thumbnail_path": thumbnail_path,
		"file_size_bytes": maxi(0, file_size_bytes),
		"is_pinned": kept_pin,
		"last_opened_at": now_ts,
	})
	_sort_recent_projects()
	var unpinned_seen: int = 0
	for i: int in range(_recent_projects.size()):
		if i >= _recent_projects.size():
			break
		if not bool(_recent_projects[i].get("is_pinned", false)):
			unpinned_seen += 1
			if unpinned_seen > MAX_UNPINNED_RECENTS:
				_recent_projects.resize(i)
				break
	_is_dirty = true
	save_all()
	if EventBus != null:
		EventBus.recent_projects_changed.emit()


func remove_recent_project(file_path: String) -> void:
	var changed: bool = false
	for i: int in range(_recent_projects.size() - 1, -1, -1):
		if str(_recent_projects[i].get("file_path", "")) == file_path:
			_recent_projects.remove_at(i)
			changed = true
	if changed:
		_is_dirty = true
		save_all()
		if EventBus != null:
			EventBus.recent_projects_changed.emit()


func toggle_pin_recent_project(file_path: String) -> void:
	for entry: Dictionary in _recent_projects:
		if str(entry.get("file_path", "")) == file_path:
			entry["is_pinned"] = not bool(entry.get("is_pinned", false))
			_sort_recent_projects()
			_is_dirty = true
			save_all()
			if EventBus != null:
				EventBus.recent_projects_changed.emit()
			return


func get_keymap_bindings(preset_name: String = "", search_filter: String = "") -> Array[Dictionary]:
	var query: String = search_filter.strip_edges().to_lower()
	var results: Array[Dictionary] = []
	for raw_entry: Variant in _keymap_bindings.values():
		var entry: Dictionary = raw_entry as Dictionary
		if not preset_name.is_empty() and str(entry.get("preset_name", "")) != preset_name:
			continue
		if not query.is_empty():
			var haystack: String = "%s %s %s %s" % [
				str(entry.get("action_id", "")),
				str(entry.get("context_scope", "")),
				str(entry.get("shortcut_display", "")),
				str(entry.get("description", "")),
			]
			if not haystack.to_lower().contains(query):
				continue
		results.append(entry.duplicate(true))
	results.sort_custom(func(a: Dictionary, b: Dictionary) -> bool:
		var ca: String = str(a.get("context_scope", ""))
		var cb: String = str(b.get("context_scope", ""))
		if ca == cb:
			return str(a.get("action_id", "")) < str(b.get("action_id", ""))
		return ca < cb
	)
	return results


func set_keymap_binding(
	preset_name: String,
	action_id: String,
	context_scope: String,
	shortcut_display: String,
	description: String = "",
	is_custom: bool = true
) -> void:
	var comp_key: String = make_keymap_key(preset_name, action_id, context_scope)
	var prev_desc: String = description
	if prev_desc.is_empty() and _keymap_bindings.has(comp_key):
		prev_desc = str((_keymap_bindings[comp_key] as Dictionary).get("description", ""))
	_keymap_bindings[comp_key] = {
		"preset_name": preset_name,
		"action_id": action_id,
		"context_scope": context_scope,
		"shortcut_display": shortcut_display,
		"description": prev_desc,
		"is_custom": is_custom,
	}
	_is_dirty = true
	if EventBus != null:
		EventBus.keymap_changed.emit(preset_name)


func reset_keymap_preset(preset_name: String) -> void:
	var defaults: Dictionary = _build_default_keymaps()
	var keys_to_remove: Array[String] = []
	for raw_k: Variant in _keymap_bindings.keys():
		var k: String = str(raw_k)
		var entry: Dictionary = _keymap_bindings[k] as Dictionary
		if str(entry.get("preset_name", "")) == preset_name:
			keys_to_remove.append(k)
	for k: String in keys_to_remove:
		_keymap_bindings.erase(k)
	for raw_k: Variant in defaults.keys():
		var k: String = str(raw_k)
		var entry: Dictionary = defaults[k] as Dictionary
		if str(entry.get("preset_name", "")) == preset_name:
			_keymap_bindings[k] = entry
	_is_dirty = true
	save_all()
	if EventBus != null:
		EventBus.keymap_changed.emit(preset_name)


func get_last_session_path() -> String:
	return _last_session_path


func set_last_session_path(path: String) -> void:
	var clean: String = path.strip_edges()
	if _last_session_path == clean:
		return
	_last_session_path = clean
	_is_dirty = true
	save_all()


static func make_keymap_key(preset_name: String, action_id: String, context_scope: String) -> String:
	return "%s|%s|%s" % [preset_name, action_id, context_scope]


func _on_state_setting_changed(key: String, value: Variant) -> void:
	if StateStore.DEFAULT_SETTINGS.has(key):
		var coerced: Variant = StateStore.coerce_setting_value(key, value)
		if not _settings.has(key) or _settings[key] != coerced:
			_settings[key] = coerced
			_is_dirty = true


func _sort_recent_projects() -> void:
	_recent_projects.sort_custom(func(a: Dictionary, b: Dictionary) -> bool:
		var pa: bool = bool(a.get("is_pinned", false))
		var pb: bool = bool(b.get("is_pinned", false))
		if pa != pb:
			return pa
		return int(a.get("last_opened_at", 0)) > int(b.get("last_opened_at", 0))
	)


func _build_default_keymaps() -> Dictionary:
	var seeds: Array[Array] = [
		["Blender", "view.orbit", "3D Viewport", "MMB Drag", "Xoay camera quanh diem nhin"],
		["Blender", "view.pan", "3D Viewport", "Shift + MMB Drag", "Di chuyen camera theo mat phang"],
		["Blender", "view.zoom", "3D Viewport", "Mouse Wheel", "Phong to / thu nho goc nhin"],
		["Blender", "view.frame_selected", "3D Viewport", "Numpad .", "Can giua doi tuong dang chon"],
		["Blender", "transform.move", "Object Mode", "G", "Di chuyen doi tuong"],
		["Blender", "transform.rotate", "Object Mode", "R", "Xoay doi tuong"],
		["Blender", "transform.scale", "Object Mode", "S", "Thay doi ti le doi tuong"],
		["Blender", "object.add_menu", "3D Viewport", "Shift + A", "Them doi tuong moi"],
		["Blender", "object.duplicate", "Object Mode", "Shift + D", "Nhan ban doi tuong"],
		["Blender", "object.delete", "Object Mode", "X", "Xoa doi tuong dang chon"],
		["Blender", "edit.undo", "Global", "Ctrl + Z", "Hoan tac thao tac"],
		["Blender", "edit.redo", "Global", "Ctrl + Shift + Z", "Lam lai thao tac"],
		["Blender", "edit.adjust_last_op", "3D Viewport", "F9", "Chinh sua tham so lenh cuoi"],
		["Blender", "timeline.play_toggle", "Timeline", "Space", "Chay / tam dung hoat anh"],
		["Industry", "view.orbit", "3D Viewport", "Alt + LMB Drag", "Xoay camera kieu Industry"],
		["Industry", "view.pan", "3D Viewport", "Alt + MMB Drag", "Di chuyen camera kieu Industry"],
		["Industry", "view.zoom", "3D Viewport", "Alt + RMB Drag", "Zoom camera kieu Industry"],
		["Industry", "transform.move", "Object Mode", "W", "Cong cu Move"],
		["Industry", "transform.rotate", "Object Mode", "E", "Cong cu Rotate"],
		["Industry", "transform.scale", "Object Mode", "R", "Cong cu Scale"],
		["Industry", "view.frame_selected", "3D Viewport", "F", "Can giua doi tuong dang chon"],
		["Industry", "edit.undo", "Global", "Ctrl + Z", "Hoan tac thao tac"],
		["Industry", "edit.redo", "Global", "Ctrl + Y", "Lam lai thao tac"],
		["MobileTouch", "view.orbit", "3D Viewport", "1-Finger Drag", "Keo 1 ngon de xoay camera"],
		["MobileTouch", "view.pan", "3D Viewport", "2-Finger Drag", "Keo 2 ngon de di chuyen camera"],
		["MobileTouch", "view.zoom", "3D Viewport", "2-Finger Pinch", "Chum / mo 2 ngon de zoom"],
		["MobileTouch", "select.pick", "3D Viewport", "Tap", "Cham ngan de chon doi tuong"],
		["MobileTouch", "menu.context", "3D Viewport", "Long Press", "Nhan giu mo menu ngu canh"],
		["MobileTouch", "transform.gizmo_drag", "Object Mode", "Drag Axis Handle", "Keo mui ten Gizmo de bien doi"],
		["MobileTouch", "edit.undo", "Global", "Menu Edit -> Undo", "Hoan tac thao tac"],
	]
	var out: Dictionary = {}
	for row: Array in seeds:
		var preset: String = str(row[0])
		var action_id: String = str(row[1])
		var ctx: String = str(row[2])
		var comp_key: String = make_keymap_key(preset, action_id, ctx)
		out[comp_key] = {
			"preset_name": preset,
			"action_id": action_id,
			"context_scope": ctx,
			"shortcut_display": str(row[3]),
			"description": str(row[4]),
			"is_custom": false,
		}
	return out
```

### `res://src/core/scene_document.gd` [lines 1-890 of 890 | sha256: bf3df7c10ba5]
```gdscript
class_name SceneDocument
extends RefCounted

const FORMAT_VERSION: int = 1


static func vec3_to_array(v: Vector3) -> Array[float]:
	var arr: Array[float] = [v.x, v.y, v.z]
	return arr


static func array_to_vec3(raw: Variant, fallback: Vector3) -> Vector3:
	if raw is Array:
		var arr: Array = raw
		if arr.size() >= 3:
			return Vector3(float(arr[0]), float(arr[1]), float(arr[2]))
	return fallback


static func color_to_array(c: Color) -> Array[float]:
	var arr: Array[float] = [c.r, c.g, c.b, c.a]
	return arr


static func array_to_color(raw: Variant, fallback: Color) -> Color:
	if raw is Array:
		var arr: Array = raw
		if arr.size() >= 4:
			return Color(float(arr[0]), float(arr[1]), float(arr[2]), float(arr[3]))
		if arr.size() == 3:
			return Color(float(arr[0]), float(arr[1]), float(arr[2]), 1.0)
	if raw is String:
		return Color.from_string(str(raw), fallback)
	return fallback


static func encode_variant(value: Variant) -> Variant:
	if value is Vector3:
		var v: Vector3 = value
		return {"__type": "vec3", "v": vec3_to_array(v)}
	if value is Color:
		var c: Color = value
		return {"__type": "color", "v": color_to_array(c)}
	if value is int or value is float or value is bool or value is String:
		return value
	return str(value)


static func decode_variant(raw: Variant) -> Variant:
	if raw is Dictionary:
		var d: Dictionary = raw
		var t: String = str(d.get("__type", ""))
		if t == "vec3":
			return array_to_vec3(d.get("v", []), Vector3.ZERO)
		if t == "color":
			return array_to_color(d.get("v", []), Color.WHITE)
	return raw


class KeyframeRecord extends RefCounted:
	var frame: int = 1
	var property_path: String = "location"
	var value: Variant = Vector3.ZERO
	var interpolation: String = "linear"

	func duplicate_record() -> KeyframeRecord:
		var copy: KeyframeRecord = KeyframeRecord.new()
		copy.frame = frame
		copy.property_path = property_path
		copy.value = value
		copy.interpolation = interpolation
		return copy

	func to_dict() -> Dictionary:
		return {
			"frame": frame,
			"property_path": property_path,
			"value": SceneDocument.encode_variant(value),
			"interpolation": interpolation,
		}

	static func from_dict(data: Dictionary) -> KeyframeRecord:
		var rec: KeyframeRecord = KeyframeRecord.new()
		rec.frame = int(data.get("frame", 1))
		rec.property_path = str(data.get("property_path", "location"))
		rec.value = SceneDocument.decode_variant(data.get("value", null))
		rec.interpolation = str(data.get("interpolation", "linear"))
		return rec


class CollectionRecord extends RefCounted:
	var collection_id: String = ""
	var name: String = "Collection"
	var parent_id: String = ""
	var color_tag: String = "#E6E6E6"
	var hide_viewport: bool = false
	var disable_viewport: bool = false
	var disable_render: bool = false
	var selectable: bool = true
	var is_expanded: bool = true

	func to_dict() -> Dictionary:
		return {
			"collection_id": collection_id,
			"name": name,
			"parent_id": parent_id,
			"color_tag": color_tag,
			"hide_viewport": hide_viewport,
			"disable_viewport": disable_viewport,
			"disable_render": disable_render,
			"selectable": selectable,
			"is_expanded": is_expanded,
		}

	static func from_dict(data: Dictionary) -> CollectionRecord:
		var rec: CollectionRecord = CollectionRecord.new()
		rec.collection_id = str(data.get("collection_id", ""))
		rec.name = str(data.get("name", "Collection"))
		rec.parent_id = str(data.get("parent_id", ""))
		rec.color_tag = str(data.get("color_tag", "#E6E6E6"))
		rec.hide_viewport = bool(data.get("hide_viewport", false))
		rec.disable_viewport = bool(data.get("disable_viewport", false))
		rec.disable_render = bool(data.get("disable_render", false))
		rec.selectable = bool(data.get("selectable", true))
		rec.is_expanded = bool(data.get("is_expanded", true))
		return rec


class ModifierRecord extends RefCounted:
	var modifier_id: String = ""
	var modifier_type: String = "subsurf"
	var name: String = "Subdivision"
	var enabled: bool = true
	var params: Dictionary = {}

	func duplicate_record() -> ModifierRecord:
		var copy: ModifierRecord = ModifierRecord.new()
		copy.modifier_id = modifier_id
		copy.modifier_type = modifier_type
		copy.name = name
		copy.enabled = enabled
		copy.params = params.duplicate(true)
		return copy

	func to_dict() -> Dictionary:
		return {
			"modifier_id": modifier_id,
			"modifier_type": modifier_type,
			"name": name,
			"enabled": enabled,
			"params": params.duplicate(true),
		}

	static func from_dict(data: Dictionary) -> ModifierRecord:
		var rec: ModifierRecord = ModifierRecord.new()
		rec.modifier_id = str(data.get("modifier_id", ""))
		rec.modifier_type = str(data.get("modifier_type", "subsurf"))
		rec.name = str(data.get("name", "Subdivision"))
		rec.enabled = bool(data.get("enabled", true))
		var raw_params: Variant = data.get("params", {})
		if raw_params is Dictionary:
			var d: Dictionary = raw_params
			rec.params = d.duplicate(true)
		return rec


class ConstraintRecord extends RefCounted:
	var constraint_id: String = ""
	var constraint_type: String = "track_to"
	var name: String = "Track To"
	var target_id: String = ""
	var influence: float = 1.0
	var enabled: bool = true

	func duplicate_record() -> ConstraintRecord:
		var copy: ConstraintRecord = ConstraintRecord.new()
		copy.constraint_id = constraint_id
		copy.constraint_type = constraint_type
		copy.name = name
		copy.target_id = target_id
		copy.influence = influence
		copy.enabled = enabled
		return copy

	func to_dict() -> Dictionary:
		return {
			"constraint_id": constraint_id,
			"constraint_type": constraint_type,
			"name": name,
			"target_id": target_id,
			"influence": influence,
			"enabled": enabled,
		}

	static func from_dict(data: Dictionary) -> ConstraintRecord:
		var rec: ConstraintRecord = ConstraintRecord.new()
		rec.constraint_id = str(data.get("constraint_id", ""))
		rec.constraint_type = str(data.get("constraint_type", "track_to"))
		rec.name = str(data.get("name", "Track To"))
		rec.target_id = str(data.get("target_id", ""))
		rec.influence = clampf(float(data.get("influence", 1.0)), 0.0, 1.0)
		rec.enabled = bool(data.get("enabled", true))
		return rec


class PhysicsRecord extends RefCounted:
	var physics_type: String = "none"
	var enabled: bool = false
	var mass: float = 1.0
	var friction: float = 0.5
	var bounciness: float = 0.0
	var params: Dictionary = {}

	func duplicate_record() -> PhysicsRecord:
		var copy: PhysicsRecord = PhysicsRecord.new()
		copy.physics_type = physics_type
		copy.enabled = enabled
		copy.mass = mass
		copy.friction = friction
		copy.bounciness = bounciness
		copy.params = params.duplicate(true)
		return copy

	func to_dict() -> Dictionary:
		return {
			"physics_type": physics_type,
			"enabled": enabled,
			"mass": mass,
			"friction": friction,
			"bounciness": bounciness,
			"params": params.duplicate(true),
		}

	static func from_dict(data: Dictionary) -> PhysicsRecord:
		var rec: PhysicsRecord = PhysicsRecord.new()
		rec.physics_type = str(data.get("physics_type", "none"))
		rec.enabled = bool(data.get("enabled", false))
		rec.mass = maxf(0.01, float(data.get("mass", 1.0)))
		rec.friction = clampf(float(data.get("friction", 0.5)), 0.0, 1.0)
		rec.bounciness = clampf(float(data.get("bounciness", 0.0)), 0.0, 1.0)
		var raw_params: Variant = data.get("params", {})
		if raw_params is Dictionary:
			var d: Dictionary = raw_params
			rec.params = d.duplicate(true)
		return rec


class MaterialRecord extends RefCounted:
	var material_name: String = "Material"
	var base_color: Color = Color(0.8, 0.8, 0.8, 1.0)
	var metallic: float = 0.0
	var roughness: float = 0.5
	var emission_color: Color = Color(0.0, 0.0, 0.0, 1.0)
	var emission_strength: float = 0.0
	var shade_smooth: bool = false

	func duplicate_record() -> MaterialRecord:
		var copy: MaterialRecord = MaterialRecord.new()
		copy.material_name = material_name
		copy.base_color = base_color
		copy.metallic = metallic
		copy.roughness = roughness
		copy.emission_color = emission_color
		copy.emission_strength = emission_strength
		copy.shade_smooth = shade_smooth
		return copy

	func to_dict() -> Dictionary:
		return {
			"material_name": material_name,
			"base_color": SceneDocument.color_to_array(base_color),
			"metallic": metallic,
			"roughness": roughness,
			"emission_color": SceneDocument.color_to_array(emission_color),
			"emission_strength": emission_strength,
			"shade_smooth": shade_smooth,
		}

	static func from_dict(data: Dictionary) -> MaterialRecord:
		var rec: MaterialRecord = MaterialRecord.new()
		rec.material_name = str(data.get("material_name", "Material"))
		rec.base_color = SceneDocument.array_to_color(data.get("base_color", []), Color(0.8, 0.8, 0.8, 1.0))
		rec.metallic = clampf(float(data.get("metallic", 0.0)), 0.0, 1.0)
		rec.roughness = clampf(float(data.get("roughness", 0.5)), 0.0, 1.0)
		rec.emission_color = SceneDocument.array_to_color(data.get("emission_color", []), Color.BLACK)
		rec.emission_strength = maxf(0.0, float(data.get("emission_strength", 0.0)))
		rec.shade_smooth = bool(data.get("shade_smooth", false))
		return rec


class SceneObjectRecord extends RefCounted:
	var object_id: String = ""
	var name: String = "Object"
	var object_type: String = "cube"
	var collection_id: String = "col_scene"
	var parent_id: String = ""
	var node_path: NodePath = NodePath("")
	var location: Vector3 = Vector3.ZERO
	var rotation_deg: Vector3 = Vector3.ZERO
	var scale: Vector3 = Vector3.ONE
	var dimensions: Vector3 = Vector3(2.0, 2.0, 2.0)
	var hide_viewport: bool = false
	var disable_viewport: bool = false
	var disable_render: bool = false
	var selectable: bool = true
	var generate_uvs: bool = true
	var primitive_size: float = 2.0
	var align_mode: int = 0
	var material: MaterialRecord = MaterialRecord.new()
	var modifiers: Array[ModifierRecord] = []
	var constraints: Array[ConstraintRecord] = []
	var physics: PhysicsRecord = PhysicsRecord.new()
	var keyframes: Array[KeyframeRecord] = []

	func is_mesh_object() -> bool:
		return object_type in ["cube", "plane", "uv_sphere", "cylinder"]

	func get_vertex_face_estimate() -> Vector2i:
		match object_type:
			"cube":
				return Vector2i(8, 6)
			"plane":
				return Vector2i(4, 1)
			"uv_sphere":
				return Vector2i(482, 512)
			"cylinder":
				return Vector2i(64, 34)
			_:
				return Vector2i(0, 0)

	func set_keyframe(frame: int, prop_path: String, val: Variant, interp: String = "linear") -> KeyframeRecord:
		for kf: KeyframeRecord in keyframes:
			if kf.frame == frame and kf.property_path == prop_path:
				kf.value = val
				kf.interpolation = interp
				return kf
		var rec: KeyframeRecord = KeyframeRecord.new()
		rec.frame = frame
		rec.property_path = prop_path
		rec.value = val
		rec.interpolation = interp
		keyframes.append(rec)
		keyframes.sort_custom(func(a: KeyframeRecord, b: KeyframeRecord) -> bool:
			if a.frame == b.frame:
				return a.property_path < b.property_path
			return a.frame < b.frame
		)
		return rec

	func remove_keyframe(frame: int, prop_path: String = "") -> bool:
		var removed: bool = false
		for i: int in range(keyframes.size() - 1, -1, -1):
			var kf: KeyframeRecord = keyframes[i]
			if kf.frame == frame and (prop_path.is_empty() or kf.property_path == prop_path):
				keyframes.remove_at(i)
				removed = true
		return removed

	func get_keyframe_frames() -> Array[int]:
		var result: Array[int] = []
		for kf: KeyframeRecord in keyframes:
			if not result.has(kf.frame):
				result.append(kf.frame)
		result.sort()
		return result

	func evaluate_vector3_track(prop_path: String, frame: int, fallback: Vector3) -> Vector3:
		var track: Array[KeyframeRecord] = []
		for kf: KeyframeRecord in keyframes:
			if kf.property_path == prop_path and kf.value is Vector3:
				track.append(kf)
		if track.is_empty():
			return fallback
		track.sort_custom(func(a: KeyframeRecord, b: KeyframeRecord) -> bool:
			return a.frame < b.frame
		)
		if frame <= track[0].frame:
			return track[0].value as Vector3
		var last_idx: int = track.size() - 1
		if frame >= track[last_idx].frame:
			return track[last_idx].value as Vector3
		for i: int in range(last_idx):
			var k0: KeyframeRecord = track[i]
			var k1: KeyframeRecord = track[i + 1]
			if frame >= k0.frame and frame <= k1.frame:
				var span: float = float(k1.frame - k0.frame)
				if span <= 0.0:
					return k0.value as Vector3
				var t: float = float(frame - k0.frame) / span
				if k0.interpolation == "constant":
					return k0.value as Vector3
				return (k0.value as Vector3).lerp(k1.value as Vector3, t)
		return fallback

	func evaluate_transform_at_frame(frame: int) -> Dictionary:
		return {
			"location": evaluate_vector3_track("location", frame, location),
			"rotation_deg": evaluate_vector3_track("rotation_deg", frame, rotation_deg),
			"scale": evaluate_vector3_track("scale", frame, scale),
		}

	func duplicate_record(new_id: String, new_name: String) -> SceneObjectRecord:
		var copy: SceneObjectRecord = SceneObjectRecord.new()
		copy.object_id = new_id
		copy.name = new_name
		copy.object_type = object_type
		copy.collection_id = collection_id
		copy.parent_id = parent_id
		copy.node_path = NodePath("")
		copy.location = location
		copy.rotation_deg = rotation_deg
		copy.scale = scale
		copy.dimensions = dimensions
		copy.hide_viewport = hide_viewport
		copy.disable_viewport = disable_viewport
		copy.disable_render = disable_render
		copy.selectable = selectable
		copy.generate_uvs = generate_uvs
		copy.primitive_size = primitive_size
		copy.align_mode = align_mode
		copy.material = material.duplicate_record()
		copy.physics = physics.duplicate_record()
		for m: ModifierRecord in modifiers:
			copy.modifiers.append(m.duplicate_record())
		for c: ConstraintRecord in constraints:
			copy.constraints.append(c.duplicate_record())
		for kf: KeyframeRecord in keyframes:
			copy.keyframes.append(kf.duplicate_record())
		return copy

	func to_dict() -> Dictionary:
		var mod_list: Array[Dictionary] = []
		for m: ModifierRecord in modifiers:
			mod_list.append(m.to_dict())
		var cns_list: Array[Dictionary] = []
		for c: ConstraintRecord in constraints:
			cns_list.append(c.to_dict())
		var kf_list: Array[Dictionary] = []
		for kf: KeyframeRecord in keyframes:
			kf_list.append(kf.to_dict())
		return {
			"object_id": object_id,
			"name": name,
			"object_type": object_type,
			"collection_id": collection_id,
			"parent_id": parent_id,
			"node_path": String(node_path),
			"location": SceneDocument.vec3_to_array(location),
			"rotation_deg": SceneDocument.vec3_to_array(rotation_deg),
			"scale": SceneDocument.vec3_to_array(scale),
			"dimensions": SceneDocument.vec3_to_array(dimensions),
			"hide_viewport": hide_viewport,
			"disable_viewport": disable_viewport,
			"disable_render": disable_render,
			"selectable": selectable,
			"generate_uvs": generate_uvs,
			"primitive_size": primitive_size,
			"align_mode": align_mode,
			"material": material.to_dict(),
			"modifiers": mod_list,
			"constraints": cns_list,
			"physics": physics.to_dict(),
			"keyframes": kf_list,
		}

	static func from_dict(data: Dictionary) -> SceneObjectRecord:
		var rec: SceneObjectRecord = SceneObjectRecord.new()
		rec.object_id = str(data.get("object_id", ""))
		rec.name = str(data.get("name", "Object"))
		rec.object_type = str(data.get("object_type", "cube"))
		rec.collection_id = str(data.get("collection_id", "col_scene"))
		rec.parent_id = str(data.get("parent_id", ""))
		rec.node_path = NodePath(str(data.get("node_path", "")))
		rec.location = SceneDocument.array_to_vec3(data.get("location", []), Vector3.ZERO)
		rec.rotation_deg = SceneDocument.array_to_vec3(data.get("rotation_deg", []), Vector3.ZERO)
		rec.scale = SceneDocument.array_to_vec3(data.get("scale", []), Vector3.ONE)
		rec.dimensions = SceneDocument.array_to_vec3(data.get("dimensions", []), Vector3(2.0, 2.0, 2.0))
		rec.hide_viewport = bool(data.get("hide_viewport", false))
		rec.disable_viewport = bool(data.get("disable_viewport", false))
		rec.disable_render = bool(data.get("disable_render", false))
		rec.selectable = bool(data.get("selectable", true))
		rec.generate_uvs = bool(data.get("generate_uvs", true))
		rec.primitive_size = maxf(0.01, float(data.get("primitive_size", 2.0)))
		rec.align_mode = int(data.get("align_mode", 0))
		var raw_mat: Variant = data.get("material", {})
		if raw_mat is Dictionary:
			rec.material = MaterialRecord.from_dict(raw_mat as Dictionary)
		var raw_phys: Variant = data.get("physics", {})
		if raw_phys is Dictionary:
			rec.physics = PhysicsRecord.from_dict(raw_phys as Dictionary)
		var raw_mods: Variant = data.get("modifiers", [])
		if raw_mods is Array:
			for item: Variant in raw_mods as Array:
				if item is Dictionary:
					rec.modifiers.append(ModifierRecord.from_dict(item as Dictionary))
		var raw_cns: Variant = data.get("constraints", [])
		if raw_cns is Array:
			for item: Variant in raw_cns as Array:
				if item is Dictionary:
					rec.constraints.append(ConstraintRecord.from_dict(item as Dictionary))
		var raw_kfs: Variant = data.get("keyframes", [])
		if raw_kfs is Array:
			for item: Variant in raw_kfs as Array:
				if item is Dictionary:
					rec.keyframes.append(KeyframeRecord.from_dict(item as Dictionary))
		return rec


var file_path: String = ""
var title: String = "Untitled"
var template_type: String = "General"
var scene_name: String = "Scene"
var view_layer_name: String = "ViewLayer"
var scene_names: Array[String] = ["Scene"]
var view_layer_names: Array[String] = ["ViewLayer"]
var is_dirty: bool = false
var world_background_color: Color = Color(0.051, 0.051, 0.051, 1.0)
var world_background_strength: float = 1.0
var start_frame: int = 1
var end_frame: int = 250
var fps: int = 24
var render_resolution: Vector2i = Vector2i(1920, 1080)
var collections: Dictionary = {}
var objects: Dictionary = {}
var _id_counter: int = 1


func init_default_scene(template: String = "General") -> void:
	file_path = ""
	title = "Untitled"
	template_type = template
	scene_name = "Scene"
	view_layer_name = "ViewLayer"
	scene_names = ["Scene"]
	view_layer_names = ["ViewLayer"]
	world_background_color = Color(0.051, 0.051, 0.051, 1.0)
	world_background_strength = 1.0
	start_frame = 1
	end_frame = 250
	fps = 24
	render_resolution = Vector2i(1920, 1080)
	collections.clear()
	objects.clear()
	_id_counter = 1

	var root_col: CollectionRecord = CollectionRecord.new()
	root_col.collection_id = "col_scene"
	root_col.name = "Collection"
	collections[root_col.collection_id] = root_col

	var cam_obj: SceneObjectRecord = SceneObjectRecord.new()
	cam_obj.object_id = "obj_camera"
	cam_obj.name = "Camera"
	cam_obj.object_type = "camera"
	cam_obj.collection_id = root_col.collection_id
	cam_obj.node_path = NodePath("Camera")
	cam_obj.location = Vector3(7.35, 4.95, 6.92)
	cam_obj.rotation_deg = Vector3(-26.0, 46.5, 0.0)
	cam_obj.dimensions = Vector3(0.5, 0.5, 0.5)
	objects[cam_obj.object_id] = cam_obj

	var sun_obj: SceneObjectRecord = SceneObjectRecord.new()
	sun_obj.object_id = "obj_sun"
	sun_obj.name = "Light"
	sun_obj.object_type = "light"
	sun_obj.collection_id = root_col.collection_id
	sun_obj.node_path = NodePath("Sun")
	sun_obj.location = Vector3(4.0, 5.0, 3.0)
	sun_obj.rotation_deg = Vector3(-45.0, 35.0, 0.0)
	sun_obj.dimensions = Vector3(0.5, 0.5, 0.5)
	objects[sun_obj.object_id] = sun_obj

	var primary_obj: SceneObjectRecord = SceneObjectRecord.new()
	primary_obj.collection_id = root_col.collection_id
	primary_obj.material.base_color = Color(0.8, 0.8, 0.8, 1.0)
	primary_obj.material.roughness = 0.5

	match template:
		"Sculpting":
			primary_obj.object_id = "obj_sphere"
			primary_obj.name = "UV Sphere"
			primary_obj.object_type = "uv_sphere"
			primary_obj.node_path = NodePath("")
			primary_obj.material.shade_smooth = true
			primary_obj.dimensions = Vector3(2.0, 2.0, 2.0)
		"TwoDAnimation":
			primary_obj.object_id = "obj_plane"
			primary_obj.name = "Canvas"
			primary_obj.object_type = "plane"
			primary_obj.node_path = NodePath("")
			primary_obj.rotation_deg = Vector3(90.0, 0.0, 0.0)
			primary_obj.dimensions = Vector3(4.0, 0.0, 4.0)
			primary_obj.primitive_size = 4.0
		"VFX":
			primary_obj.object_id = "obj_cube"
			primary_obj.name = "Cube"
			primary_obj.object_type = "cube"
			primary_obj.node_path = NodePath("Cube")
			var catcher: SceneObjectRecord = SceneObjectRecord.new()
			catcher.object_id = "obj_catcher"
			catcher.name = "ShadowCatcher"
			catcher.object_type = "plane"
			catcher.collection_id = root_col.collection_id
			catcher.location = Vector3(0.0, -1.0, 0.0)
			catcher.dimensions = Vector3(8.0, 0.0, 8.0)
			catcher.primitive_size = 8.0
			objects[catcher.object_id] = catcher
		_:
			primary_obj.object_id = "obj_cube"
			primary_obj.name = "Cube"
			primary_obj.object_type = "cube"
			primary_obj.node_path = NodePath("Cube")
			primary_obj.dimensions = Vector3(2.0, 2.0, 2.0)

	objects[primary_obj.object_id] = primary_obj
	is_dirty = false


func generate_id(prefix: String) -> String:
	var candidate: String = "%s_%d" % [prefix, _id_counter]
	_id_counter += 1
	while objects.has(candidate) or collections.has(candidate):
		candidate = "%s_%d" % [prefix, _id_counter]
		_id_counter += 1
	return candidate


func add_collection(col_name: String, parent_id: String = "") -> CollectionRecord:
	var col: CollectionRecord = CollectionRecord.new()
	col.collection_id = generate_id("col")
	col.name = col_name.strip_edges() if not col_name.strip_edges().is_empty() else "Collection"
	col.parent_id = parent_id
	collections[col.collection_id] = col
	is_dirty = true
	return col


func add_object(record: SceneObjectRecord) -> void:
	if record.object_id.is_empty():
		record.object_id = generate_id("obj")
	if not collections.has(record.collection_id):
		if collections.has("col_scene"):
			record.collection_id = "col_scene"
		elif not collections.is_empty():
			var first_key: Variant = collections.keys()[0]
			record.collection_id = str(first_key)
	objects[record.object_id] = record
	is_dirty = true


func remove_object(object_id: String) -> SceneObjectRecord:
	if not objects.has(object_id):
		return null
	var removed: SceneObjectRecord = objects[object_id] as SceneObjectRecord
	objects.erase(object_id)
	is_dirty = true
	return removed


func get_object(object_id: String) -> SceneObjectRecord:
	if object_id.is_empty() or not objects.has(object_id):
		return null
	return objects[object_id] as SceneObjectRecord


func get_object_by_name(obj_name: String) -> SceneObjectRecord:
	for raw_obj: Variant in objects.values():
		var rec: SceneObjectRecord = raw_obj as SceneObjectRecord
		if rec != null and rec.name == obj_name:
			return rec
	return null


func get_objects_in_collection(collection_id: String) -> Array[SceneObjectRecord]:
	var result: Array[SceneObjectRecord] = []
	for raw_obj: Variant in objects.values():
		var rec: SceneObjectRecord = raw_obj as SceneObjectRecord
		if rec != null and rec.collection_id == collection_id:
			result.append(rec)
	return result


func get_all_objects() -> Array[SceneObjectRecord]:
	var result: Array[SceneObjectRecord] = []
	for raw_obj: Variant in objects.values():
		var rec: SceneObjectRecord = raw_obj as SceneObjectRecord
		if rec != null:
			result.append(rec)
	return result


func get_all_collections() -> Array[CollectionRecord]:
	var result: Array[CollectionRecord] = []
	for raw_col: Variant in collections.values():
		var rec: CollectionRecord = raw_col as CollectionRecord
		if rec != null:
			result.append(rec)
	return result


func has_unique_name(candidate: String, exclude_id: String = "") -> bool:
	for raw_obj: Variant in objects.values():
		var rec: SceneObjectRecord = raw_obj as SceneObjectRecord
		if rec != null and rec.object_id != exclude_id and rec.name == candidate:
			return false
	return true


func make_unique_name(base_name: String) -> String:
	var clean: String = base_name.strip_edges()
	if clean.is_empty():
		clean = "Object"
	if has_unique_name(clean):
		return clean
	var idx: int = 1
	while idx < 9999:
		var candidate: String = "%s.%03d" % [clean, idx]
		if has_unique_name(candidate):
			return candidate
		idx += 1
	return "%s_%d" % [clean, Time.get_ticks_usec()]


func get_all_keyframe_frames() -> Array[int]:
	var frames: Array[int] = []
	for raw_obj: Variant in objects.values():
		var rec: SceneObjectRecord = raw_obj as SceneObjectRecord
		if rec == null:
			continue
		for kf: KeyframeRecord in rec.keyframes:
			if not frames.has(kf.frame):
				frames.append(kf.frame)
	frames.sort()
	return frames


func get_total_stats() -> Dictionary:
	var object_count: int = objects.size()
	var mesh_count: int = 0
	var vertex_count: int = 0
	var face_count: int = 0
	for raw_obj: Variant in objects.values():
		var rec: SceneObjectRecord = raw_obj as SceneObjectRecord
		if rec == null or rec.hide_viewport:
			continue
		if rec.is_mesh_object():
			mesh_count += 1
			var est: Vector2i = rec.get_vertex_face_estimate()
			vertex_count += est.x
			face_count += est.y
	return {
		"objects": object_count,
		"meshes": mesh_count,
		"vertices": vertex_count,
		"faces": face_count,
		"triangles": face_count * 2,
	}


func mark_dirty(dirty: bool = true) -> void:
	is_dirty = dirty


func to_dict() -> Dictionary:
	var col_list: Array[Dictionary] = []
	for col: CollectionRecord in get_all_collections():
		col_list.append(col.to_dict())
	var obj_list: Array[Dictionary] = []
	for obj: SceneObjectRecord in get_all_objects():
		obj_list.append(obj.to_dict())
	return {
		"format_version": FORMAT_VERSION,
		"title": title,
		"template_type": template_type,
		"scene_name": scene_name,
		"view_layer_name": view_layer_name,
		"scene_names": scene_names.duplicate(),
		"view_layer_names": view_layer_names.duplicate(),
		"world_background_color": SceneDocument.color_to_array(world_background_color),
		"world_background_strength": world_background_strength,
		"start_frame": start_frame,
		"end_frame": end_frame,
		"fps": fps,
		"render_resolution": [render_resolution.x, render_resolution.y],
		"id_counter": _id_counter,
		"collections": col_list,
		"objects": obj_list,
	}


static func from_dict(data: Dictionary) -> SceneDocument:
	var doc: SceneDocument = SceneDocument.new()
	doc.title = str(data.get("title", "Untitled"))
	doc.template_type = str(data.get("template_type", "General"))
	doc.scene_name = str(data.get("scene_name", "Scene"))
	doc.view_layer_name = str(data.get("view_layer_name", "ViewLayer"))
	doc.scene_names.clear()
	var raw_scenes: Variant = data.get("scene_names", ["Scene"])
	if raw_scenes is Array:
		for s: Variant in raw_scenes as Array:
			doc.scene_names.append(str(s))
	if doc.scene_names.is_empty():
		doc.scene_names.append("Scene")
	doc.view_layer_names.clear()
	var raw_layers: Variant = data.get("view_layer_names", ["ViewLayer"])
	if raw_layers is Array:
		for l: Variant in raw_layers as Array:
			doc.view_layer_names.append(str(l))
	if doc.view_layer_names.is_empty():
		doc.view_layer_names.append("ViewLayer")
	doc.world_background_color = SceneDocument.array_to_color(
		data.get("world_background_color", []),
		Color(0.051, 0.051, 0.051, 1.0)
	)
	doc.world_background_strength = maxf(0.0, float(data.get("world_background_strength", 1.0)))
	doc.start_frame = int(data.get("start_frame", 1))
	doc.end_frame = maxi(doc.start_frame + 1, int(data.get("end_frame", 250)))
	doc.fps = maxi(1, int(data.get("fps", 24)))
	var raw_res: Variant = data.get("render_resolution", [1920, 1080])
	if raw_res is Array and (raw_res as Array).size() >= 2:
		var res_arr: Array = raw_res
		doc.render_resolution = Vector2i(maxi(64, int(res_arr[0])), maxi(64, int(res_arr[1])))
	doc._id_counter = maxi(1, int(data.get("id_counter", 1)))
	var raw_cols: Variant = data.get("collections", [])
	if raw_cols is Array:
		for item: Variant in raw_cols as Array:
			if item is Dictionary:
				var col: CollectionRecord = CollectionRecord.from_dict(item as Dictionary)
				doc.collections[col.collection_id] = col
	if doc.collections.is_empty():
		doc.add_collection("Collection")
	var raw_objs: Variant = data.get("objects", [])
	if raw_objs is Array:
		for item: Variant in raw_objs as Array:
			if item is Dictionary:
				var obj: SceneObjectRecord = SceneObjectRecord.from_dict(item as Dictionary)
				doc.objects[obj.object_id] = obj
	doc.is_dirty = false
	return doc


func save_to_file(path: String) -> Error:
	var tmp_path: String = path + ".tmp"
	var json_text: String = JSON.stringify(to_dict(), "\t")
	var file: FileAccess = FileAccess.open(tmp_path, FileAccess.WRITE)
	if file == null:
		return FileAccess.get_open_error()
	file.store_string(json_text)
	file.flush()
	var write_err: Error = file.get_error()
	file = null
	if write_err != OK:
		return write_err
	var target_global: String = ProjectSettings.globalize_path(path)
	var tmp_global: String = ProjectSettings.globalize_path(tmp_path)
	if FileAccess.file_exists(path):
		var bak_global: String = target_global + ".bak"
		var copy_err: Error = DirAccess.copy_absolute(target_global, bak_global)
		if copy_err != OK:
			return copy_err
		var rm_err: Error = DirAccess.remove_absolute(target_global)
		if rm_err != OK:
			return rm_err
	var rename_err: Error = DirAccess.rename_absolute(tmp_global, target_global)
	if rename_err != OK:
		return rename_err
	file_path = path
	title = path.get_file().get_basename()
	is_dirty = false
	return OK


static func load_from_file(path: String) -> SceneDocument:
	if not FileAccess.file_exists(path):
		return null
	var file: FileAccess = FileAccess.open(path, FileAccess.READ)
	if file == null:
		return null
	var text: String = file.get_as_text()
	file = null
	var parser: JSON = JSON.new()
	if parser.parse(text) != OK:
		return null
	if not (parser.data is Dictionary):
		return null
	var doc: SceneDocument = SceneDocument.from_dict(parser.data as Dictionary)
	doc.file_path = path
	doc.title = path.get_file().get_basename()
	doc.is_dirty = false
	return doc
```

<!-- END_OF_PART: bundle_04.md | PART: 4/9 | ENTRIES: 2 | NEXT: bundle_05.md -->
