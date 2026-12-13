# Engine 12: Sandboxed Shader Pack System (`ShaderPackSubsystem`)

**Document ID:** `ENG-12`  
**Module Path:** `res://source/engine/rendering/shader_pack_subsystem.gd`  
**Dependencies:** `STD-01`, `ENG-03`, `ENG-08`, `ENG-10`

---

## 1. Kiểm Duyệt & Cách Ly Gói Shader Cộng Đồng

1. **Thư Mục & Định Dạng:** Hỗ trợ nạp tệp `.zip` tại `user://shader_packs/` qua `ZIPReader`. Lưu tên gói đang kích hoạt tại `user://shader_packs/active_pack.enc` (mã hóa AES-256 + HMAC-SHA256).
2. **Whitelist 7 Slots:** `character_toon.gdshader`, `environment_terrain.gdshader`, `vegetation_wind.gdshader`, `stylized_water.gdshader`, `sky_atmosphere.gdshader`, `vfx_particles.gdshader`, `post_process.gdshader`.
3. **Bảo Mật & Tương Thích `gl_compatibility`:** Từ chối ngay lập tức gói thiếu `pack.json`, chứa tệp thực thi/script (`.gd`, `.cs`, `.pck`, `.so`, `.dll`, `.exe`, `.sh`), hoặc chứa từ khóa không chạy trên GLES3 (`compute`, `imageStore`, `shared`).

---

## 2. Mã Nguồn Chuẩn Production (`shader_pack_subsystem.gd`)

```gdscript
# res://source/engine/rendering/shader_pack_subsystem.gd
class_name ShaderPackSubsystem
extends SubsystemContract

const PACKS_DIR: String = "user://shader_packs/"
const ACTIVE_CFG_PATH: String = "user://shader_packs/active_pack.enc"
const ENC_DOMAIN: StringName = &"shader_packs"

const WHITELIST_SLOTS: Array[String] = [
	"character_toon.gdshader",
	"environment_terrain.gdshader",
	"vegetation_wind.gdshader",
	"stylized_water.gdshader",
	"sky_atmosphere.gdshader",
	"vfx_particles.gdshader",
	"post_process.gdshader"
]

const FORBIDDEN_EXTENSIONS: Array[String] = [".gd", ".cs", ".pck", ".so", ".dll", ".exe", ".sh", ".dylib"]
const FORBIDDEN_GLSL_TOKENS: Array[String] = ["shader_type compute", "imageStore", "shared "]

var _active_shaders: Dictionary[String, Shader] = {}
var _active_pack_name: String = ""

func on_subsystem_init() -> void:
	if not DirAccess.dir_exists_absolute(PACKS_DIR):
		DirAccess.make_dir_recursive_absolute(PACKS_DIR)
	_restore_saved_pack()

func scan_available_packs() -> Array[Dictionary]:
	var results: Array[Dictionary] = []
	var dir: DirAccess = DirAccess.open(PACKS_DIR)
	if dir == null:
		return results
	dir.list_dir_begin()
	var entry_name: String = dir.get_next()
	while not entry_name.is_empty():
		if not dir.current_is_dir() and entry_name.ends_with(".zip"):
			var inspect: Dictionary = _inspect_zip_pack(PACKS_DIR + entry_name)
			inspect["file_name"] = entry_name
			results.append(inspect)
		entry_name = dir.get_next()
	dir.list_dir_end()
	return results

func apply_pack(zip_file_name: String) -> bool:
	var full_path: String = PACKS_DIR + zip_file_name
	var report: Dictionary = _inspect_zip_pack(full_path)
	if not bool(report.get("valid", false)):
		return false

	var zip: ZIPReader = ZIPReader.new()
	if zip.open(full_path) != OK:
		return false

	var compiled: Dictionary[String, Shader] = {}
	for slot: String in WHITELIST_SLOTS:
		var candidate_path: String = "shaders/" + slot
		if zip.file_exists(candidate_path):
			var code: String = zip.read_file(candidate_path).get_string_from_utf8()
			if _contains_forbidden_glsl(code):
				zip.close()
				return false
			var sh: Shader = Shader.new()
			sh.code = code
			compiled[slot] = sh
	zip.close()

	_active_shaders = compiled
	_active_pack_name = zip_file_name
	_save_active_pack_name(zip_file_name)
	var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
	if sig != null:
		sig.shader_pack_changed.emit()
	return true

func clear_pack() -> void:
	_active_shaders.clear()
	_active_pack_name = ""
	_save_active_pack_name("")
	var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
	if sig != null:
		sig.shader_pack_changed.emit()

func get_override_shader(slot_name: String) -> Shader:
	return _active_shaders.get(slot_name, null)

func _inspect_zip_pack(full_path: String) -> Dictionary:
	var zip: ZIPReader = ZIPReader.new()
	if zip.open(full_path) != OK:
		return {"valid": false, "error": "Cannot open archive"}
	var files: PackedStringArray = zip.get_files()
	if not files.has("pack.json"):
		zip.close()
		return {"valid": false, "error": "Missing pack.json"}

	for fpath: String in files:
		var lower: String = fpath.to_lower()
		for bad_ext: String in FORBIDDEN_EXTENSIONS:
			if lower.ends_with(bad_ext):
				zip.close()
				return {"valid": false, "error": "Forbidden file: " + fpath}

	var meta_raw: Variant = JSON.parse_string(zip.read_file("pack.json").get_string_from_utf8())
	zip.close()
	if not (meta_raw is Dictionary):
		return {"valid": false, "error": "Invalid pack.json"}
	return {
		"valid": true,
		"name": str(meta_raw.get("name", "Unnamed Pack")),
		"author": str(meta_raw.get("author", "Unknown")),
		"version": str(meta_raw.get("version", "1.0"))
	}

func _contains_forbidden_glsl(code: String) -> bool:
	for tok: String in FORBIDDEN_GLSL_TOKENS:
		if code.find(tok) != -1:
			return true
	return false

func _save_active_pack_name(pack_name: String) -> void:
	var sec: SecuritySubsystem = GameEngine.get_subsystem(SecuritySubsystem) as SecuritySubsystem
	if sec == null:
		return
	var sealed: PackedByteArray = sec.encrypt_and_sign(pack_name.to_utf8_buffer(), ENC_DOMAIN)
	if not sealed.is_empty():
		SecuritySubsystem.write_atomic_bytes(ACTIVE_CFG_PATH, sealed)

func _restore_saved_pack() -> void:
	if not FileAccess.file_exists(ACTIVE_CFG_PATH):
		return
	var sec: SecuritySubsystem = GameEngine.get_subsystem(SecuritySubsystem) as SecuritySubsystem
	if sec == null:
		return
	var plain: PackedByteArray = sec.verify_and_decrypt(FileAccess.get_file_as_bytes(ACTIVE_CFG_PATH), ENC_DOMAIN)
	var saved_name: String = plain.get_string_from_utf8().strip_edges()
	if not saved_name.is_empty():
		if not apply_pack(saved_name):
			clear_pack()
```
