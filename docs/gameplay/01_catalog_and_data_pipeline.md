# Gameplay 01: Static Data Catalog & Validator (`CatalogSubsystem`)

**Document ID:** `GDD-01`  
**Module Paths:** `res://source/gameplay/catalog/catalog_subsystem.gd`, `catalog_validator.gd`  
**Dependencies:** `STD-01`, `STD-02`, `ENG-01`

---

## 1. Kiến Trúc Kho Dữ Liệu Tĩnh `O(1)` (`res://data/schemas/`)

* Toàn bộ thông số cân bằng được tách khỏi mã nguồn thành 7 bảng JSON tĩnh:
  * `items.json`, `skills.json`, `species.json`, `actors.json`, `mounts.json`, `companions.json`, `status_effects.json`.
* `CatalogSubsystem` nạp toàn bộ bảng vào RAM duy nhất 1 lần lúc Boot (`Pha 4`), chuyển mọi khóa sang `StringName` (`&"id"`) để tra cứu trong `O(1)` và không bao giờ đọc lại JSON trong lúc chiến đấu.
* Trong bản Debug/CI, `CatalogValidator.validate_all()` kiểm tra tính toàn vẹn khóa ngoại và phát hiện vòng lặp vô hạn của `next_combo_id`.

---

## 2. Mã Nguồn Chuẩn Production

### 2.1. `res://source/gameplay/catalog/catalog_subsystem.gd`
```gdscript
# res://source/gameplay/catalog/catalog_subsystem.gd
class_name CatalogSubsystem
extends SubsystemContract

const SCHEMA_TABLES: Dictionary[StringName, String] = {
	&"items": "res://data/schemas/items.json",
	&"skills": "res://data/schemas/skills.json",
	&"species": "res://data/schemas/species.json",
	&"actors": "res://data/schemas/actors.json",
	&"mounts": "res://data/schemas/mounts.json",
	&"companions": "res://data/schemas/companions.json",
	&"status_effects": "res://data/schemas/status_effects.json"
}

var _tables: Dictionary[StringName, Dictionary] = {}

func on_subsystem_init() -> void:
	for table_name: StringName in SCHEMA_TABLES.keys():
		_load_table(table_name, SCHEMA_TABLES[table_name])

func get_table(table_name: StringName) -> Dictionary:
	return _tables.get(table_name, {})

func get_record(table_name: StringName, record_id: StringName) -> Dictionary:
	var table: Dictionary = _tables.get(table_name, {})
	return table.get(record_id, {})

func _load_table(table_name: StringName, path: String) -> void:
	var typed_map: Dictionary[StringName, Dictionary] = {}
	if FileAccess.file_exists(path):
		var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string(path))
		if parsed is Dictionary:
			for raw_key: Variant in parsed.keys():
				if parsed[raw_key] is Dictionary:
					var entry_dict: Dictionary = parsed[raw_key] as Dictionary
					typed_map[StringName(str(raw_key))] = entry_dict
	_tables[table_name] = typed_map
```

### 2.2. `res://source/gameplay/catalog/catalog_validator.gd`
```gdscript
# res://source/gameplay/catalog/catalog_validator.gd
class_name CatalogValidator
extends RefCounted

static func validate_all() -> bool:
	var catalog: CatalogSubsystem = GameEngine.get_subsystem(CatalogSubsystem) as CatalogSubsystem
	if catalog == null:
		return false
	var ok: bool = true
	var skills: Dictionary = catalog.get_table(&"skills")
	var statuses: Dictionary = catalog.get_table(&"status_effects")
	var actors: Dictionary = catalog.get_table(&"actors")
	var species_tbl: Dictionary = catalog.get_table(&"species")
	var items: Dictionary = catalog.get_table(&"items")

	for skill_id: StringName in skills.keys():
		var data: Dictionary = skills[skill_id] as Dictionary
		var status_id: StringName = StringName(str(data.get("apply_status_id", "")))
		if not status_id.is_empty() and not statuses.has(status_id):
			push_error("CatalogValidator: Skill '%s' references missing status '%s'" % [skill_id, status_id])
			ok = false
		if _has_combo_cycle(skill_id, skills):
			push_error("CatalogValidator: Circular next_combo_id detected at '%s'" % skill_id)
			ok = false

	for actor_id: StringName in actors.keys():
		var actor_data: Dictionary = actors[actor_id] as Dictionary
		var sp: StringName = StringName(str(actor_data.get("species", "")))
		if not sp.is_empty() and not species_tbl.has(sp):
			push_error("CatalogValidator: Actor '%s' references missing species '%s'" % [actor_id, sp])
			ok = false
		var loot_raw: Variant = actor_data.get("loot_table", [])
		if loot_raw is Array:
			for item_raw: Variant in (loot_raw as Array):
				var item_id: StringName = StringName(str(item_raw))
				if not items.has(item_id):
					push_error("CatalogValidator: Actor '%s' references missing loot item '%s'" % [actor_id, item_id])
					ok = false
	return ok

static func _has_combo_cycle(start_id: StringName, skills: Dictionary) -> bool:
	var visited: Dictionary[StringName, bool] = {}
	var curr: StringName = start_id
	while not curr.is_empty() and skills.has(curr):
		if visited.has(curr):
			return true
		visited[curr] = true
		var curr_data: Dictionary = skills[curr] as Dictionary
		curr = StringName(str(curr_data.get("next_combo_id", "")))
	return false
```
