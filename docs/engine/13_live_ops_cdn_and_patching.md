# Engine 13: Fail-Safe LiveOps CDN & Signed Patch Pipeline (`LiveOpsSubsystem`)

**Document ID:** `ENG-13`  
**Module Path:** `res://source/engine/live_ops/live_ops_subsystem.gd`  
**Dependencies:** `STD-03`, `ENG-01`, `ENG-08`

---

## 1. Hạ Tầng Cập Nhật Nóng Fail-Safe & Xác Thực Toàn Vẹn

* Vận hành trên **Cloudflare Pages** (Primary) và **GitHub Pages** (Fallback) theo 3 nguyên tắc:
  1. **Fail-Safe:** Tắt cờ `hot_update_enabled`, mất mạng, timeout `4.0s`, hoặc lỗi HTTP -> bỏ qua trong `< 5ms`, không chặn game offline.
  2. **Rolling Single File:** Duy nhất 1 tệp `user://patches/active_patch.pck` tích lũy.
  3. **Kiểm Tra Toàn Vẹn Hai Lớp:** Đối chiếu `SHA-256` (`HashingContext`) và xác thực cấu hình `local_manifest` thông qua `SecuritySubsystem` trước khi gọi `ProjectSettings.load_resource_pack(ACTIVE_PCK_PATH, true)`.

---

## 2. Cấu Hình Cô Lập (`res://data/schemas/live_ops.json`)

```json
{
  "hot_update_enabled": true,
  "request_timeout_sec": 4.0,
  "client_version": 1,
  "primary_manifest_url": "https://pages.dev/version.json",
  "fallback_manifest_url": "https://github.io/version.json",
  "portal_home_url": "https://pages.dev",
  "portal_wiki_url": "https://pages.dev/wiki",
  "portal_guide_url": "https://pages.dev/guide"
}
```

---

## 3. Mã Nguồn Chuẩn Production

```gdscript
# res://source/engine/live_ops/live_ops_subsystem.gd
class_name LiveOpsSubsystem
extends SubsystemContract

signal status_changed(status_text: String)

const CONFIG_PATH: String = "res://data/schemas/live_ops.json"
const PATCH_DIR: String = "user://patches/"
const ACTIVE_PCK_PATH: String = "user://patches/active_patch.pck"
const TEMP_PCK_PATH: String = "user://patches/download.tmp"
const LOCAL_MANIFEST_PATH: String = "user://patches/manifest.enc"
const ENC_DOMAIN: StringName = &"live_ops_manifest"

var _config: Dictionary = {}

func execute_boot_patch_check() -> bool:
	_load_config()
	_verify_and_mount_local_patch()

	var enabled: bool = bool(_config.get("hot_update_enabled", false))
	var primary_url: String = str(_config.get("primary_manifest_url", "")).strip_edges()
	var fallback_url: String = str(_config.get("fallback_manifest_url", "")).strip_edges()
	if not enabled or (primary_url.is_empty() and fallback_url.is_empty()):
		return false

	status_changed.emit("Đang kiểm tra bản cập nhật dữ liệu...")
	var timeout: float = float(_config.get("request_timeout_sec", 4.0))

	var manifest: Dictionary = await _fetch_json(primary_url, timeout)
	if manifest.is_empty() and not fallback_url.is_empty():
		manifest = await _fetch_json(fallback_url, timeout)
	if manifest.is_empty():
		return false

	var min_client: int = int(manifest.get("min_client_version", 1))
	if int(_config.get("client_version", 1)) < min_client:
		return false

	var has_patch: bool = bool(manifest.get("has_active_patch", false))
	var remote_ver: int = int(manifest.get("patch_version", 0))
	var patch_url: String = str(manifest.get("patch_url", "")).strip_edges()
	var expected_sha256: String = str(manifest.get("patch_sha256", "")).strip_edges().to_lower()

	if not has_patch or patch_url.is_empty() or expected_sha256.length() != 64:
		return false
	if remote_ver <= _get_local_version() and FileAccess.file_exists(ACTIVE_PCK_PATH):
		return false

	status_changed.emit("Đang tải gói cập nhật mới...")
	var ok: bool = await _download_to_disk(patch_url, TEMP_PCK_PATH, timeout * 6.0)
	if not ok or _compute_sha256(TEMP_PCK_PATH) != expected_sha256:
		_remove_if_exists(TEMP_PCK_PATH)
		return false

	_remove_if_exists(ACTIVE_PCK_PATH)
	DirAccess.rename_absolute(TEMP_PCK_PATH, ACTIVE_PCK_PATH)
	_save_local_manifest(remote_ver, expected_sha256)
	return ProjectSettings.load_resource_pack(ACTIVE_PCK_PATH, true)

func open_portal_page(page_key: String) -> void:
	if _config.is_empty():
		_load_config()
	var target_url: String = str(_config.get(page_key, "")).strip_edges()
	if target_url.begins_with("https://"):
		OS.shell_open(target_url)

func _load_config() -> void:
	if not FileAccess.file_exists(CONFIG_PATH):
		_config = {"hot_update_enabled": false}
		return
	var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string(CONFIG_PATH))
	if parsed is Dictionary:
		_config = parsed

func _verify_and_mount_local_patch() -> void:
	if not DirAccess.dir_exists_absolute(PATCH_DIR):
		DirAccess.make_dir_recursive_absolute(PATCH_DIR)
	if not FileAccess.file_exists(ACTIVE_PCK_PATH):
		return
	var expected: String = _get_local_sha256()
	if expected.is_empty() or _compute_sha256(ACTIVE_PCK_PATH) != expected:
		_remove_if_exists(ACTIVE_PCK_PATH)
		_remove_if_exists(LOCAL_MANIFEST_PATH)
		return
	ProjectSettings.load_resource_pack(ACTIVE_PCK_PATH, true)

func _fetch_json(url: String, timeout: float) -> Dictionary:
	if not url.begins_with("https://"):
		return {}
	var http: HTTPRequest = HTTPRequest.new()
	http.timeout = timeout
	add_child(http)
	if http.request(url) != OK:
		http.queue_free()
		return {}
	var res: Array = await http.request_completed
	http.queue_free()
	if res.size() < 4:
		return {}
	var body: PackedByteArray = res[3] as PackedByteArray
	if int(res[0]) != HTTPRequest.RESULT_SUCCESS or int(res[1]) != 200 or body.is_empty():
		return {}
	var parsed: Variant = JSON.parse_string(body.get_string_from_utf8())
	return parsed if parsed is Dictionary else {}

func _download_to_disk(url: String, dest: String, timeout: float) -> bool:
	if not url.begins_with("https://"):
		return false
	var http: HTTPRequest = HTTPRequest.new()
	http.timeout = timeout
	http.download_file = dest
	add_child(http)
	if http.request(url) != OK:
		http.queue_free()
		return false
	var res: Array = await http.request_completed
	http.queue_free()
	return res.size() >= 2 and int(res[0]) == HTTPRequest.RESULT_SUCCESS and int(res[1]) == 200 and FileAccess.file_exists(dest)

func _compute_sha256(path: String) -> String:
	var file: FileAccess = FileAccess.open(path, FileAccess.READ)
	if file == null:
		return ""
	var ctx: HashingContext = HashingContext.new()
	ctx.start(HashingContext.HASH_SHA256)
	while file.get_position() < file.get_length():
		ctx.update(file.get_buffer(65536))
	file.close()
	return ctx.finish().hex_encode().to_lower()

func _read_local_manifest() -> Dictionary:
	if not FileAccess.file_exists(LOCAL_MANIFEST_PATH):
		return {}
	var sec: SecuritySubsystem = GameEngine.get_subsystem(SecuritySubsystem) as SecuritySubsystem
	if sec == null:
		return {}
	var plain: PackedByteArray = sec.verify_and_decrypt(FileAccess.get_file_as_bytes(LOCAL_MANIFEST_PATH), ENC_DOMAIN)
	if plain.is_empty():
		return {}
	var parsed: Variant = JSON.parse_string(plain.get_string_from_utf8())
	return parsed if parsed is Dictionary else {}

func _get_local_version() -> int:
	return int(_read_local_manifest().get("patch_version", 0))

func _get_local_sha256() -> String:
	return str(_read_local_manifest().get("patch_sha256", "")).to_lower()

func _save_local_manifest(ver: int, sha: String) -> void:
	var sec: SecuritySubsystem = GameEngine.get_subsystem(SecuritySubsystem) as SecuritySubsystem
	if sec == null:
		return
	var payload: PackedByteArray = JSON.stringify({"patch_version": ver, "patch_sha256": sha}).to_utf8_buffer()
	var sealed: PackedByteArray = sec.encrypt_and_sign(payload, ENC_DOMAIN)
	if not sealed.is_empty():
		SecuritySubsystem.write_atomic_bytes(LOCAL_MANIFEST_PATH, sealed)

func _remove_if_exists(path: String) -> void:
	if FileAccess.file_exists(path):
		DirAccess.remove_absolute(path)
```
