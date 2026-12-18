
`tools/p1_project.gd`
```gdscript
@tool
class_name AoiverseP1Project
extends EditorScript

const DIRECTORIES: Array[String] = [
	"source_artwork",
	"documentation",
	"builds",
	"configuration/rendering",
	"configuration/physics",
	"configuration/input",
	"configuration/telemetry",
	"data/schemas",
	"data/registries",
	"data/balance",
	"data/catalog/dialogues",
	"data/world",
	"data/localization",
	"assets/shaders/includes",
	"assets/actors/humanoid_animations",
	"assets/actors/hero",
	"assets/actors/wolf",
	"assets/actors/elder_npc",
	"assets/environment/pine_tree",
	"assets/environment/rock_cliff",
	"assets/visual_effects/combat",
	"assets/visual_effects/weather",
	"assets/audio/background_music",
	"assets/audio/sound_effects",
	"assets/user_interface/icons",
	"assets/user_interface/fonts",
	"foundation/interfaces",
	"foundation/patterns",
	"foundation/services",
	"foundation/integrations",
	"foundation/utilities",
	"domain/kernel/interfaces",
	"domain/kernel/definitions",
	"domain/kernel/events",
	"domain/kernel/value_objects",
	"domain/systems/attributes",
	"domain/systems/locomotion",
	"domain/systems/combat",
	"domain/systems/navigation",
	"domain/systems/world",
	"domain/systems/player/states",
	"domain/systems/camera/modes",
	"domain/systems/artificial_intelligence/states",
	"domain/systems/cultivation",
	"domain/systems/inventory",
	"domain/systems/quest",
	"domain/systems/dialogue",
	"domain/systems/cinematics",
	"domain/systems/audio",
	"domain/systems/visual_effects",
	"application/session",
	"application/persistence",
	"application/live_operations",
	"application/coordinators",
	"application/view_models",
	"bootstrap",
	"user_interface/theme/styles",
	"user_interface/widgets",
	"user_interface/screens/main_menu",
	"user_interface/screens/settings",
	"user_interface/screens/loading",
	"user_interface/screens/pause",
	"user_interface/heads_up_display",
	"user_interface/panels/inventory",
	"user_interface/panels/cultivation",
	"user_interface/panels/quest",
	"user_interface/panels/dialogue",
	"tools/developer_overlay",
	"tools/data_validator",
	"tests/foundation",
	"tests/data",
	"tests/persistence",
	"tests/combat",
	"tests/integration",
	"tests/benchmarks",
]

func _run() -> void:
	var err: Error = execute("res://")
	if err != OK:
		push_error("P1 build failed: %s" % error_string(err))
		return
	_rescan_editor()
	print("[AOIVERSE] P1 Project Production-Ready completed.")

static func execute(p_root: String = "res://") -> Error:
	for dir_rel: String in DIRECTORIES:
		var abs_dir: String = _resolve_abs(p_root, dir_rel)
		var mk_err: Error = DirAccess.make_dir_recursive_absolute(abs_dir)
		if mk_err != OK and mk_err != ERR_ALREADY_EXISTS:
			return mk_err

	var files: Dictionary[String, String] = {
		"source_artwork/.gdignore": "",
		"documentation/.gdignore": "",
		"builds/.gdignore": "",
		".gitattributes": _src_gitattributes(),
		".gitignore": _src_gitignore(),
		"AGENTS.md": _src_agents(),
		"project.godot": _src_project_godot(),
		"export_presets.cfg": _src_export_presets(),
	}

	for rel_path: String in files:
		var wr_err: Error = _write_text(p_root, rel_path, files[rel_path])
		if wr_err != OK:
			return wr_err

	return OK

static func _resolve_abs(p_root: String, p_rel: String) -> String:
	var base: String = p_root
	if base == "res://" or base.begins_with("res://"):
		base = ProjectSettings.globalize_path(base)
	return base.path_join(p_rel)

static func _write_text(p_root: String, p_rel: String, p_content: String) -> Error:
	var abs_path: String = _resolve_abs(p_root, p_rel)
	var parent_dir: String = abs_path.get_base_dir()
	var mk_err: Error = DirAccess.make_dir_recursive_absolute(parent_dir)
	if mk_err != OK and mk_err != ERR_ALREADY_EXISTS:
		return mk_err
	var fh: FileAccess = FileAccess.open(abs_path, FileAccess.WRITE)
	if fh == null:
		return FileAccess.get_open_error()
	fh.store_string(p_content)
	fh.close()
	return OK

static func _rescan_editor() -> void:
	if not Engine.is_editor_hint():
		return
	if not Engine.has_singleton(&"EditorInterface"):
		return
	var ei: Object = Engine.get_singleton(&"EditorInterface")
	var fs_var: Variant = ei.call(&"get_resource_filesystem")
	if fs_var is Object:
		var fs_obj: Object = fs_var
		var _ignored: Variant = fs_obj.call(&"scan")

static func _src_gitattributes() -> String:
	return r"""* text=auto eol=lf
*.glb filter=lfs diff=lfs merge=lfs -text
*.png filter=lfs diff=lfs merge=lfs -text
*.ogg filter=lfs diff=lfs merge=lfs -text
*.wav filter=lfs diff=lfs merge=lfs -text
*.ttf filter=lfs diff=lfs merge=lfs -text
"""

static func _src_gitignore() -> String:
	return r""".godot/
builds/
*.tmp
*.log
*.bak*
"""

static func _src_agents() -> String:
	return r"""# AOIVERSE — MASTER ARCHITECTURE SPECIFICATION (v3.0)
Single Source of Truth: Strict DAG Layers 0..4, 1 Autoload (App), Strict GDScript Typing,
Zero Parent-Child Repetition, Unified Shaders, Hardware Capability Gate, Zero Auto-Downgrade,
O(1) Industrial ObjectPool, Atomic SHA-256 Persistence, 16KB Page Size Release Alignment.
"""

static func _src_project_godot() -> String:
	return r"""; Engine configuration file.
; It's best edited using the editor UI and not directly,
; since the parameters that go here are not all obvious.
;
; Format:
;   [section] ; section goes between []
;   param=value ; assign values to parameters

config_version=5

[application]

config/name="AOIVERSE"
config/version="1.0.0"
run/main_scene="res://bootstrap/entry.tscn"
config/features=PackedStringArray("4.8", "Mobile")

[autoload]

App="*res://foundation/app.gd"

[debug]

gdscript/warnings/untyped_declaration=2
gdscript/warnings/inferred_declaration=0
gdscript/warnings/inference_on_variant=2
gdscript/warnings/unsafe_cast=2
gdscript/warnings/unsafe_method_access=2
gdscript/warnings/unsafe_property_access=2
gdscript/warnings/unsafe_call_argument=2
gdscript/warnings/shadowed_variable=2
gdscript/warnings/shadowed_variable_base_class=2
gdscript/warnings/shadowed_global_identifier=2

[display]

window/size/viewport_width=1280
window/size/viewport_height=720
window/stretch/mode="canvas_items"
window/stretch/aspect="expand"
window/handheld/orientation=0

[gui]

theme/custom="res://user_interface/theme/default.tres"

[input]

move_forward={
"deadzone": 0.2,
"events": [Object(InputEventKey,"resource_local_to_scene":false,"resource_name":"","device":-1,"window_id":0,"alt_pressed":false,"shift_pressed":false,"ctrl_pressed":false,"meta_pressed":false,"pressed":false,"keycode":0,"physical_keycode":87,"key_label":0,"unicode":119,"location":0,"echo":false,"script":null)
, Object(InputEventJoypadMotion,"resource_local_to_scene":false,"resource_name":"","device":-1,"axis":1,"axis_value":-1.0,"script":null)
]
}
move_backward={
"deadzone": 0.2,
"events": [Object(InputEventKey,"resource_local_to_scene":false,"resource_name":"","device":-1,"window_id":0,"alt_pressed":false,"shift_pressed":false,"ctrl_pressed":false,"meta_pressed":false,"pressed":false,"keycode":0,"physical_keycode":83,"key_label":0,"unicode":115,"location":0,"echo":false,"script":null)
, Object(InputEventJoypadMotion,"resource_local_to_scene":false,"resource_name":"","device":-1,"axis":1,"axis_value":1.0,"script":null)
]
}
move_left={
"deadzone": 0.2,
"events": [Object(InputEventKey,"resource_local_to_scene":false,"resource_name":"","device":-1,"window_id":0,"alt_pressed":false,"shift_pressed":false,"ctrl_pressed":false,"meta_pressed":false,"pressed":false,"keycode":0,"physical_keycode":65,"key_label":0,"unicode":97,"location":0,"echo":false,"script":null)
, Object(InputEventJoypadMotion,"resource_local_to_scene":false,"resource_name":"","device":-1,"axis":0,"axis_value":-1.0,"script":null)
]
}
move_right={
"deadzone": 0.2,
"events": [Object(InputEventKey,"resource_local_to_scene":false,"resource_name":"","device":-1,"window_id":0,"alt_pressed":false,"shift_pressed":false,"ctrl_pressed":false,"meta_pressed":false,"pressed":false,"keycode":0,"physical_keycode":68,"key_label":0,"unicode":100,"location":0,"echo":false,"script":null)
, Object(InputEventJoypadMotion,"resource_local_to_scene":false,"resource_name":"","device":-1,"axis":0,"axis_value":1.0,"script":null)
]
}
dodge={
"deadzone": 0.2,
"events": [Object(InputEventKey,"resource_local_to_scene":false,"resource_name":"","device":-1,"window_id":0,"alt_pressed":false,"shift_pressed":false,"ctrl_pressed":false,"meta_pressed":false,"pressed":false,"keycode":0,"physical_keycode":32,"key_label":0,"unicode":32,"location":0,"echo":false,"script":null)
, Object(InputEventJoypadButton,"resource_local_to_scene":false,"resource_name":"","device":-1,"button_index":1,"pressure":0.0,"pressed":false,"script":null)
]
}
attack={
"deadzone": 0.2,
"events": [Object(InputEventMouseButton,"resource_local_to_scene":false,"resource_name":"","device":-1,"window_id":0,"alt_pressed":false,"shift_pressed":false,"ctrl_pressed":false,"meta_pressed":false,"button_mask":0,"position":Vector2(0, 0),"global_position":Vector2(0, 0),"factor":1.0,"button_index":1,"canceled":false,"pressed":false,"double_click":false,"script":null)
, Object(InputEventKey,"resource_local_to_scene":false,"resource_name":"","device":-1,"window_id":0,"alt_pressed":false,"shift_pressed":false,"ctrl_pressed":false,"meta_pressed":false,"pressed":false,"keycode":0,"physical_keycode":74,"key_label":0,"unicode":106,"location":0,"echo":false,"script":null)
, Object(InputEventJoypadButton,"resource_local_to_scene":false,"resource_name":"","device":-1,"button_index":2,"pressure":0.0,"pressed":false,"script":null)
]
}
skill_1={
"deadzone": 0.2,
"events": [Object(InputEventKey,"resource_local_to_scene":false,"resource_name":"","device":-1,"window_id":0,"alt_pressed":false,"shift_pressed":false,"ctrl_pressed":false,"meta_pressed":false,"pressed":false,"keycode":0,"physical_keycode":49,"key_label":0,"unicode":49,"location":0,"echo":false,"script":null)
, Object(InputEventJoypadButton,"resource_local_to_scene":false,"resource_name":"","device":-1,"button_index":3,"pressure":0.0,"pressed":false,"script":null)
]
}
skill_2={
"deadzone": 0.2,
"events": [Object(InputEventKey,"resource_local_to_scene":false,"resource_name":"","device":-1,"window_id":0,"alt_pressed":false,"shift_pressed":false,"ctrl_pressed":false,"meta_pressed":false,"pressed":false,"keycode":0,"physical_keycode":50,"key_label":0,"unicode":50,"location":0,"echo":false,"script":null)
, Object(InputEventJoypadButton,"resource_local_to_scene":false,"resource_name":"","device":-1,"button_index":10,"pressure":0.0,"pressed":false,"script":null)
]
}
interact={
"deadzone": 0.2,
"events": [Object(InputEventKey,"resource_local_to_scene":false,"resource_name":"","device":-1,"window_id":0,"alt_pressed":false,"shift_pressed":false,"ctrl_pressed":false,"meta_pressed":false,"pressed":false,"keycode":0,"physical_keycode":69,"key_label":0,"unicode":101,"location":0,"echo":false,"script":null)
, Object(InputEventJoypadButton,"resource_local_to_scene":false,"resource_name":"","device":-1,"button_index":0,"pressure":0.0,"pressed":false,"script":null)
]
}
pause={
"deadzone": 0.2,
"events": [Object(InputEventKey,"resource_local_to_scene":false,"resource_name":"","device":-1,"window_id":0,"alt_pressed":false,"shift_pressed":false,"ctrl_pressed":false,"meta_pressed":false,"pressed":false,"keycode":0,"physical_keycode":4194305,"key_label":0,"unicode":0,"location":0,"echo":false,"script":null)
, Object(InputEventJoypadButton,"resource_local_to_scene":false,"resource_name":"","device":-1,"button_index":6,"pressure":0.0,"pressed":false,"script":null)
]
}
camera_mode_next={
"deadzone": 0.2,
"events": [Object(InputEventKey,"resource_local_to_scene":false,"resource_name":"","device":-1,"window_id":0,"alt_pressed":false,"shift_pressed":false,"ctrl_pressed":false,"meta_pressed":false,"pressed":false,"keycode":0,"physical_keycode":86,"key_label":0,"unicode":118,"location":0,"echo":false,"script":null)
, Object(InputEventJoypadButton,"resource_local_to_scene":false,"resource_name":"","device":-1,"button_index":4,"pressure":0.0,"pressed":false,"script":null)
]
}
lock_on={
"deadzone": 0.2,
"events": [Object(InputEventKey,"resource_local_to_scene":false,"resource_name":"","device":-1,"window_id":0,"alt_pressed":false,"shift_pressed":false,"ctrl_pressed":false,"meta_pressed":false,"pressed":false,"keycode":0,"physical_keycode":81,"key_label":0,"unicode":113,"location":0,"echo":false,"script":null)
, Object(InputEventJoypadButton,"resource_local_to_scene":false,"resource_name":"","device":-1,"button_index":8,"pressure":0.0,"pressed":false,"script":null)
]
}

[internationalization]

locale/translations=PackedStringArray("res://data/localization/vi.po", "res://data/localization/en.po")

[layer_names]

3d_physics/layer_1="WORLD_SOLID"
3d_physics/layer_2="WORLD_CAMERA_SOLID"
3d_physics/layer_3="CAMERA_OCCLUDABLE"
3d_physics/layer_4="PLAYER_BODY"
3d_physics/layer_5="ENEMY_BODY"
3d_physics/layer_6="PLAYER_HITBOX"
3d_physics/layer_7="ENEMY_HITBOX"
3d_physics/layer_8="PLAYER_HURTBOX"
3d_physics/layer_9="ENEMY_HURTBOX"
3d_physics/layer_10="INTERACTABLE"
3d_physics/layer_11="ENVIRONMENT_SENSOR"
3d_physics/layer_12="PROJECTILE_RESERVE_1"
3d_physics/layer_13="PROJECTILE_RESERVE_2"
3d_physics/layer_14="PROJECTILE_RESERVE_3"
3d_physics/layer_15="PROJECTILE_RESERVE_4"
3d_physics/layer_16="PROJECTILE_RESERVE_5"

[physics]

3d/physics_engine="Jolt Physics"

[rendering]

renderer/rendering_method="mobile"
renderer/rendering_method.mobile="mobile"
anti_aliasing/quality/screen_space_aa=1
scaling_3d/mode=0
textures/vram_compression/import_etc2_astc=true
textures/streaming/enabled=true

[shader_globals]

g_water_mode={
"type": "int",
"value": 1
}
g_gi_mode={
"type": "int",
"value": 1
}
g_sss_mode={
"type": "int",
"value": 1
}
g_fog_mode={
"type": "int",
"value": 1
}
g_silk_mode={
"type": "int",
"value": 1
}
g_screen_fx_mode={
"type": "int",
"value": 1
}
g_world_wetness={
"type": "float",
"value": 0.0
}
g_wind_dir={
"type": "vec3",
"value": Vector3(0.8, 0.0, 0.6)
}
"""

static func _src_export_presets() -> String:
	return r"""[preset.0]

name="Android"
platform="Android"
runnable=true
advanced_options=true
dedicated_server=false
custom_features=""
export_filter="all_resources"
include_filter=""
exclude_filter="tools/*, tests/*"
export_path="builds/aoiverse_android_release.aab"
patches=PackedStringArray()
encryption_include_filters=""
encryption_exclude_filters=""
seed=0
encrypt_pck=false
encrypt_directory=false
script_export_mode=2

[preset.0.options]

custom_template/debug=""
custom_template/release=""
gradle_build/use_gradle_build=true
gradle_build/gradle_build_directory=""
gradle_build/android_source_template=""
gradle_build/compress_native_libraries=false
gradle_build/export_format=1
gradle_build/min_sdk=26
gradle_build/target_sdk=36
architectures/armeabi-v7a=false
architectures/arm64-v8a=true
architectures/x86=false
architectures/x86_64=false
version/code=1
version/name="1.0.0"
package/unique_name="com.aoichan.aoiverse"
package/name="AOIVERSE"
package/signed=true
shader_baker/enabled=true

[preset.1]

name="iOS"
platform="iOS"
runnable=true
advanced_options=true
dedicated_server=false
custom_features=""
export_filter="all_resources"
include_filter=""
exclude_filter="tools/*, tests/*"
export_path="builds/aoiverse_ios.ipa"
patches=PackedStringArray()
encryption_include_filters=""
encryption_exclude_filters=""
seed=0
encrypt_pck=false
encrypt_directory=false
script_export_mode=2

[preset.1.options]

custom_template/debug=""
custom_template/release=""
application/bundle_identifier="com.aoichan.aoiverse"
application/short_version="1.0.0"
shader_baker/enabled=true

[preset.2]

name="Windows Desktop"
platform="Windows Desktop"
runnable=true
advanced_options=true
dedicated_server=false
custom_features=""
export_filter="all_resources"
include_filter=""
exclude_filter="tools/*, tests/*"
export_path="builds/aoiverse_win64.exe"
patches=PackedStringArray()
encryption_include_filters=""
encryption_exclude_filters=""
seed=0
encrypt_pck=false
encrypt_directory=false
script_export_mode=2

[preset.2.options]

custom_template/debug=""
custom_template/release=""
binary_format/architecture="x86_64"
shader_baker/enabled=true

[preset.3]

name="Linux"
platform="Linux"
runnable=true
advanced_options=true
dedicated_server=false
custom_features=""
export_filter="all_resources"
include_filter=""
exclude_filter="tools/*, tests/*"
export_path="builds/aoiverse_linux_x86_64"
patches=PackedStringArray()
encryption_include_filters=""
encryption_exclude_filters=""
seed=0
encrypt_pck=false
encrypt_directory=false
script_export_mode=2

[preset.3.options]

custom_template/debug=""
custom_template/release=""
binary_format/architecture="x86_64"
shader_baker/enabled=true
"""
```

`tools/p2_layer1_foundation.gd`
```gdscript
@tool
class_name AoiverseP2Layer1Foundation
extends EditorScript

func _run() -> void:
	var err: Error = execute("res://")
	if err != OK:
		push_error("P2 Layer1 build failed: %s" % error_string(err))
		return
	AoiverseP1Project._rescan_editor()
	print("[AOIVERSE] P2 Layer 1 Foundation completed.")

static func execute(p_root: String = "res://") -> Error:
	var files: Dictionary[String, String] = {
		"foundation/interfaces/poolable.gd": _src_poolable(),
		"foundation/interfaces/resettable.gd": _src_resettable(),
		"foundation/interfaces/crash_reporter.gd": _src_crash_reporter(),
		"foundation/interfaces/cloud_storage.gd": _src_cloud_storage(),
		"foundation/interfaces/store_billing.gd": _src_store_billing(),
		"foundation/interfaces/analytics.gd": _src_analytics(),
		"foundation/utilities/validation.gd": _src_validation(),
		"foundation/utilities/freeze.gd": _src_freeze(),
		"foundation/utilities/safe_area.gd": _src_safe_area(),
		"foundation/utilities/rng.gd": _src_rng(),
		"foundation/utilities/clock.gd": _src_clock(),
		"foundation/patterns/result.gd": _src_result(),
		"foundation/patterns/state_machine.gd": _src_state_machine(),
		"foundation/patterns/object_pool.gd": _src_object_pool(),
		"foundation/patterns/event_bus.gd": _src_event_bus(),
		"foundation/services/logger.gd": _src_logger(),
		"foundation/services/data_store.gd": _src_data_store(),
		"foundation/services/asset_loader.gd": _src_asset_loader(),
		"foundation/services/capabilities.gd": _src_capabilities(),
		"foundation/services/settings.gd": _src_settings(),
		"foundation/services/storage_io.gd": _src_storage_io(),
		"foundation/services/lifecycle.gd": _src_lifecycle(),
		"foundation/services/permissions.gd": _src_permissions(),
		"foundation/integrations/null_adapter.gd": _src_null_adapter(),
		"foundation/integrations/sentry.gd": _src_sentry(),
		"foundation/integrations/google_play.gd": _src_google_play(),
		"foundation/integrations/apple_store.gd": _src_apple_store(),
		"foundation/app.gd": _src_app(),
	}
	for rel_path: String in files:
		var err: Error = AoiverseP1Project._write_text(p_root, rel_path, files[rel_path])
		if err != OK:
			return err
	return OK

static func _src_poolable() -> String:
	return r"""@abstract class_name Poolable
extends Node3D

@abstract func get_pool_key() -> StringName
@abstract func on_activate(p_params: Dictionary) -> void
@abstract func on_deactivate() -> void
"""

static func _src_resettable() -> String:
	return r"""@abstract class_name Resettable
extends RefCounted

@abstract func reset_state() -> void
"""

static func _src_crash_reporter() -> String:
	return r"""@abstract class_name CrashReporter
extends RefCounted

@abstract func initialize_reporter(p_dsn: String, p_env: String) -> bool
@abstract func record_breadcrumb(p_category: StringName, p_message: String) -> void
@abstract func capture_error(p_code: StringName, p_message: String) -> void
"""

static func _src_cloud_storage() -> String:
	return r"""@abstract class_name CloudStorage
extends RefCounted

@abstract func is_available() -> bool
@abstract func upload_snapshot(p_slot: String, p_payload: String) -> bool
@abstract func download_snapshot(p_slot: String) -> String
"""

static func _src_store_billing() -> String:
	return r"""@abstract class_name StoreBilling
extends RefCounted

@abstract func is_billing_ready() -> bool
@abstract func query_product_price(p_product_id: StringName) -> String
@abstract func purchase_product(p_product_id: StringName) -> bool
"""

static func _src_analytics() -> String:
	return r"""@abstract class_name Analytics
extends RefCounted

@abstract func set_enabled(p_enabled: bool) -> void
@abstract func track_event(p_event_name: StringName, p_properties: Dictionary) -> void
"""

static func _src_validation() -> String:
	return r"""class_name Validation
extends RefCounted

static func has_required_keys(p_dict: Dictionary, p_keys: PackedStringArray) -> bool:
	for req_key: String in p_keys:
		if not p_dict.has(req_key):
			return false
	return true

static func clamp_float(p_val: float, p_min_val: float, p_max_val: float) -> float:
	if p_val < p_min_val:
		return p_min_val
	if p_val > p_max_val:
		return p_max_val
	return p_val

static func clamp_int(p_val: int, p_min_val: int, p_max_val: int) -> int:
	if p_val < p_min_val:
		return p_min_val
	if p_val > p_max_val:
		return p_max_val
	return p_val

static func read_str(p_dict: Dictionary, p_key: String, p_fallback: String = "") -> String:
	if not p_dict.has(p_key):
		return p_fallback
	var raw_val: Variant = p_dict[p_key]
	if raw_val == null:
		return p_fallback
	return str(raw_val)

static func read_int(p_dict: Dictionary, p_key: String, p_fallback: int = 0) -> int:
	if not p_dict.has(p_key):
		return p_fallback
	var raw_val: Variant = p_dict[p_key]
	if raw_val is int or raw_val is float:
		return int(raw_val)
	return p_fallback

static func read_float(p_dict: Dictionary, p_key: String, p_fallback: float = 0.0) -> float:
	if not p_dict.has(p_key):
		return p_fallback
	var raw_val: Variant = p_dict[p_key]
	if raw_val is int or raw_val is float:
		return float(raw_val)
	return p_fallback

static func read_bool(p_dict: Dictionary, p_key: String, p_fallback: bool = false) -> bool:
	if not p_dict.has(p_key):
		return p_fallback
	var raw_val: Variant = p_dict[p_key]
	if raw_val is bool:
		return bool(raw_val)
	return p_fallback

static func read_dict(p_dict: Dictionary, p_key: String) -> Dictionary:
	if not p_dict.has(p_key):
		return {}
	var raw_val: Variant = p_dict[p_key]
	if raw_val is Dictionary:
		var out_dict: Dictionary = raw_val
		return out_dict
	return {}

static func read_array(p_dict: Dictionary, p_key: String) -> Array:
	if not p_dict.has(p_key):
		return []
	var raw_val: Variant = p_dict[p_key]
	if raw_val is Array:
		var out_arr: Array = raw_val
		return out_arr
	return []
"""

static func _src_freeze() -> String:
	return r"""class_name Freeze
extends RefCounted

static func deep_freeze(p_value: Variant) -> Variant:
	_freeze_node(p_value)
	return p_value

static func _freeze_node(p_value: Variant) -> void:
	if p_value is Dictionary:
		var dict_ref: Dictionary = p_value
		if dict_ref.is_read_only():
			return
		for key_var: Variant in dict_ref.keys():
			_freeze_node(dict_ref[key_var])
		dict_ref.make_read_only()
	elif p_value is Array:
		var arr_ref: Array = p_value
		if arr_ref.is_read_only():
			return
		for idx: int in range(arr_ref.size()):
			_freeze_node(arr_ref[idx])
		arr_ref.make_read_only()
"""

static func _src_safe_area() -> String:
	return r"""class_name SafeArea
extends RefCounted

static func get_safe_margins_px() -> Rect2i:
	var usable: Rect2i = DisplayServer.get_display_safe_area()
	var win_size: Vector2i = DisplayServer.window_get_size()
	if win_size.x <= 0 or win_size.y <= 0:
		return Rect2i(0, 0, 0, 0)
	var left_pad: int = maxi(0, usable.position.x)
	var top_pad: int = maxi(0, usable.position.y)
	var right_pad: int = maxi(0, win_size.x - (usable.position.x + usable.size.x))
	var bottom_pad: int = maxi(0, win_size.y - (usable.position.y + usable.size.y))
	return Rect2i(left_pad, top_pad, right_pad, bottom_pad)

static func apply_padding(p_container: MarginContainer) -> void:
	if p_container == null:
		return
	var margins: Rect2i = get_safe_margins_px()
	p_container.add_theme_constant_override(&"margin_left", margins.position.x)
	p_container.add_theme_constant_override(&"margin_top", margins.position.y)
	p_container.add_theme_constant_override(&"margin_right", margins.size.x)
	p_container.add_theme_constant_override(&"margin_bottom", margins.size.y)
"""

static func _src_rng() -> String:
	return r"""class_name DeterministicRng
extends RefCounted

var _generator: RandomNumberGenerator = RandomNumberGenerator.new()

func _init(p_seed_value: int = 20261218) -> void:
	_generator.seed = p_seed_value

func set_seed(p_seed_value: int) -> void:
	_generator.seed = p_seed_value

func next_float() -> float:
	return _generator.randf()

func next_range_float(p_min_val: float, p_max_val: float) -> float:
	return _generator.randf_range(p_min_val, p_max_val)

func next_range_int(p_min_val: int, p_max_val: int) -> int:
	return _generator.randi_range(p_min_val, p_max_val)

func chance(p_probability: float) -> bool:
	return _generator.randf() <= p_probability
"""

static func _src_clock() -> String:
	return r"""class_name GameClock
extends RefCounted

var _time_scale: float = 1.0
var _hitstop_remaining: float = 0.0
var _hitstop_scale: float = 0.05
var _is_paused: bool = false
var _elapsed_scaled: float = 0.0

func set_paused(p_paused: bool) -> void:
	_is_paused = p_paused

func is_paused() -> bool:
	return _is_paused

func set_time_scale(p_scale: float) -> void:
	_time_scale = maxf(0.0, p_scale)

func trigger_hitstop(p_duration_sec: float, p_slow_scale: float = 0.05) -> void:
	if p_duration_sec > _hitstop_remaining:
		_hitstop_remaining = p_duration_sec
		_hitstop_scale = clampf(p_slow_scale, 0.0, 1.0)

func step(p_raw_delta: float) -> float:
	if _is_paused:
		return 0.0
	var active_scale: float = _time_scale
	if _hitstop_remaining > 0.0:
		_hitstop_remaining = maxf(0.0, _hitstop_remaining - p_raw_delta)
		active_scale *= _hitstop_scale
	var scaled_dt: float = p_raw_delta * active_scale
	_elapsed_scaled += scaled_dt
	return scaled_dt

func get_effective_scale() -> float:
	if _is_paused:
		return 0.0
	if _hitstop_remaining > 0.0:
		return _time_scale * _hitstop_scale
	return _time_scale

func get_elapsed_scaled() -> float:
	return _elapsed_scaled

func is_in_hitstop() -> bool:
	return _hitstop_remaining > 0.0
"""

static func _src_result() -> String:
	return r"""class_name Result
extends RefCounted

var _is_ok: bool = false
var _value: Variant = null
var _error_code: StringName = &""
var _error_message: String = ""

static func ok(p_value: Variant = null) -> Result:
	var inst: Result = Result.new()
	inst._is_ok = true
	inst._value = p_value
	return inst

static func err(p_code: StringName, p_message: String = "") -> Result:
	var inst: Result = Result.new()
	inst._is_ok = false
	inst._error_code = p_code
	inst._error_message = p_message
	return inst

func is_ok() -> bool:
	return _is_ok

func is_err() -> bool:
	return not _is_ok

func get_value() -> Variant:
	return _value

func get_dict() -> Dictionary:
	if _value is Dictionary:
		var out_dict: Dictionary = _value
		return out_dict
	return {}

func get_array() -> Array:
	if _value is Array:
		var out_arr: Array = _value
		return out_arr
	return []

func get_str() -> String:
	if _value == null:
		return ""
	return str(_value)

func get_error_code() -> StringName:
	return _error_code

func get_error_message() -> String:
	return _error_message
"""

static func _src_state_machine() -> String:
	return r"""class_name StateMachine
extends RefCounted

class State extends RefCounted:
	func enter(_p_context: Object) -> void:
		pass

	func exit(_p_context: Object) -> void:
		pass

	func physics_tick(_p_context: Object, _p_delta: float) -> StringName:
		return &""

var _context: Object = null
var _states: Dictionary[StringName, State] = {}
var _current_id: StringName = &""
var _current_state: State = null

func setup(p_context: Object) -> void:
	_context = p_context

func register_state(p_state_id: StringName, p_state: State) -> void:
	_states[p_state_id] = p_state

func transition_to(p_state_id: StringName) -> void:
	if p_state_id == &"" or not _states.has(p_state_id):
		return
	if _current_state != null:
		_current_state.exit(_context)
	_current_id = p_state_id
	_current_state = _states[p_state_id]
	_current_state.enter(_context)

func physics_tick(p_delta: float) -> void:
	if _current_state == null:
		return
	var next_id: StringName = _current_state.physics_tick(_context, p_delta)
	if next_id != &"" and next_id != _current_id:
		transition_to(next_id)

func get_current_id() -> StringName:
	return _current_id
"""

static func _src_object_pool() -> String:
	return r"""class_name ObjectPool
extends RefCounted

enum OverflowPolicy {
	STEAL_OLDEST = 0,
	DROP_BY_PRIORITY = 1,
}

var _scene: PackedScene = null
var _factory: Callable = Callable()
var _parent: Node = null
var _soft_cap: int = 8
var _hard_cap: int = 16
var _policy: OverflowPolicy = OverflowPolicy.STEAL_OLDEST

var _slots: Array[Poolable] = []
var _priorities: PackedInt32Array = PackedInt32Array()
var _active_flags: PackedByteArray = PackedByteArray()
var _free_stack: PackedInt32Array = PackedInt32Array()
var _active_ring: PackedInt32Array = PackedInt32Array()
var _ring_head: int = 0
var _ring_count: int = 0
var _slot_by_instance: Dictionary[int, int] = {}

func configure(p_scene: PackedScene, p_soft_cap: int, p_hard_cap: int, p_policy: OverflowPolicy, p_factory: Callable = Callable()) -> void:
	_scene = p_scene
	_factory = p_factory
	_soft_cap = maxi(1, p_soft_cap)
	_hard_cap = maxi(_soft_cap, p_hard_cap)
	_policy = p_policy
	_slots.clear()
	_priorities.resize(_hard_cap)
	_active_flags.resize(_hard_cap)
	_active_ring.resize(_hard_cap)
	_free_stack.clear()
	_slot_by_instance.clear()
	_ring_head = 0
	_ring_count = 0
	for i: int in range(_hard_cap):
		_priorities[i] = 0
		_active_flags[i] = 0
		_active_ring[i] = -1

func prewarm_step(p_parent: Node, p_budget_usec: int = 2000) -> bool:
	_parent = p_parent
	if _parent == null:
		return true
	var start_usec: int = Time.get_ticks_usec()
	while _slots.size() < _hard_cap:
		var inst: Poolable = _create_instance()
		if inst == null:
			return true
		var slot_idx: int = _slots.size()
		_slots.append(inst)
		_slot_by_instance[inst.get_instance_id()] = slot_idx
		_free_stack.append(slot_idx)
		inst.visible = false
		inst.process_mode = Node.PROCESS_MODE_DISABLED
		_parent.add_child(inst)
		if Time.get_ticks_usec() - start_usec >= p_budget_usec:
			return false
	return true

func acquire(p_params: Dictionary, p_priority: int = 0) -> Poolable:
	var slot_idx: int = -1
	if not _free_stack.is_empty():
		var last_pos: int = _free_stack.size() - 1
		slot_idx = _free_stack[last_pos]
		_free_stack.resize(last_pos)
	elif _ring_count > 0:
		if _policy == OverflowPolicy.STEAL_OLDEST:
			slot_idx = _steal_oldest_slot()
		else:
			slot_idx = _steal_lowest_priority_slot(p_priority)
	if slot_idx < 0 or slot_idx >= _slots.size():
		return null
	var node_ref: Poolable = _slots[slot_idx]
	_active_flags[slot_idx] = 1
	_priorities[slot_idx] = p_priority
	_push_ring(slot_idx)
	node_ref.process_mode = Node.PROCESS_MODE_INHERIT
	node_ref.visible = true
	node_ref.on_activate(p_params)
	return node_ref

func release(p_node: Poolable) -> void:
	if p_node == null:
		return
	var obj_id: int = p_node.get_instance_id()
	if not _slot_by_instance.has(obj_id):
		return
	var slot_idx: int = _slot_by_instance[obj_id]
	if _active_flags[slot_idx] == 0:
		return
	_active_flags[slot_idx] = 0
	p_node.on_deactivate()
	p_node.visible = false
	p_node.process_mode = Node.PROCESS_MODE_DISABLED
	_free_stack.append(slot_idx)

func get_active_count() -> int:
	var total_active: int = 0
	for flag_val: int in _active_flags:
		if flag_val == 1:
			total_active += 1
	return total_active

func get_capacity() -> int:
	return _slots.size()

func get_hard_cap() -> int:
	return _hard_cap

func _create_instance() -> Poolable:
	if _factory.is_valid():
		var created_var: Variant = _factory.call()
		if created_var is Poolable:
			var typed_inst: Poolable = created_var
			return typed_inst
		return null
	if _scene != null:
		var node_inst: Node = _scene.instantiate()
		if node_inst is Poolable:
			var pooled_inst: Poolable = node_inst
			return pooled_inst
		node_inst.queue_free()
	return null

func _push_ring(p_slot_idx: int) -> void:
	var tail_idx: int = (_ring_head + _ring_count) % _hard_cap
	_active_ring[tail_idx] = p_slot_idx
	if _ring_count < _hard_cap:
		_ring_count += 1
	else:
		_ring_head = (_ring_head + 1) % _hard_cap

func _steal_oldest_slot() -> int:
	var checked: int = 0
	while checked < _ring_count:
		var candidate: int = _active_ring[_ring_head]
		_ring_head = (_ring_head + 1) % _hard_cap
		_ring_count -= 1
		checked += 1
		if candidate >= 0 and _active_flags[candidate] == 1:
			_slots[candidate].on_deactivate()
			_active_flags[candidate] = 0
			return candidate
	return -1

func _steal_lowest_priority_slot(p_incoming_priority: int) -> int:
	var min_pri: int = p_incoming_priority
	var best_slot: int = -1
	for i: int in range(_slots.size()):
		if _active_flags[i] == 1 and _priorities[i] < min_pri:
			min_pri = _priorities[i]
			best_slot = i
	if best_slot >= 0:
		_slots[best_slot].on_deactivate()
		_active_flags[best_slot] = 0
	return best_slot
"""

static func _src_event_bus() -> String:
	return r"""class_name EventBus
extends RefCounted

var _subscribers: Dictionary[StringName, Array] = {}

func subscribe(p_event_id: StringName, p_handler: Callable) -> void:
	if not p_handler.is_valid():
		return
	if not _subscribers.has(p_event_id):
		var initial_bucket: Array = []
		_subscribers[p_event_id] = initial_bucket
	var bucket: Array = _subscribers[p_event_id]
	for existing: Variant in bucket:
		if existing is Callable:
			var existing_cb: Callable = existing
			if existing_cb == p_handler:
				return
	bucket.append(p_handler)

func unsubscribe(p_event_id: StringName, p_handler: Callable) -> void:
	if not _subscribers.has(p_event_id):
		return
	var bucket: Array = _subscribers[p_event_id]
	for idx: int in range(bucket.size() - 1, -1, -1):
		var item: Variant = bucket[idx]
		if item is Callable:
			var cb: Callable = item
			if cb == p_handler:
				bucket.remove_at(idx)

func publish(p_event_id: StringName, p_payload: RefCounted) -> void:
	if not _subscribers.has(p_event_id):
		return
	var bucket: Array = _subscribers[p_event_id]
	var total: int = bucket.size()
	for idx: int in range(total):
		if idx >= bucket.size():
			break
		var item: Variant = bucket[idx]
		if item is Callable:
			var cb: Callable = item
			if cb.is_valid():
				cb.call(p_payload)

func clear_all() -> void:
	_subscribers.clear()
"""

static func _src_logger() -> String:
	return r"""class_name AppLogger
extends RefCounted

enum Level {
	DEBUG = 0,
	INFO = 1,
	WARN = 2,
	ERROR = 3,
}

var _min_level: Level = Level.INFO
var _crash_reporter: CrashReporter = null

func configure(p_min_level: Level, p_crash_reporter: CrashReporter = null) -> void:
	_min_level = p_min_level
	_crash_reporter = p_crash_reporter

func info(p_tag: StringName, p_message: String) -> void:
	_emit(Level.INFO, p_tag, p_message)

func warn(p_tag: StringName, p_message: String) -> void:
	_emit(Level.WARN, p_tag, p_message)

func error(p_tag: StringName, p_message: String) -> void:
	_emit(Level.ERROR, p_tag, p_message)

func _emit(p_level: Level, p_tag: StringName, p_message: String) -> void:
	if p_level < _min_level:
		return
	var line: String = "[%s][%s] %s" % [_level_label(p_level), String(p_tag), p_message]
	if p_level == Level.ERROR:
		push_error(line)
		if _crash_reporter != null:
			_crash_reporter.capture_error(p_tag, p_message)
	elif p_level == Level.WARN:
		push_warning(line)
		if _crash_reporter != null:
			_crash_reporter.record_breadcrumb(p_tag, p_message)
	else:
		print(line)

func _level_label(p_level: Level) -> String:
	match p_level:
		Level.DEBUG:
			return "DBG"
		Level.INFO:
			return "INF"
		Level.WARN:
			return "WRN"
		_:
			return "ERR"
"""

static func _src_data_store() -> String:
	return r"""class_name DataStore
extends RefCounted

var _tables: Dictionary[StringName, Dictionary] = {}
var _loaded: bool = false

func load_manifest(p_manifest_path: String = "res://data/manifest.json") -> Result:
	_tables.clear()
	_loaded = false
	var manifest_res: Result = _read_json_dict(p_manifest_path)
	if manifest_res.is_err():
		return manifest_res
	var manifest_dict: Dictionary = manifest_res.get_dict()
	var entries_arr: Array = Validation.read_array(manifest_dict, "entries")
	for raw_entry: Variant in entries_arr:
		if not (raw_entry is Dictionary):
			return Result.err(&"MANIFEST_INVALID_ENTRY", "Entry is not a Dictionary")
		var entry_dict: Dictionary = raw_entry
		var id_str: String = Validation.read_str(entry_dict, "id")
		var file_path: String = Validation.read_str(entry_dict, "path")
		var req_keys_arr: Array = Validation.read_array(entry_dict, "required_keys")
		var data_res: Result = _read_json_dict(file_path)
		if data_res.is_err():
			return data_res
		var data_dict: Dictionary = data_res.get_dict()
		var req_keys: PackedStringArray = PackedStringArray()
		for raw_rk: Variant in req_keys_arr:
			req_keys.append(str(raw_rk))
		if not Validation.has_required_keys(data_dict, req_keys):
			return Result.err(&"SCHEMA_MISSING_KEYS", "Missing required keys in %s" % file_path)
		var _frozen: Variant = Freeze.deep_freeze(data_dict)
		_tables[StringName(id_str)] = data_dict
	_loaded = true
	return Result.ok(_tables.size())

func is_loaded() -> bool:
	return _loaded

func has_table(p_table_id: StringName) -> bool:
	return _tables.has(p_table_id)

func get_table(p_table_id: StringName) -> Dictionary:
	if not _tables.has(p_table_id):
		return {}
	return _tables[p_table_id]

func _read_json_dict(p_path: String) -> Result:
	if not FileAccess.file_exists(p_path):
		return Result.err(&"FILE_NOT_FOUND", "Missing file: %s" % p_path)
	var fh: FileAccess = FileAccess.open(p_path, FileAccess.READ)
	if fh == null:
		return Result.err(&"FILE_OPEN_FAILED", "Cannot open: %s" % p_path)
	var content: String = fh.get_as_text()
	fh.close()
	var parsed: Variant = JSON.parse_string(content)
	if not (parsed is Dictionary):
		return Result.err(&"JSON_NOT_OBJECT", "Invalid JSON root in %s" % p_path)
	var out_dict: Dictionary = parsed
	return Result.ok(out_dict)
"""

static func _src_asset_loader() -> String:
	return r"""class_name AssetLoader
extends RefCounted

enum Scope {
	PERMANENT = 0,
	REGION = 1,
}

var _permanent_cache: Dictionary[String, Resource] = {}
var _region_cache: Dictionary[String, Resource] = {}
var _pending_paths: PackedStringArray = PackedStringArray()

func load_sync(p_path: String, p_scope: Scope = Scope.REGION) -> Resource:
	if _permanent_cache.has(p_path):
		return _permanent_cache[p_path]
	if _region_cache.has(p_path):
		return _region_cache[p_path]
	if not ResourceLoader.exists(p_path):
		return null
	var res: Resource = ResourceLoader.load(p_path)
	if res != null:
		_store_cached(p_path, res, p_scope)
	return res

func request_async(p_path: String) -> Error:
	if _permanent_cache.has(p_path) or _region_cache.has(p_path):
		return OK
	if not ResourceLoader.exists(p_path):
		return ERR_FILE_NOT_FOUND
	var err: Error = ResourceLoader.load_threaded_request(p_path)
	if err == OK and not _pending_paths.has(p_path):
		_pending_paths.append(p_path)
	return err

func poll_async(p_path: String, p_scope: Scope = Scope.REGION) -> Resource:
	if _permanent_cache.has(p_path):
		return _permanent_cache[p_path]
	if _region_cache.has(p_path):
		return _region_cache[p_path]
	var status: ResourceLoader.ThreadLoadStatus = ResourceLoader.load_threaded_get_status(p_path)
	if status == ResourceLoader.THREAD_LOAD_LOADED:
		var loaded: Resource = ResourceLoader.load_threaded_get(p_path)
		if loaded != null:
			_store_cached(p_path, loaded, p_scope)
		return loaded
	return null

func evict_region_scope() -> void:
	_region_cache.clear()

func _store_cached(p_path: String, p_res: Resource, p_scope: Scope) -> void:
	if p_scope == Scope.PERMANENT:
		_permanent_cache[p_path] = p_res
	else:
		_region_cache[p_path] = p_res
"""

static func _src_capabilities() -> String:
	return r"""class_name HardwareCapabilities
extends RefCounted

class HardwareReport extends RefCounted:
	var rendering_method: String = "mobile"
	var adapter_name: String = ""
	var adapter_type: int = 0
	var physical_ram_mb: int = 0
	var has_rendering_device: bool = false
	var feature_unlocks: Dictionary[StringName, bool] = {}
	var lock_reasons: Dictionary[StringName, String] = {}

	func is_hardware_unlocked(p_feature: StringName) -> bool:
		return feature_unlocks.get(p_feature, false) if feature_unlocks.has(p_feature) else false

	func get_lock_reason(p_feature: StringName) -> String:
		if lock_reasons.has(p_feature):
			return lock_reasons[p_feature]
		return ""

static func probe_hardware(p_capabilities_cfg: Dictionary) -> HardwareReport:
	var report: HardwareReport = HardwareReport.new()
	report.rendering_method = RenderingServer.get_current_rendering_method()
	report.adapter_name = RenderingServer.get_video_adapter_name()
	report.adapter_type = int(RenderingServer.get_video_adapter_type())
	report.has_rendering_device = RenderingServer.get_rendering_device() != null
	var mem_info: Dictionary = OS.get_memory_info()
	var phys_bytes: int = Validation.read_int(mem_info, "physical", 0)
	report.physical_ram_mb = int(phys_bytes / 1048576) if phys_bytes > 0 else 4096

	var features_cfg: Dictionary = Validation.read_dict(p_capabilities_cfg, "features")
	for raw_feat: Variant in features_cfg.keys():
		var feat_name: String = str(raw_feat)
		var feat_key: StringName = StringName(feat_name)
		var rule: Dictionary = Validation.read_dict(features_cfg, feat_name)
		var req_methods: Array = Validation.read_array(rule, "allowed_renderers")
		var min_ram_mb: int = Validation.read_int(rule, "min_ram_mb", 0)
		var requires_rd: bool = Validation.read_bool(rule, "requires_rendering_device", false)
		var requires_discrete: bool = Validation.read_bool(rule, "requires_discrete_gpu", false)

		var method_ok: bool = req_methods.is_empty()
		for raw_m: Variant in req_methods:
			if str(raw_m) == report.rendering_method:
				method_ok = true
				break

		var unlocked: bool = true
		var reason: String = ""
		if not method_ok:
			unlocked = false
			reason = "LOC_HW_LOCK_RENDERER"
		elif requires_rd and not report.has_rendering_device:
			unlocked = false
			reason = "LOC_HW_LOCK_RD"
		elif report.physical_ram_mb < min_ram_mb:
			unlocked = false
			reason = "LOC_HW_LOCK_RAM"
		elif requires_discrete and report.adapter_type != RenderingDevice.DEVICE_TYPE_DISCRETE_GPU:
			unlocked = false
			reason = "LOC_HW_LOCK_GPU"

		report.feature_unlocks[feat_key] = unlocked
		report.lock_reasons[feat_key] = reason

	return report
"""

static func _src_settings() -> String:
	return r"""class_name PlayerSettings
extends RefCounted

signal setting_changed(p_key: StringName, p_value: Variant)

var _report: HardwareCapabilities.HardwareReport = null
var _modes: Dictionary[StringName, int] = {
	&"water": 1,
	&"gi": 1,
	&"sss": 1,
	&"fog": 1,
	&"silk": 1,
	&"screen_fx": 1,
}
var _vfx_tier: StringName = &"medium"
var _camera_shake_scale: float = 1.0
var _target_fps: int = 60
var _master_volume: float = 0.85
var _locale_code: String = "vi"

func initialize(p_report: HardwareCapabilities.HardwareReport, p_presets_cfg: Dictionary) -> void:
	_report = p_report
	var default_preset: String = Validation.read_str(p_presets_cfg, "default_preset", "medium")
	apply_preset(StringName(default_preset), p_presets_cfg)
	sync_shader_globals()

func apply_preset(p_preset_id: StringName, p_presets_cfg: Dictionary) -> void:
	var presets: Dictionary = Validation.read_dict(p_presets_cfg, "presets")
	var preset_dict: Dictionary = Validation.read_dict(presets, String(p_preset_id))
	if preset_dict.is_empty():
		return
	var features_map: Dictionary = Validation.read_dict(preset_dict, "modes")
	for raw_k: Variant in features_map.keys():
		var feat_str: String = str(raw_k)
		var req_mode: int = Validation.read_int(features_map, feat_str, 1)
		set_feature_mode(StringName(feat_str), req_mode)
	_vfx_tier = StringName(Validation.read_str(preset_dict, "vfx_tier", "medium"))
	_target_fps = Validation.read_int(preset_dict, "target_fps", 60)
	Engine.max_fps = _target_fps
	sync_shader_globals()

func set_feature_mode(p_feature: StringName, p_requested_mode: int) -> bool:
	var clamped_mode: int = clampi(p_requested_mode, 0, 2)
	if clamped_mode == 2 and _report != null and not _report.is_hardware_unlocked(p_feature):
		clamped_mode = 1
	_modes[p_feature] = clamped_mode
	sync_shader_globals()
	setting_changed.emit(p_feature, clamped_mode)
	return clamped_mode == p_requested_mode

func get_feature_mode(p_feature: StringName) -> int:
	return _modes[p_feature] if _modes.has(p_feature) else 1

func set_camera_shake_scale(p_scale: float) -> void:
	_camera_shake_scale = clampf(p_scale, 0.0, 1.0)
	setting_changed.emit(&"camera_shake_scale", _camera_shake_scale)

func get_camera_shake_scale() -> float:
	return _camera_shake_scale

func set_target_fps(p_fps: int) -> void:
	_target_fps = maxi(30, p_fps)
	Engine.max_fps = _target_fps
	setting_changed.emit(&"target_fps", _target_fps)

func get_target_fps() -> int:
	return _target_fps

func set_vfx_tier(p_tier: StringName) -> void:
	_vfx_tier = p_tier
	setting_changed.emit(&"vfx_tier", _vfx_tier)

func get_vfx_tier() -> StringName:
	return _vfx_tier

func set_master_volume(p_vol: float) -> void:
	_master_volume = clampf(p_vol, 0.0, 1.0)
	var db_val: float = linear_to_db(maxf(0.0001, _master_volume))
	AudioServer.set_bus_volume_db(0, db_val)
	setting_changed.emit(&"master_volume", _master_volume)

func get_master_volume() -> float:
	return _master_volume

func set_locale(p_locale: String) -> void:
	_locale_code = p_locale
	TranslationServer.set_locale(_locale_code)
	setting_changed.emit(&"locale", _locale_code)

func get_locale() -> String:
	return _locale_code

func get_hardware_report() -> HardwareCapabilities.HardwareReport:
	return _report

func sync_shader_globals() -> void:
	RenderingServer.global_shader_parameter_set(&"g_water_mode", get_feature_mode(&"water"))
	RenderingServer.global_shader_parameter_set(&"g_gi_mode", get_feature_mode(&"gi"))
	RenderingServer.global_shader_parameter_set(&"g_sss_mode", get_feature_mode(&"sss"))
	RenderingServer.global_shader_parameter_set(&"g_fog_mode", get_feature_mode(&"fog"))
	RenderingServer.global_shader_parameter_set(&"g_silk_mode", get_feature_mode(&"silk"))
	RenderingServer.global_shader_parameter_set(&"g_screen_fx_mode", get_feature_mode(&"screen_fx"))
"""

static func _src_storage_io() -> String:
	return r"""class_name StorageIO
extends RefCounted

class WriteJob extends RefCounted:
	var target_path: String = ""
	var content_text: String = ""
	var max_backups: int = 3
	var err: Error = OK
	var on_done: Callable = Callable()

static func compute_sha256(p_text: String) -> String:
	var ctx: HashingContext = HashingContext.new()
	var start_err: Error = ctx.start(HashingContext.HASH_SHA256)
	if start_err != OK:
		return ""
	var _upd: Error = ctx.update(p_text.to_utf8_buffer())
	var digest: PackedByteArray = ctx.finish()
	return digest.hex_encode()

func write_atomic_async(p_user_path: String, p_content: String, p_max_backups: int, p_on_done: Callable) -> int:
	var job: WriteJob = WriteJob.new()
	job.target_path = p_user_path
	job.content_text = p_content
	job.max_backups = clampi(p_max_backups, 1, 5)
	job.on_done = p_on_done
	return WorkerThreadPool.add_task(Callable(self, &"_run_write_job").bind(job))

func write_atomic_sync(p_user_path: String, p_content: String, p_max_backups: int = 3) -> Error:
	var job: WriteJob = WriteJob.new()
	job.target_path = p_user_path
	job.content_text = p_content
	job.max_backups = clampi(p_max_backups, 1, 5)
	_run_write_job_internal(job)
	return job.err

func read_text(p_user_path: String) -> Result:
	if not FileAccess.file_exists(p_user_path):
		return Result.err(&"SAVE_NOT_FOUND", p_user_path)
	var fh: FileAccess = FileAccess.open(p_user_path, FileAccess.READ)
	if fh == null:
		return Result.err(&"SAVE_OPEN_FAILED", error_string(FileAccess.get_open_error()))
	var text: String = fh.get_as_text()
	fh.close()
	return Result.ok(text)

func quarantine_file(p_user_path: String, p_quarantine_dir: String) -> Error:
	if not FileAccess.file_exists(p_user_path):
		return ERR_FILE_NOT_FOUND
	var abs_src: String = ProjectSettings.globalize_path(p_user_path)
	var abs_qdir: String = ProjectSettings.globalize_path(p_quarantine_dir)
	var mk_err: Error = DirAccess.make_dir_recursive_absolute(abs_qdir)
	if mk_err != OK and mk_err != ERR_ALREADY_EXISTS:
		return mk_err
	var stamp: int = Time.get_unix_time_from_system() as int
	var dst_name: String = "%s.%d.corrupt" % [p_user_path.get_file(), stamp]
	return DirAccess.rename_absolute(abs_src, abs_qdir.path_join(dst_name))

func _run_write_job(p_job: WriteJob) -> void:
	_run_write_job_internal(p_job)
	if p_job.on_done.is_valid():
		p_job.on_done.call_deferred(p_job.err)

func _run_write_job_internal(p_job: WriteJob) -> void:
	var abs_target: String = ProjectSettings.globalize_path(p_job.target_path)
	var abs_dir: String = abs_target.get_base_dir()
	var mk_err: Error = DirAccess.make_dir_recursive_absolute(abs_dir)
	if mk_err != OK and mk_err != ERR_ALREADY_EXISTS:
		p_job.err = mk_err
		return

	var abs_tmp: String = abs_target + ".tmp"
	var fh: FileAccess = FileAccess.open(abs_tmp, FileAccess.WRITE)
	if fh == null:
		p_job.err = FileAccess.get_open_error()
		return
	fh.store_string(p_job.content_text)
	fh.flush()
	fh.close()

	for idx: int in range(p_job.max_backups, 1, -1):
		var prev_bak: String = "%s.bak%d" % [abs_target, idx - 1]
		var next_bak: String = "%s.bak%d" % [abs_target, idx]
		if FileAccess.file_exists(prev_bak):
			var _rot_err: Error = DirAccess.rename_absolute(prev_bak, next_bak)

	if FileAccess.file_exists(abs_target):
		var _bak1_err: Error = DirAccess.rename_absolute(abs_target, abs_target + ".bak1")

	p_job.err = DirAccess.rename_absolute(abs_tmp, abs_target)
"""

static func _src_lifecycle() -> String:
	return r"""class_name AppLifecycle
extends RefCounted

signal pause_autosave_requested()
signal resumed_from_background()
signal thermal_warning_suggested(p_thermal_state: int)

var _settings: PlayerSettings = null

func attach_settings(p_settings: PlayerSettings) -> void:
	_settings = p_settings

func handle_notification(p_what: int) -> void:
	match p_what:
		Node.NOTIFICATION_APPLICATION_PAUSED, Node.NOTIFICATION_APPLICATION_FOCUS_OUT, Node.NOTIFICATION_WM_CLOSE_REQUEST:
			pause_autosave_requested.emit()
		Node.NOTIFICATION_APPLICATION_RESUMED, Node.NOTIFICATION_APPLICATION_FOCUS_IN:
			if _settings != null:
				var desired_fps: int = _settings.get_target_fps()
				Engine.max_fps = 0
				Engine.max_fps = desired_fps
			resumed_from_background.emit()

func report_thermal_state(p_thermal_level: int) -> void:
	if p_thermal_level >= 2:
		thermal_warning_suggested.emit(p_thermal_level)
"""

static func _src_permissions() -> String:
	return r"""class_name AppPermissions
extends RefCounted

func request_permission(p_permission_name: String) -> bool:
	var os_name: String = OS.get_name()
	if os_name != "Android" and os_name != "iOS":
		return true
	var granted_list: PackedStringArray = OS.get_granted_permissions()
	if granted_list.has(p_permission_name):
		return true
	return OS.request_permission(p_permission_name)
"""

static func _src_null_adapter() -> String:
	return r"""class_name NullSdkAdapter
extends RefCounted

class NullCrashReporter extends CrashReporter:
	func initialize_reporter(_p_dsn: String, _p_env: String) -> bool:
		return true

	func record_breadcrumb(_p_category: StringName, _p_message: String) -> void:
		pass

	func capture_error(_p_code: StringName, _p_message: String) -> void:
		pass

class NullCloudStorage extends CloudStorage:
	var _mem_slots: Dictionary[String, String] = {}

	func is_available() -> bool:
		return true

	func upload_snapshot(p_slot: String, p_payload: String) -> bool:
		_mem_slots[p_slot] = p_payload
		return true

	func download_snapshot(p_slot: String) -> String:
		return _mem_slots[p_slot] if _mem_slots.has(p_slot) else ""

class NullStoreBilling extends StoreBilling:
	func is_billing_ready() -> bool:
		return false

	func query_product_price(_p_product_id: StringName) -> String:
		return ""

	func purchase_product(_p_product_id: StringName) -> bool:
		return false

class NullAnalytics extends Analytics:
	var _enabled: bool = false

	func set_enabled(p_enabled: bool) -> void:
		_enabled = p_enabled

	func track_event(_p_event_name: StringName, _p_properties: Dictionary) -> void:
		pass

static func create_crash_reporter() -> CrashReporter:
	return NullCrashReporter.new()

static func create_cloud_storage() -> CloudStorage:
	return NullCloudStorage.new()

static func create_store_billing() -> StoreBilling:
	return NullStoreBilling.new()

static func create_analytics() -> Analytics:
	return NullAnalytics.new()
"""

static func _src_sentry() -> String:
	return r"""class_name SentryAdapter
extends CrashReporter

var _initialized: bool = false
var _sdk_singleton: Object = null

func initialize_reporter(p_dsn: String, p_env: String) -> bool:
	if p_dsn.is_empty():
		return false
	if Engine.has_singleton(&"SentrySDK"):
		_sdk_singleton = Engine.get_singleton(&"SentrySDK")
		var _ret: Variant = _sdk_singleton.call(&"init", p_dsn, p_env)
		_initialized = true
		return true
	_initialized = false
	return false

func record_breadcrumb(p_category: StringName, p_message: String) -> void:
	if _initialized and _sdk_singleton != null:
		var _ret: Variant = _sdk_singleton.call(&"add_breadcrumb", String(p_category), p_message)

func capture_error(p_code: StringName, p_message: String) -> void:
	if _initialized and _sdk_singleton != null:
		var _ret: Variant = _sdk_singleton.call(&"capture_message", "[%s] %s" % [String(p_code), p_message])
"""

static func _src_google_play() -> String:
	return r"""class_name GooglePlayAdapter
extends RefCounted

class PlayCloud extends CloudStorage:
	func is_available() -> bool:
		return Engine.has_singleton(&"GodotPlayGameServices")

	func upload_snapshot(p_slot: String, p_payload: String) -> bool:
		if not is_available():
			return false
		var svc: Object = Engine.get_singleton(&"GodotPlayGameServices")
		var _ret: Variant = svc.call(&"save_snapshot", p_slot, p_payload)
		return true

	func download_snapshot(p_slot: String) -> String:
		if not is_available():
			return ""
		var svc: Object = Engine.get_singleton(&"GodotPlayGameServices")
		var res: Variant = svc.call(&"load_snapshot", p_slot)
		return str(res) if res != null else ""

class PlayBilling extends StoreBilling:
	func is_billing_ready() -> bool:
		return Engine.has_singleton(&"GodotGooglePlayBilling")

	func query_product_price(p_product_id: StringName) -> String:
		if not is_billing_ready():
			return ""
		var svc: Object = Engine.get_singleton(&"GodotGooglePlayBilling")
		var res: Variant = svc.call(&"get_price", String(p_product_id))
		return str(res) if res != null else ""

	func purchase_product(p_product_id: StringName) -> bool:
		if not is_billing_ready():
			return false
		var svc: Object = Engine.get_singleton(&"GodotGooglePlayBilling")
		var _ret: Variant = svc.call(&"purchase", String(p_product_id))
		return true
"""

static func _src_apple_store() -> String:
	return r"""class_name AppleStoreAdapter
extends RefCounted

class ICloudStorage extends CloudStorage:
	func is_available() -> bool:
		return Engine.has_singleton(&"GameCenter")

	func upload_snapshot(p_slot: String, p_payload: String) -> bool:
		if not is_available():
			return false
		var svc: Object = Engine.get_singleton(&"GameCenter")
		var _ret: Variant = svc.call(&"save_game", p_slot, p_payload)
		return true

	func download_snapshot(p_slot: String) -> String:
		if not is_available():
			return ""
		var svc: Object = Engine.get_singleton(&"GameCenter")
		var res: Variant = svc.call(&"load_game", p_slot)
		return str(res) if res != null else ""

class StoreKitBilling extends StoreBilling:
	func is_billing_ready() -> bool:
		return Engine.has_singleton(&"InAppStore")

	func query_product_price(p_product_id: StringName) -> String:
		if not is_billing_ready():
			return ""
		var svc: Object = Engine.get_singleton(&"InAppStore")
		var res: Variant = svc.call(&"request_product_info", String(p_product_id))
		return str(res) if res != null else ""

	func purchase_product(p_product_id: StringName) -> bool:
		if not is_billing_ready():
			return false
		var svc: Object = Engine.get_singleton(&"InAppStore")
		var _ret: Variant = svc.call(&"purchase", String(p_product_id))
		return true
"""

static func _src_app() -> String:
	return r"""extends Node

var _logger: AppLogger = AppLogger.new()
var _data_store: DataStore = DataStore.new()
var _asset_loader: AssetLoader = AssetLoader.new()
var _storage_io: StorageIO = StorageIO.new()
var _settings: PlayerSettings = PlayerSettings.new()
var _lifecycle: AppLifecycle = AppLifecycle.new()
var _permissions: AppPermissions = AppPermissions.new()
var _event_bus: EventBus = EventBus.new()
var _clock: GameClock = GameClock.new()
var _rng: DeterministicRng = DeterministicRng.new()
var _crash_reporter: CrashReporter = null
var _cloud_storage: CloudStorage = null
var _store_billing: StoreBilling = null
var _analytics: Analytics = null
var _coordinators: Dictionary[StringName, Object] = {}
var _booted: bool = false

func _ready() -> void:
	boot_foundation()

func _notification(p_what: int) -> void:
	_lifecycle.handle_notification(p_what)

func boot_foundation() -> void:
	if _booted:
		return
	_boot_integrations()
	_logger.configure(AppLogger.Level.INFO, _crash_reporter)
	_lifecycle.attach_settings(_settings)
	var caps_res: Result = _read_config_json("res://configuration/rendering/capabilities.json")
	var presets_res: Result = _read_config_json("res://configuration/rendering/presets.json")
	var report: HardwareCapabilities.HardwareReport = HardwareCapabilities.probe_hardware(caps_res.get_dict())
	_settings.initialize(report, presets_res.get_dict())
	_booted = true

func _boot_integrations() -> void:
	var os_name: String = OS.get_name()
	if os_name == "Android" and Engine.has_singleton(&"GodotPlayGameServices"):
		_cloud_storage = GooglePlayAdapter.PlayCloud.new()
		_store_billing = GooglePlayAdapter.PlayBilling.new()
	elif os_name == "iOS" and Engine.has_singleton(&"GameCenter"):
		_cloud_storage = AppleStoreAdapter.ICloudStorage.new()
		_store_billing = AppleStoreAdapter.StoreKitBilling.new()
	else:
		_cloud_storage = NullSdkAdapter.create_cloud_storage()
		_store_billing = NullSdkAdapter.create_store_billing()

	var sentry_rep: SentryAdapter = SentryAdapter.new()
	if sentry_rep.initialize_reporter("", "production"):
		_crash_reporter = sentry_rep
	else:
		_crash_reporter = NullSdkAdapter.create_crash_reporter()
	_analytics = NullSdkAdapter.create_analytics()

func _read_config_json(p_path: String) -> Result:
	if not FileAccess.file_exists(p_path):
		return Result.ok({})
	var fh: FileAccess = FileAccess.open(p_path, FileAccess.READ)
	if fh == null:
		return Result.ok({})
	var txt: String = fh.get_as_text()
	fh.close()
	var parsed: Variant = JSON.parse_string(txt)
	if parsed is Dictionary:
		var dict_val: Dictionary = parsed
		return Result.ok(dict_val)
	return Result.ok({})

func register_coordinator(p_key: StringName, p_obj: Object) -> void:
	_coordinators[p_key] = p_obj

func get_coordinator(p_key: StringName) -> Object:
	return _coordinators[p_key] if _coordinators.has(p_key) else null

func get_logger() -> AppLogger:
	return _logger

func get_data_store() -> DataStore:
	return _data_store

func get_asset_loader() -> AssetLoader:
	return _asset_loader

func get_storage_io() -> StorageIO:
	return _storage_io

func get_settings() -> PlayerSettings:
	return _settings

func get_lifecycle() -> AppLifecycle:
	return _lifecycle

func get_permissions() -> AppPermissions:
	return _permissions

func get_event_bus() -> EventBus:
	return _event_bus

func get_clock() -> GameClock:
	return _clock

func get_rng() -> DeterministicRng:
	return _rng

func get_cloud_storage() -> CloudStorage:
	return _cloud_storage

func get_store_billing() -> StoreBilling:
	return _store_billing

func get_analytics() -> Analytics:
	return _analytics
"""
```

`tools/p2_layer2_kernel.gd`
```gdscript
@tool
class_name AoiverseP2Layer2Kernel
extends EditorScript

func _run() -> void:
	var err: Error = execute("res://")
	if err != OK:
		push_error("P2 Layer2 Kernel build failed: %s" % error_string(err))
		return
	AoiverseP1Project._rescan_editor()
	print("[AOIVERSE] P2 Layer 2 Kernel completed.")

static func execute(p_root: String = "res://") -> Error:
	var files: Dictionary[String, String] = {
		"domain/kernel/interfaces/persistent.gd": _src_persistent(),
		"domain/kernel/interfaces/damageable.gd": _src_damageable(),
		"domain/kernel/interfaces/stat_src.gd": _src_stat_src(),
		"domain/kernel/interfaces/interactable.gd": _src_interactable(),
		"domain/kernel/value_objects/dmg_payload.gd": _src_dmg_payload(),
		"domain/kernel/value_objects/stat_mod.gd": _src_stat_mod(),
		"domain/kernel/value_objects/cell_coord.gd": _src_cell_coord(),
		"domain/kernel/definitions/combat.gd": _src_def_combat(),
		"domain/kernel/definitions/skill.gd": _src_def_skill(),
		"domain/kernel/definitions/enemy.gd": _src_def_enemy(),
		"domain/kernel/definitions/item.gd": _src_def_item(),
		"domain/kernel/definitions/realm.gd": _src_def_realm(),
		"domain/kernel/definitions/quest.gd": _src_def_quest(),
		"domain/kernel/definitions/status_fx.gd": _src_def_status_fx(),
		"domain/kernel/definitions/catalog.gd": _src_catalog(),
		"domain/kernel/events/base.gd": _src_evt_base(),
		"domain/kernel/events/hit_landed.gd": _src_evt_hit_landed(),
		"domain/kernel/events/entity_defeated.gd": _src_evt_entity_defeated(),
		"domain/kernel/events/item_granted.gd": _src_evt_item_granted(),
		"domain/kernel/events/realm_brkthr.gd": _src_evt_realm_brkthr(),
		"domain/kernel/events/quest_prog.gd": _src_evt_quest_prog(),
		"domain/kernel/events/region_chg.gd": _src_evt_region_chg(),
		"domain/kernel/events/camera_impulse.gd": _src_evt_camera_impulse(),
		"domain/kernel/events/camera_mode.gd": _src_evt_camera_mode(),
		"domain/kernel/events/env_exposure.gd": _src_evt_env_exposure(),
		"domain/kernel/events/ns.gd": _src_evt_ns(),
	}
	for rel_path: String in files:
		var err: Error = AoiverseP1Project._write_text(p_root, rel_path, files[rel_path])
		if err != OK:
			return err
	return OK

static func _src_persistent() -> String:
	return r"""@abstract class_name Persistent
extends RefCounted

@abstract func get_persistence_id() -> StringName
@abstract func export_state() -> Dictionary
@abstract func import_state(p_state: Dictionary) -> void
"""

static func _src_damageable() -> String:
	return r"""@abstract class_name Damageable
extends Node

@abstract func apply_damage(p_payload: DamagePayload) -> float
@abstract func is_alive() -> bool
@abstract func get_team_id() -> int
@abstract func get_entity_id() -> StringName
"""

static func _src_stat_src() -> String:
	return r"""@abstract class_name StatSource
extends RefCounted

@abstract func collect_modifiers(p_out_mods: Array[StatModifier]) -> void
"""

static func _src_interactable() -> String:
	return r"""@abstract class_name Interactable
extends Node

@abstract func can_interact(p_interactor: Node) -> bool
@abstract func get_prompt_key() -> StringName
@abstract func interact(p_interactor: Node) -> void
"""

static func _src_dmg_payload() -> String:
	return r"""class_name DamagePayload
extends RefCounted

var attacker_id: StringName = &""
var attacker_team: int = 0
var skill_id: StringName = &""
var raw_attack: float = 0.0
var multiplier: float = 1.0
var crit_chance: float = 0.05
var crit_multiplier: float = 1.5
var hit_position: Vector3 = Vector3.ZERO
var knockback_dir: Vector3 = Vector3.ZERO
var knockback_force: float = 4.0
var status_effect_id: StringName = &""
"""

static func _src_stat_mod() -> String:
	return r"""class_name StatModifier
extends RefCounted

enum Op {
	FLAT = 0,
	PCT_ADD = 1,
	MULT = 2,
}

var stat_id: StringName = &""
var operation: Op = Op.FLAT
var value: float = 0.0
var source_tag: StringName = &""

static func create(p_stat_id: StringName, p_op: Op, p_val: float, p_source: StringName = &"") -> StatModifier:
	var mod: StatModifier = StatModifier.new()
	mod.stat_id = p_stat_id
	mod.operation = p_op
	mod.value = p_val
	mod.source_tag = p_source
	return mod
"""

static func _src_cell_coord() -> String:
	return r"""class_name CellCoord
extends RefCounted

var x: int = 0
var z: int = 0

func _init(p_x: int = 0, p_z: int = 0) -> void:
	x = p_x
	z = p_z

func key() -> StringName:
	return StringName("%d_%d" % [x, z])

func equals(p_other: CellCoord) -> bool:
	return p_other != null and p_other.x == x and p_other.z == z
"""

static func _src_def_combat() -> String:
	return r"""class_name CombatDef
extends RefCounted

var defense_constant: float = 100.0
var min_damage: float = 1.0
var default_hitstop_sec: float = 0.055
var dodge_invuln_sec: float = 0.35
var dodge_stamina_cost: float = 20.0
var input_buffer_sec: float = 0.16
var coyote_time_sec: float = 0.12
"""

static func _src_def_skill() -> String:
	return r"""class_name SkillDef
extends RefCounted

var id: StringName = &""
var name_key: StringName = &""
var multiplier: float = 1.0
var cooldown_sec: float = 1.0
var cast_sec: float = 0.35
var hit_start_sec: float = 0.12
var hit_end_sec: float = 0.28
var qi_cost: float = 0.0
var knockback_force: float = 5.0
var hitstop_sec: float = 0.05
var vfx_id: StringName = &""
var sfx_id: StringName = &""
var status_id: StringName = &""
"""

static func _src_def_enemy() -> String:
	return r"""class_name EnemyDef
extends RefCounted

var id: StringName = &""
var name_key: StringName = &""
var actor_id: StringName = &""
var is_boss: bool = false
var max_hp: float = 100.0
var attack: float = 14.0
var defense: float = 8.0
var move_speed: float = 4.5
var aggro_range: float = 16.0
var attack_range: float = 2.2
var xp_reward: float = 35.0
var loot_table_id: StringName = &""
var primary_skill_id: StringName = &""
"""

static func _src_def_item() -> String:
	return r"""class_name ItemDef
extends RefCounted

var id: StringName = &""
var name_key: StringName = &""
var category: StringName = &"material"
var max_stack: int = 99
var heal_hp: float = 0.0
var grant_qi: float = 0.0
var attack_bonus: float = 0.0
var defense_bonus: float = 0.0
var equip_slot: StringName = &""
var icon_id: StringName = &""
"""

static func _src_def_realm() -> String:
	return r"""class_name RealmDef
extends RefCounted

var id: StringName = &""
var tier: int = 1
var name_key: StringName = &""
var required_qi: float = 100.0
var hp_bonus: float = 0.0
var attack_bonus: float = 0.0
var defense_bonus: float = 0.0
"""

static func _src_def_quest() -> String:
	return r"""class_name QuestDef
extends RefCounted

var id: StringName = &""
var title_key: StringName = &""
var target_enemy_id: StringName = &""
var required_count: int = 1
var reward_qi: float = 50.0
var reward_item_id: StringName = &""
var reward_item_count: int = 1
"""

static func _src_def_status_fx() -> String:
	return r"""class_name StatusEffectDef
extends RefCounted

var id: StringName = &""
var duration_sec: float = 3.0
var tick_interval_sec: float = 1.0
var damage_per_tick: float = 5.0
var speed_multiplier: float = 1.0
var attack_multiplier: float = 1.0
"""

static func _src_catalog() -> String:
	return r"""class_name DomainCatalog
extends RefCounted

var combat: CombatDef = CombatDef.new()
var skills: Dictionary[StringName, SkillDef] = {}
var enemies: Dictionary[StringName, EnemyDef] = {}
var items: Dictionary[StringName, ItemDef] = {}
var realms: Array[RealmDef] = []
var quests: Dictionary[StringName, QuestDef] = {}
var status_effects: Dictionary[StringName, StatusEffectDef] = {}
var actors: Dictionary[StringName, String] = {}
var vfx_configs: Dictionary[StringName, Dictionary] = {}
var sfx_configs: Dictionary[StringName, Dictionary] = {}
var icon_paths: Dictionary[StringName, String] = {}
var loot_tables: Dictionary[StringName, Array] = {}
var dialogues: Dictionary[StringName, Dictionary] = {}
var physics_layers: Dictionary[StringName, int] = {}
var vfx_tiers: Dictionary[StringName, Dictionary] = {}
var world_regions: Dictionary[StringName, Dictionary] = {}

static func build_from_store(p_store: DataStore) -> Result:
	if p_store == null or not p_store.is_loaded():
		return Result.err(&"DATA_STORE_NOT_READY", "DataStore must be loaded before building DomainCatalog")
	var cat: DomainCatalog = DomainCatalog.new()
	cat._parse_combat(p_store.get_table(&"balance_combat"))
	cat._parse_skills(p_store.get_table(&"catalog_skills"))
	cat._parse_enemies(p_store.get_table(&"catalog_enemies"))
	cat._parse_items(p_store.get_table(&"catalog_items"))
	cat._parse_realms(p_store.get_table(&"catalog_realms"))
	cat._parse_quests(p_store.get_table(&"catalog_quests"))
	cat._parse_status_effects(p_store.get_table(&"catalog_status_effects"))
	cat._parse_loot_tables(p_store.get_table(&"catalog_loot_tables"))
	cat._parse_dialogues(p_store.get_table(&"dialogue_elder_intro"))
	cat._parse_actors(p_store.get_table(&"registry_actors"))
	cat._parse_vfx(p_store.get_table(&"registry_visual_effects"))
	cat._parse_sfx(p_store.get_table(&"registry_sound_effects"))
	cat._parse_icons(p_store.get_table(&"registry_icons"))
	cat._parse_world_regions(p_store.get_table(&"world_regions"))
	cat._parse_physics_layers()
	cat._parse_vfx_tiers()
	return Result.ok(cat)

func get_skill(p_id: StringName) -> SkillDef:
	return skills[p_id] if skills.has(p_id) else null

func get_enemy(p_id: StringName) -> EnemyDef:
	return enemies[p_id] if enemies.has(p_id) else null

func get_item(p_id: StringName) -> ItemDef:
	return items[p_id] if items.has(p_id) else null

func get_quest(p_id: StringName) -> QuestDef:
	return quests[p_id] if quests.has(p_id) else null

func get_status_effect(p_id: StringName) -> StatusEffectDef:
	return status_effects[p_id] if status_effects.has(p_id) else null

func get_realm_by_tier(p_tier: int) -> RealmDef:
	for realm_def: RealmDef in realms:
		if realm_def.tier == p_tier:
			return realm_def
	return null

func get_actor_scene_path(p_actor_id: StringName) -> String:
	return actors[p_actor_id] if actors.has(p_actor_id) else ""

func get_vfx_config(p_vfx_id: StringName) -> Dictionary:
	return vfx_configs[p_vfx_id] if vfx_configs.has(p_vfx_id) else {}

func get_sfx_config(p_sfx_id: StringName) -> Dictionary:
	return sfx_configs[p_sfx_id] if sfx_configs.has(p_sfx_id) else {}

func get_icon_path(p_icon_id: StringName) -> String:
	return icon_paths[p_icon_id] if icon_paths.has(p_icon_id) else ""

func get_loot_entries(p_table_id: StringName) -> Array:
	return loot_tables[p_table_id] if loot_tables.has(p_table_id) else []

func get_dialogue(p_dialogue_id: StringName) -> Dictionary:
	return dialogues[p_dialogue_id] if dialogues.has(p_dialogue_id) else {}

func physics_bit_mask(p_layer_name: StringName) -> int:
	if not physics_layers.has(p_layer_name):
		return 0
	var bit_index: int = physics_layers[p_layer_name]
	return 1 << (bit_index - 1)

func physics_combined_mask(p_layer_names: Array[StringName]) -> int:
	var combined: int = 0
	for l_name: StringName in p_layer_names:
		combined |= physics_bit_mask(l_name)
	return combined

func get_tier_budget(p_tier_id: StringName) -> Dictionary:
	return vfx_tiers[p_tier_id] if vfx_tiers.has(p_tier_id) else {}

func _parse_combat(p_tbl: Dictionary) -> void:
	combat.defense_constant = Validation.read_float(p_tbl, "defense_constant", 100.0)
	combat.min_damage = Validation.read_float(p_tbl, "min_damage", 1.0)
	combat.default_hitstop_sec = Validation.read_float(p_tbl, "default_hitstop_sec", 0.055)
	combat.dodge_invuln_sec = Validation.read_float(p_tbl, "dodge_invuln_sec", 0.35)
	combat.dodge_stamina_cost = Validation.read_float(p_tbl, "dodge_stamina_cost", 20.0)
	combat.input_buffer_sec = Validation.read_float(p_tbl, "input_buffer_sec", 0.16)
	combat.coyote_time_sec = Validation.read_float(p_tbl, "coyote_time_sec", 0.12)

func _parse_skills(p_tbl: Dictionary) -> void:
	var list_arr: Array = Validation.read_array(p_tbl, "skills")
	for raw_item: Variant in list_arr:
		if not (raw_item is Dictionary):
			continue
		var d: Dictionary = raw_item
		var dto: SkillDef = SkillDef.new()
		dto.id = StringName(Validation.read_str(d, "id"))
		dto.name_key = StringName(Validation.read_str(d, "name_key"))
		dto.multiplier = Validation.read_float(d, "multiplier", 1.0)
		dto.cooldown_sec = Validation.read_float(d, "cooldown_sec", 1.0)
		dto.cast_sec = Validation.read_float(d, "cast_sec", 0.35)
		dto.hit_start_sec = Validation.read_float(d, "hit_start_sec", 0.12)
		dto.hit_end_sec = Validation.read_float(d, "hit_end_sec", 0.28)
		dto.qi_cost = Validation.read_float(d, "qi_cost", 0.0)
		dto.knockback_force = Validation.read_float(d, "knockback_force", 5.0)
		dto.hitstop_sec = Validation.read_float(d, "hitstop_sec", 0.05)
		dto.vfx_id = StringName(Validation.read_str(d, "vfx_id"))
		dto.sfx_id = StringName(Validation.read_str(d, "sfx_id"))
		dto.status_id = StringName(Validation.read_str(d, "status_id"))
		skills[dto.id] = dto

func _parse_enemies(p_tbl: Dictionary) -> void:
	var list_arr: Array = Validation.read_array(p_tbl, "enemies")
	for raw_item: Variant in list_arr:
		if not (raw_item is Dictionary):
			continue
		var d: Dictionary = raw_item
		var dto: EnemyDef = EnemyDef.new()
		dto.id = StringName(Validation.read_str(d, "id"))
		dto.name_key = StringName(Validation.read_str(d, "name_key"))
		dto.actor_id = StringName(Validation.read_str(d, "actor_id"))
		dto.is_boss = Validation.read_bool(d, "is_boss", false)
		dto.max_hp = Validation.read_float(d, "max_hp", 100.0)
		dto.attack = Validation.read_float(d, "attack", 14.0)
		dto.defense = Validation.read_float(d, "defense", 8.0)
		dto.move_speed = Validation.read_float(d, "move_speed", 4.5)
		dto.aggro_range = Validation.read_float(d, "aggro_range", 16.0)
		dto.attack_range = Validation.read_float(d, "attack_range", 2.2)
		dto.xp_reward = Validation.read_float(d, "xp_reward", 35.0)
		dto.loot_table_id = StringName(Validation.read_str(d, "loot_table_id"))
		dto.primary_skill_id = StringName(Validation.read_str(d, "primary_skill_id"))
		enemies[dto.id] = dto

func _parse_items(p_tbl: Dictionary) -> void:
	var list_arr: Array = Validation.read_array(p_tbl, "items")
	for raw_item: Variant in list_arr:
		if not (raw_item is Dictionary):
			continue
		var d: Dictionary = raw_item
		var dto: ItemDef = ItemDef.new()
		dto.id = StringName(Validation.read_str(d, "id"))
		dto.name_key = StringName(Validation.read_str(d, "name_key"))
		dto.category = StringName(Validation.read_str(d, "category", "material"))
		dto.max_stack = Validation.read_int(d, "max_stack", 99)
		dto.heal_hp = Validation.read_float(d, "heal_hp", 0.0)
		dto.grant_qi = Validation.read_float(d, "grant_qi", 0.0)
		dto.attack_bonus = Validation.read_float(d, "attack_bonus", 0.0)
		dto.defense_bonus = Validation.read_float(d, "defense_bonus", 0.0)
		dto.equip_slot = StringName(Validation.read_str(d, "equip_slot"))
		dto.icon_id = StringName(Validation.read_str(d, "icon_id"))
		items[dto.id] = dto

func _parse_realms(p_tbl: Dictionary) -> void:
	var list_arr: Array = Validation.read_array(p_tbl, "realms")
	for raw_item: Variant in list_arr:
		if not (raw_item is Dictionary):
			continue
		var d: Dictionary = raw_item
		var dto: RealmDef = RealmDef.new()
		dto.id = StringName(Validation.read_str(d, "id"))
		dto.tier = Validation.read_int(d, "tier", 1)
		dto.name_key = StringName(Validation.read_str(d, "name_key"))
		dto.required_qi = Validation.read_float(d, "required_qi", 100.0)
		dto.hp_bonus = Validation.read_float(d, "hp_bonus", 0.0)
		dto.attack_bonus = Validation.read_float(d, "attack_bonus", 0.0)
		dto.defense_bonus = Validation.read_float(d, "defense_bonus", 0.0)
		realms.append(dto)

func _parse_quests(p_tbl: Dictionary) -> void:
	var list_arr: Array = Validation.read_array(p_tbl, "quests")
	for raw_item: Variant in list_arr:
		if not (raw_item is Dictionary):
			continue
		var d: Dictionary = raw_item
		var dto: QuestDef = QuestDef.new()
		dto.id = StringName(Validation.read_str(d, "id"))
		dto.title_key = StringName(Validation.read_str(d, "title_key"))
		dto.target_enemy_id = StringName(Validation.read_str(d, "target_enemy_id"))
		dto.required_count = Validation.read_int(d, "required_count", 1)
		dto.reward_qi = Validation.read_float(d, "reward_qi", 50.0)
		dto.reward_item_id = StringName(Validation.read_str(d, "reward_item_id"))
		dto.reward_item_count = Validation.read_int(d, "reward_item_count", 1)
		quests[dto.id] = dto

func _parse_status_effects(p_tbl: Dictionary) -> void:
	var list_arr: Array = Validation.read_array(p_tbl, "status_effects")
	for raw_item: Variant in list_arr:
		if not (raw_item is Dictionary):
			continue
		var d: Dictionary = raw_item
		var dto: StatusEffectDef = StatusEffectDef.new()
		dto.id = StringName(Validation.read_str(d, "id"))
		dto.duration_sec = Validation.read_float(d, "duration_sec", 3.0)
		dto.tick_interval_sec = Validation.read_float(d, "tick_interval_sec", 1.0)
		dto.damage_per_tick = Validation.read_float(d, "damage_per_tick", 5.0)
		dto.speed_multiplier = Validation.read_float(d, "speed_multiplier", 1.0)
		dto.attack_multiplier = Validation.read_float(d, "attack_multiplier", 1.0)
		status_effects[dto.id] = dto

func _parse_loot_tables(p_tbl: Dictionary) -> void:
	var tbls: Dictionary = Validation.read_dict(p_tbl, "loot_tables")
	for raw_k: Variant in tbls.keys():
		var k_str: String = str(raw_k)
		loot_tables[StringName(k_str)] = Validation.read_array(tbls, k_str)

func _parse_dialogues(p_tbl: Dictionary) -> void:
	var d_id: String = Validation.read_str(p_tbl, "id")
	if not d_id.is_empty():
		dialogues[StringName(d_id)] = p_tbl

func _parse_actors(p_tbl: Dictionary) -> void:
	var list_arr: Array = Validation.read_array(p_tbl, "actors")
	for raw_item: Variant in list_arr:
		if raw_item is Dictionary:
			var d: Dictionary = raw_item
			actors[StringName(Validation.read_str(d, "id"))] = Validation.read_str(d, "scene_path")

func _parse_vfx(p_tbl: Dictionary) -> void:
	var list_arr: Array = Validation.read_array(p_tbl, "visual_effects")
	for raw_item: Variant in list_arr:
		if raw_item is Dictionary:
			var d: Dictionary = raw_item
			vfx_configs[StringName(Validation.read_str(d, "id"))] = d

func _parse_sfx(p_tbl: Dictionary) -> void:
	var list_arr: Array = Validation.read_array(p_tbl, "sound_effects")
	for raw_item: Variant in list_arr:
		if raw_item is Dictionary:
			var d: Dictionary = raw_item
			sfx_configs[StringName(Validation.read_str(d, "id"))] = d

func _parse_icons(p_tbl: Dictionary) -> void:
	var list_arr: Array = Validation.read_array(p_tbl, "icons")
	for raw_item: Variant in list_arr:
		if raw_item is Dictionary:
			var d: Dictionary = raw_item
			icon_paths[StringName(Validation.read_str(d, "id"))] = Validation.read_str(d, "path")

func _parse_world_regions(p_tbl: Dictionary) -> void:
	var reg_list: Array = Validation.read_array(p_tbl, "regions")
	for raw_item: Variant in reg_list:
		if raw_item is Dictionary:
			var d: Dictionary = raw_item
			world_regions[StringName(Validation.read_str(d, "id"))] = d

func _parse_physics_layers() -> void:
	var parsed: Dictionary = _load_raw_json("res://configuration/physics/layers.json")
	var layers_dict: Dictionary = Validation.read_dict(parsed, "layers")
	for raw_k: Variant in layers_dict.keys():
		var k_str: String = str(raw_k)
		physics_layers[StringName(k_str)] = Validation.read_int(layers_dict, k_str, 1)

func _parse_vfx_tiers() -> void:
	var parsed: Dictionary = _load_raw_json("res://configuration/rendering/tiers.json")
	var tiers_dict: Dictionary = Validation.read_dict(parsed, "tiers")
	for raw_k: Variant in tiers_dict.keys():
		var k_str: String = str(raw_k)
		vfx_tiers[StringName(k_str)] = Validation.read_dict(tiers_dict, k_str)

func _load_raw_json(p_path: String) -> Dictionary:
	if not FileAccess.file_exists(p_path):
		return {}
	var fh: FileAccess = FileAccess.open(p_path, FileAccess.READ)
	if fh == null:
		return {}
	var parsed: Variant = JSON.parse_string(fh.get_as_text())
	fh.close()
	if parsed is Dictionary:
		var out_d: Dictionary = parsed
		return out_d
	return {}
"""

static func _src_evt_base() -> String:
	return r"""class_name DomainEvent
extends RefCounted

var timestamp_msec: int = 0

func _init() -> void:
	timestamp_msec = Time.get_ticks_msec()
"""

static func _src_evt_hit_landed() -> String:
	return r"""class_name HitLandedEvent
extends DomainEvent

var attacker_id: StringName = &""
var victim_id: StringName = &""
var damage: float = 0.0
var is_crit: bool = false
var is_kill: bool = false
var hit_position: Vector3 = Vector3.ZERO
var skill_id: StringName = &""
var vfx_id: StringName = &""
var sfx_id: StringName = &""
var hitstop_sec: float = 0.0
"""

static func _src_evt_entity_defeated() -> String:
	return r"""class_name EntityDefeatedEvent
extends DomainEvent

var entity_id: StringName = &""
var def_id: StringName = &""
var killer_id: StringName = &""
var team_id: int = 0
var world_position: Vector3 = Vector3.ZERO
var xp_reward: float = 0.0
var loot_table_id: StringName = &""
"""

static func _src_evt_item_granted() -> String:
	return r"""class_name ItemGrantedEvent
extends DomainEvent

var recipient_id: StringName = &""
var item_id: StringName = &""
var quantity: int = 0
"""

static func _src_evt_realm_brkthr() -> String:
	return r"""class_name RealmBreakthroughEvent
extends DomainEvent

var entity_id: StringName = &""
var old_tier: int = 1
var new_tier: int = 2
var realm_id: StringName = &""
"""

static func _src_evt_quest_prog() -> String:
	return r"""class_name QuestProgressedEvent
extends DomainEvent

var quest_id: StringName = &""
var current_count: int = 0
var required_count: int = 1
var completed: bool = false
"""

static func _src_evt_region_chg() -> String:
	return r"""class_name RegionChangedEvent
extends DomainEvent

var region_id: StringName = &""
var music_id: StringName = &""
var biome_id: StringName = &""
var weather_id: StringName = &""
"""

static func _src_evt_camera_impulse() -> String:
	return r"""class_name CameraImpulseEvent
extends DomainEvent

var trauma: float = 0.25
var direction: Vector3 = Vector3.ZERO
var source_position: Vector3 = Vector3.ZERO
"""

static func _src_evt_camera_mode() -> String:
	return r"""class_name CameraModeEvent
extends DomainEvent

var mode_id: StringName = &"third_person"
var shoulder_side: float = 1.0
var lock_target_path: NodePath = NodePath()
"""

static func _src_evt_env_exposure() -> String:
	return r"""class_name EnvironmentExposureEvent
extends DomainEvent

var wetness_target: float = 0.0
var wind_direction: Vector3 = Vector3(0.8, 0.0, 0.6)
"""

static func _src_evt_ns() -> String:
	return r"""class_name Events
extends RefCounted

const HIT_LANDED: StringName = &"hit_landed"
const ENTITY_DEFEATED: StringName = &"entity_defeated"
const ITEM_GRANTED: StringName = &"item_granted"
const REALM_BREAKTHROUGH: StringName = &"realm_breakthrough"
const QUEST_PROGRESSED: StringName = &"quest_progressed"
const REGION_CHANGED: StringName = &"region_changed"
const CAMERA_IMPULSE: StringName = &"camera_impulse"
const CAMERA_MODE_CHANGED: StringName = &"camera_mode_changed"
const ENVIRONMENT_EXPOSURE_CHANGED: StringName = &"environment_exposure_changed"
const DIALOGUE_STARTED: StringName = &"dialogue_started"
const DIALOGUE_ENDED: StringName = &"dialogue_ended"
"""
```

`tools/p2_layer2_primitives.gd`
```gdscript
@tool
class_name AoiverseP2Layer2Primitives
extends EditorScript

func _run() -> void:
	var err: Error = execute("res://")
	if err != OK:
		push_error("P2 Layer2 Primitives build failed: %s" % error_string(err))
		return
	AoiverseP1Project._rescan_editor()
	print("[AOIVERSE] P2 Layer 2 Primitives completed.")

static func execute(p_root: String = "res://") -> Error:
	var files: Dictionary[String, String] = {
		"domain/systems/attributes/stat_block.gd": _src_stat_block(),
		"domain/systems/attributes/health_comp.gd": _src_health_comp(),
		"domain/systems/locomotion/motor.gd": _src_motor(),
		"domain/systems/locomotion/knockback.gd": _src_knockback(),
		"domain/systems/combat/dmg_math.gd": _src_dmg_math(),
		"domain/systems/combat/hitbox.gd": _src_hitbox(),
		"domain/systems/combat/hurtbox.gd": _src_hurtbox(),
		"domain/systems/combat/skill_runner.gd": _src_skill_runner(),
		"domain/systems/combat/status_runner.gd": _src_status_runner(),
		"domain/systems/navigation/service.gd": _src_nav_service(),
		"domain/systems/world/streamer.gd": _src_world_streamer(),
	}
	for rel_path: String in files:
		var err: Error = AoiverseP1Project._write_text(p_root, rel_path, files[rel_path])
		if err != OK:
			return err
	return OK

static func _src_stat_block() -> String:
	return r"""class_name StatBlock
extends RefCounted

var _base_stats: Dictionary[StringName, float] = {
	&"max_hp": 120.0,
	&"max_qi": 100.0,
	&"max_stamina": 100.0,
	&"attack": 18.0,
	&"defense": 10.0,
	&"move_speed": 6.5,
	&"crit_chance": 0.10,
	&"crit_multiplier": 1.6,
}
var _sources: Array[StatSource] = []
var _cached_stats: Dictionary[StringName, float] = {}
var _dirty: bool = true

func set_base_stat(p_stat_id: StringName, p_value: float) -> void:
	_base_stats[p_stat_id] = p_value
	_dirty = true

func get_base_stat(p_stat_id: StringName) -> float:
	return _base_stats[p_stat_id] if _base_stats.has(p_stat_id) else 0.0

func register_source(p_source: StatSource) -> void:
	if p_source != null and not _sources.has(p_source):
		_sources.append(p_source)
		_dirty = true

func unregister_source(p_source: StatSource) -> void:
	var idx: int = _sources.find(p_source)
	if idx >= 0:
		_sources.remove_at(idx)
		_dirty = true

func mark_dirty() -> void:
	_dirty = true

func get_stat(p_stat_id: StringName) -> float:
	if _dirty:
		_recompute()
	return _cached_stats[p_stat_id] if _cached_stats.has(p_stat_id) else 0.0

func _recompute() -> void:
	var collected: Array[StatModifier] = []
	for src: StatSource in _sources:
		if src != null:
			src.collect_modifiers(collected)

	var flat_map: Dictionary[StringName, float] = {}
	var pct_map: Dictionary[StringName, float] = {}
	var mult_map: Dictionary[StringName, float] = {}

	for mod: StatModifier in collected:
		if mod == null:
			continue
		if mod.operation == StatModifier.Op.FLAT:
			flat_map[mod.stat_id] = (flat_map[mod.stat_id] if flat_map.has(mod.stat_id) else 0.0) + mod.value
		elif mod.operation == StatModifier.Op.PCT_ADD:
			pct_map[mod.stat_id] = (pct_map[mod.stat_id] if pct_map.has(mod.stat_id) else 0.0) + mod.value
		elif mod.operation == StatModifier.Op.MULT:
			var cur_m: float = mult_map[mod.stat_id] if mult_map.has(mod.stat_id) else 1.0
			mult_map[mod.stat_id] = cur_m * mod.value

	_cached_stats.clear()
	for stat_key: StringName in _base_stats.keys():
		var base_v: float = _base_stats[stat_key]
		var flat_v: float = flat_map[stat_key] if flat_map.has(stat_key) else 0.0
		var pct_v: float = pct_map[stat_key] if pct_map.has(stat_key) else 0.0
		var mult_v: float = mult_map[stat_key] if mult_map.has(stat_key) else 1.0
		_cached_stats[stat_key] = (base_v + flat_v) * (1.0 + pct_v) * mult_v
	_dirty = false
"""

static func _src_health_comp() -> String:
	return r"""class_name HealthComponent
extends Damageable

signal health_changed(p_current_hp: float, p_max_hp: float)
signal died(p_attacker_id: StringName)

var _entity_id: StringName = &"hero"
var _def_id: StringName = &"hero"
var _team_id: int = 0
var _stats: StatBlock = null
var _combat_def: CombatDef = CombatDef.new()
var _event_bus: EventBus = null
var _rng: DeterministicRng = null
var _current_hp: float = 120.0
var _current_qi: float = 100.0
var _current_stamina: float = 100.0
var _invuln_remaining: float = 0.0
var _xp_reward: float = 0.0
var _loot_table_id: StringName = &""

func setup(p_entity_id: StringName, p_def_id: StringName, p_team_id: int, p_stats: StatBlock, p_combat_def: CombatDef, p_bus: EventBus, p_rng: DeterministicRng) -> void:
	_entity_id = p_entity_id
	_def_id = p_def_id
	_team_id = p_team_id
	_stats = p_stats
	if p_combat_def != null:
		_combat_def = p_combat_def
	_event_bus = p_bus
	_rng = p_rng
	_current_hp = get_max_hp()
	_current_qi = get_max_qi()
	_current_stamina = get_max_stamina()
	health_changed.emit(_current_hp, get_max_hp())

func set_reward_meta(p_xp_reward: float, p_loot_table_id: StringName) -> void:
	_xp_reward = p_xp_reward
	_loot_table_id = p_loot_table_id

func tick_timers(p_delta: float) -> void:
	if _invuln_remaining > 0.0:
		_invuln_remaining = maxf(0.0, _invuln_remaining - p_delta)
	_current_stamina = minf(get_max_stamina(), _current_stamina + 18.0 * p_delta)

func set_invulnerable(p_seconds: float) -> void:
	_invuln_remaining = maxf(_invuln_remaining, p_seconds)

func apply_damage(p_payload: DamagePayload) -> float:
	if not is_alive() or p_payload == null:
		return 0.0
	if p_payload.attacker_team == _team_id:
		return 0.0
	if _invuln_remaining > 0.0:
		return 0.0

	var defense_val: float = _stats.get_stat(&"defense") if _stats != null else 10.0
	var dmg_res: DamageMath.ComputedDamage = DamageMath.compute(p_payload, defense_val, _combat_def, _rng)
	_current_hp = maxf(0.0, _current_hp - dmg_res.amount)
	health_changed.emit(_current_hp, get_max_hp())

	var is_kill: bool = _current_hp <= 0.0
	if _event_bus != null:
		var hit_evt: HitLandedEvent = HitLandedEvent.new()
		hit_evt.attacker_id = p_payload.attacker_id
		hit_evt.victim_id = _entity_id
		hit_evt.damage = dmg_res.amount
		hit_evt.is_crit = dmg_res.is_crit
		hit_evt.is_kill = is_kill
		hit_evt.hit_position = p_payload.hit_position
		hit_evt.skill_id = p_payload.skill_id
		_event_bus.publish(Events.HIT_LANDED, hit_evt)

	if is_kill:
		died.emit(p_payload.attacker_id)
		if _event_bus != null:
			var def_evt: EntityDefeatedEvent = EntityDefeatedEvent.new()
			def_evt.entity_id = _entity_id
			def_evt.def_id = _def_id
			def_evt.killer_id = p_payload.attacker_id
			def_evt.team_id = _team_id
			def_evt.world_position = p_payload.hit_position
			def_evt.xp_reward = _xp_reward
			def_evt.loot_table_id = _loot_table_id
			_event_bus.publish(Events.ENTITY_DEFEATED, def_evt)
	return dmg_res.amount

func heal(p_amount: float) -> void:
	if not is_alive() or p_amount <= 0.0:
		return
	_current_hp = minf(get_max_hp(), _current_hp + p_amount)
	health_changed.emit(_current_hp, get_max_hp())

func consume_qi(p_amount: float) -> bool:
	if p_amount <= 0.0:
		return true
	if _current_qi < p_amount:
		return false
	_current_qi -= p_amount
	return true

func restore_qi(p_amount: float) -> void:
	_current_qi = minf(get_max_qi(), _current_qi + maxf(0.0, p_amount))

func consume_stamina(p_amount: float) -> bool:
	if p_amount <= 0.0:
		return true
	if _current_stamina < p_amount:
		return false
	_current_stamina -= p_amount
	return true

func get_hp() -> float:
	return _current_hp

func get_max_hp() -> float:
	return maxf(1.0, _stats.get_stat(&"max_hp")) if _stats != null else 100.0

func get_qi() -> float:
	return _current_qi

func get_max_qi() -> float:
	return maxf(1.0, _stats.get_stat(&"max_qi")) if _stats != null else 100.0

func get_stamina() -> float:
	return _current_stamina

func get_max_stamina() -> float:
	return maxf(1.0, _stats.get_stat(&"max_stamina")) if _stats != null else 100.0

func set_hp_direct(p_hp: float) -> void:
	_current_hp = clampf(p_hp, 0.0, get_max_hp())
	health_changed.emit(_current_hp, get_max_hp())

func is_alive() -> bool:
	return _current_hp > 0.0

func get_team_id() -> int:
	return _team_id

func get_entity_id() -> StringName:
	return _entity_id
"""

static func _src_motor() -> String:
	return r"""class_name LocomotionMotor
extends RefCounted

var _body: CharacterBody3D = null
var _gravity: float = 24.0
var _acceleration: float = 36.0
var _friction: float = 28.0
var _turn_speed: float = 12.0
var _coyote_remaining: float = 0.0

func setup(p_body: CharacterBody3D) -> void:
	_body = p_body

func step(p_wish_dir: Vector3, p_speed: float, p_external_vel: Vector3, p_delta: float, p_coyote_window: float = 0.12) -> void:
	if _body == null or p_delta <= 0.0:
		return
	var flat_dir: Vector3 = Vector3(p_wish_dir.x, 0.0, p_wish_dir.z)
	if flat_dir.length_squared() > 0.0001:
		flat_dir = flat_dir.normalized()

	var vel: Vector3 = _body.velocity
	var horiz: Vector3 = Vector3(vel.x, 0.0, vel.z)
	var target_horiz: Vector3 = flat_dir * p_speed + Vector3(p_external_vel.x, 0.0, p_external_vel.z)

	if flat_dir.length_squared() > 0.0001:
		horiz = horiz.move_toward(target_horiz, _acceleration * p_delta)
		var target_yaw: float = atan2(flat_dir.x, flat_dir.z)
		_body.rotation.y = lerp_angle(_body.rotation.y, target_yaw, clampf(_turn_speed * p_delta, 0.0, 1.0))
	else:
		horiz = horiz.move_toward(Vector3(p_external_vel.x, 0.0, p_external_vel.z), _friction * p_delta)

	if _body.is_on_floor():
		_coyote_remaining = p_coyote_window
		if vel.y < 0.0:
			vel.y = -0.5
	else:
		_coyote_remaining = maxf(0.0, _coyote_remaining - p_delta)
		vel.y -= _gravity * p_delta

	_body.velocity = Vector3(horiz.x, vel.y, horiz.z)
	_body.move_and_slide()

func can_coyote_action() -> bool:
	return _body != null and (_body.is_on_floor() or _coyote_remaining > 0.0)
"""

static func _src_knockback() -> String:
	return r"""class_name KnockbackSolver
extends RefCounted

var _velocity: Vector3 = Vector3.ZERO
var _decay: float = 18.0

func apply_impulse(p_dir: Vector3, p_force: float) -> void:
	var flat: Vector3 = Vector3(p_dir.x, 0.0, p_dir.z)
	if flat.length_squared() > 0.0001:
		_velocity += flat.normalized() * p_force

func step(p_delta: float) -> Vector3:
	_velocity = _velocity.move_toward(Vector3.ZERO, _decay * p_delta)
	return _velocity
"""

static func _src_dmg_math() -> String:
	return r"""class_name DamageMath
extends RefCounted

class ComputedDamage extends RefCounted:
	var amount: float = 0.0
	var is_crit: bool = false

static func compute(p_payload: DamagePayload, p_target_defense: float, p_combat_def: CombatDef, p_rng: DeterministicRng) -> ComputedDamage:
	var out: ComputedDamage = ComputedDamage.new()
	if p_payload == null:
		return out
	var def_k: float = p_combat_def.defense_constant if p_combat_def != null else 100.0
	var min_dmg: float = p_combat_def.min_damage if p_combat_def != null else 1.0
	var mitigation: float = def_k / (def_k + maxf(0.0, p_target_defense))
	var base_dmg: float = p_payload.raw_attack * p_payload.multiplier * mitigation

	var rolled_crit: bool = false
	if p_rng != null:
		rolled_crit = p_rng.chance(clampf(p_payload.crit_chance, 0.0, 1.0))
	if rolled_crit:
		base_dmg *= maxf(1.0, p_payload.crit_multiplier)
	out.is_crit = rolled_crit
	out.amount = maxf(min_dmg, base_dmg)
	return out
"""

static func _src_hitbox() -> String:
	return r"""class_name HitboxVolume
extends Area3D

signal target_hit(p_hurtbox: HurtboxVolume, p_damage_dealt: float)

var _active: bool = false
var _payload: DamagePayload = null
var _already_hit: Dictionary[int, bool] = {}

func _ready() -> void:
	monitoring = false
	monitorable = false
	area_entered.connect(_on_area_entered)

func configure_layers(p_layer_mask: int, p_target_hurtbox_mask: int) -> void:
	collision_layer = p_layer_mask
	collision_mask = p_target_hurtbox_mask

func activate(p_payload: DamagePayload) -> void:
	_payload = p_payload
	_already_hit.clear()
	_active = true
	monitoring = true

func deactivate() -> void:
	_active = false
	monitoring = false
	_already_hit.clear()
	_payload = null

func _on_area_entered(p_area: Area3D) -> void:
	if not _active or _payload == null:
		return
	if not (p_area is HurtboxVolume):
		return
	var hurtbox: HurtboxVolume = p_area
	var target_id: int = hurtbox.get_target_instance_id()
	if target_id == 0 or _already_hit.has(target_id):
		return
	_already_hit[target_id] = true
	_payload.hit_position = hurtbox.global_position
	var dealt: float = hurtbox.receive_hit(_payload)
	if dealt > 0.0:
		target_hit.emit(hurtbox, dealt)
"""

static func _src_hurtbox() -> String:
	return r"""class_name HurtboxVolume
extends Area3D

var _damageable: Damageable = null

func setup(p_damageable: Damageable, p_layer_mask: int) -> void:
	_damageable = p_damageable
	collision_layer = p_layer_mask
	collision_mask = 0
	monitoring = false
	monitorable = true

func get_target_instance_id() -> int:
	return _damageable.get_instance_id() if _damageable != null else 0

func receive_hit(p_payload: DamagePayload) -> float:
	if _damageable == null:
		return 0.0
	return _damageable.apply_damage(p_payload)
"""

static func _src_skill_runner() -> String:
	return r"""class_name SkillRunner
extends RefCounted

var _entity_id: StringName = &""
var _team_id: int = 0
var _owner_node: Node3D = null
var _stats: StatBlock = null
var _health: HealthComponent = null
var _hitbox: HitboxVolume = null
var _catalog: DomainCatalog = null
var _event_bus: EventBus = null
var _clock: GameClock = null

var _cooldowns: Dictionary[StringName, float] = {}
var _active_skill: SkillDef = null
var _cast_elapsed: float = 0.0
var _hitbox_open: bool = false

func setup(p_entity_id: StringName, p_team_id: int, p_owner: Node3D, p_stats: StatBlock, p_health: HealthComponent, p_hitbox: HitboxVolume, p_catalog: DomainCatalog, p_bus: EventBus, p_clock: GameClock) -> void:
	_entity_id = p_entity_id
	_team_id = p_team_id
	_owner_node = p_owner
	_stats = p_stats
	_health = p_health
	_hitbox = p_hitbox
	_catalog = p_catalog
	_event_bus = p_bus
	_clock = p_clock
	if _hitbox != null and not _hitbox.target_hit.is_connected(_on_hitbox_hit):
		_hitbox.target_hit.connect(_on_hitbox_hit)

func try_cast(p_skill_id: StringName) -> bool:
	if _active_skill != null or _catalog == null:
		return false
	var def: SkillDef = _catalog.get_skill(p_skill_id)
	if def == null:
		return false
	if get_cooldown_remaining(p_skill_id) > 0.0:
		return false
	if _health != null and not _health.consume_qi(def.qi_cost):
		return false
	_active_skill = def
	_cast_elapsed = 0.0
	_hitbox_open = false
	_cooldowns[p_skill_id] = def.cooldown_sec
	return true

func tick(p_delta: float) -> void:
	for cd_key: StringName in _cooldowns.keys():
		if _cooldowns[cd_key] > 0.0:
			_cooldowns[cd_key] = maxf(0.0, _cooldowns[cd_key] - p_delta)

	if _active_skill == null:
		return
	_cast_elapsed += p_delta
	var should_open: bool = _cast_elapsed >= _active_skill.hit_start_sec and _cast_elapsed <= _active_skill.hit_end_sec
	if should_open and not _hitbox_open:
		_open_hitbox(_active_skill)
	elif not should_open and _hitbox_open:
		_close_hitbox()

	if _cast_elapsed >= _active_skill.cast_sec:
		if _hitbox_open:
			_close_hitbox()
		_active_skill = null

func is_casting() -> bool:
	return _active_skill != null

func get_cooldown_remaining(p_skill_id: StringName) -> float:
	return _cooldowns[p_skill_id] if _cooldowns.has(p_skill_id) else 0.0

func _open_hitbox(p_skill: SkillDef) -> void:
	_hitbox_open = true
	if _hitbox == null:
		return
	var payload: DamagePayload = DamagePayload.new()
	payload.attacker_id = _entity_id
	payload.attacker_team = _team_id
	payload.skill_id = p_skill.id
	payload.raw_attack = _stats.get_stat(&"attack") if _stats != null else 15.0
	payload.multiplier = p_skill.multiplier
	payload.crit_chance = _stats.get_stat(&"crit_chance") if _stats != null else 0.1
	payload.crit_multiplier = _stats.get_stat(&"crit_multiplier") if _stats != null else 1.5
	payload.knockback_force = p_skill.knockback_force
	if _owner_node != null:
		var fwd: Vector3 = _owner_node.global_basis.z
		payload.knockback_dir = Vector3(fwd.x, 0.0, fwd.z).normalized()
	payload.status_effect_id = p_skill.status_id
	_hitbox.activate(payload)

func _close_hitbox() -> void:
	_hitbox_open = false
	if _hitbox != null:
		_hitbox.deactivate()

func _on_hitbox_hit(_p_hurtbox: HurtboxVolume, _p_damage: float) -> void:
	if _active_skill == null:
		return
	if _clock != null and _active_skill.hitstop_sec > 0.0:
		_clock.trigger_hitstop(_active_skill.hitstop_sec, 0.06)
	if _event_bus != null:
		var cam_evt: CameraImpulseEvent = CameraImpulseEvent.new()
		cam_evt.trauma = 0.28
		cam_evt.source_position = _owner_node.global_position if _owner_node != null else Vector3.ZERO
		_event_bus.publish(Events.CAMERA_IMPULSE, cam_evt)
"""

static func _src_status_runner() -> String:
	return r"""class_name StatusRunner
extends StatSource

class ActiveStatus extends RefCounted:
	var def: StatusEffectDef = null
	var remaining_sec: float = 0.0
	var tick_accum: float = 0.0

var _catalog: DomainCatalog = null
var _health: HealthComponent = null
var _stats: StatBlock = null
var _active: Array[ActiveStatus] = []

func setup(p_catalog: DomainCatalog, p_health: HealthComponent, p_stats: StatBlock) -> void:
	_catalog = p_catalog
	_health = p_health
	_stats = p_stats
	if _stats != null:
		_stats.register_source(self)

func apply_effect(p_status_id: StringName) -> void:
	if p_status_id == &"" or _catalog == null:
		return
	var def: StatusEffectDef = _catalog.get_status_effect(p_status_id)
	if def == null:
		return
	for st: ActiveStatus in _active:
		if st.def.id == p_status_id:
			st.remaining_sec = def.duration_sec
			return
	var entry: ActiveStatus = ActiveStatus.new()
	entry.def = def
	entry.remaining_sec = def.duration_sec
	entry.tick_accum = 0.0
	_active.append(entry)
	if _stats != null:
		_stats.mark_dirty()

func tick(p_delta: float) -> void:
	var removed_any: bool = false
	for idx: int in range(_active.size() - 1, -1, -1):
		var st: ActiveStatus = _active[idx]
		st.remaining_sec -= p_delta
		st.tick_accum += p_delta
		if st.def.tick_interval_sec > 0.0 and st.tick_accum >= st.def.tick_interval_sec:
			st.tick_accum -= st.def.tick_interval_sec
			if st.def.damage_per_tick > 0.0 and _health != null and _health.is_alive():
				var dot_payload: DamagePayload = DamagePayload.new()
				dot_payload.attacker_id = &"status_dot"
				dot_payload.attacker_team = -1
				dot_payload.raw_attack = st.def.damage_per_tick
				dot_payload.multiplier = 1.0
				dot_payload.crit_chance = 0.0
				var _dealt: float = _health.apply_damage(dot_payload)
		if st.remaining_sec <= 0.0:
			_active.remove_at(idx)
			removed_any = true
	if removed_any and _stats != null:
		_stats.mark_dirty()

func collect_modifiers(p_out_mods: Array[StatModifier]) -> void:
	for st: ActiveStatus in _active:
		if absf(st.def.speed_multiplier - 1.0) > 0.001:
			p_out_mods.append(StatModifier.create(&"move_speed", StatModifier.Op.MULT, st.def.speed_multiplier, st.def.id))
		if absf(st.def.attack_multiplier - 1.0) > 0.001:
			p_out_mods.append(StatModifier.create(&"attack", StatModifier.Op.MULT, st.def.attack_multiplier, st.def.id))
"""

static func _src_nav_service() -> String:
	return r"""class_name NavigationService
extends RefCounted

var _region: NavigationRegion3D = null

func bind_region(p_region: NavigationRegion3D) -> void:
	_region = p_region

func compute_direction(p_from: Vector3, p_to: Vector3) -> Vector3:
	if _region == null or _region.get_navigation_map() == RID():
		var direct: Vector3 = p_to - p_from
		direct.y = 0.0
		return direct.normalized() if direct.length_squared() > 0.0001 else Vector3.ZERO
	var map_rid: RID = _region.get_navigation_map()
	var path_pts: PackedVector3Array = NavigationServer3D.map_get_path(map_rid, p_from, p_to, true)
	if path_pts.size() >= 2:
		var next_pt: Vector3 = path_pts[1] - p_from
		next_pt.y = 0.0
		if next_pt.length_squared() > 0.0001:
			return next_pt.normalized()
	var fallback: Vector3 = p_to - p_from
	fallback.y = 0.0
	return fallback.normalized() if fallback.length_squared() > 0.0001 else Vector3.ZERO
"""

static func _src_world_streamer() -> String:
	return r"""class_name WorldStreamer
extends RefCounted

var _world_root: Node3D = null
var _catalog: DomainCatalog = null
var _asset_loader: AssetLoader = null
var _event_bus: EventBus = null
var _nav_service: NavigationService = null
var _cell_size: float = 64.0
var _active_region_id: StringName = &""
var _loaded_cells: Dictionary[StringName, Node3D] = {}

func setup(p_world_root: Node3D, p_catalog: DomainCatalog, p_loader: AssetLoader, p_bus: EventBus, p_nav: NavigationService) -> void:
	_world_root = p_world_root
	_catalog = p_catalog
	_asset_loader = p_loader
	_event_bus = p_bus
	_nav_service = p_nav

func update_streaming(p_focus_pos: Vector3) -> void:
	var coord: CellCoord = world_to_cell(p_focus_pos)
	var cell_key: StringName = coord.key()
	if not _loaded_cells.has(cell_key):
		_load_cell(coord)
	_detect_region(p_focus_pos)

func world_to_cell(p_pos: Vector3) -> CellCoord:
	var cx: int = int(floor(p_pos.x / _cell_size))
	var cz: int = int(floor(p_pos.z / _cell_size))
	return CellCoord.new(cx, cz)

func unload_all() -> void:
	for k: StringName in _loaded_cells.keys():
		var cell_node: Node3D = _loaded_cells[k]
		if cell_node != null and is_instance_valid(cell_node):
			cell_node.queue_free()
	_loaded_cells.clear()

func _load_cell(p_coord: CellCoord) -> void:
	if _world_root == null:
		return
	var cell_root: Node3D = Node3D.new()
	cell_root.name = "Cell_%s" % String(p_coord.key())
	cell_root.position = Vector3(float(p_coord.x) * _cell_size, 0.0, float(p_coord.z) * _cell_size)

	var nav_reg: NavigationRegion3D = NavigationRegion3D.new()
	nav_reg.name = "CellNav"
	var nav_mesh: NavigationMesh = NavigationMesh.new()
	var half: float = _cell_size * 0.5
	nav_mesh.vertices = PackedVector3Array([
		Vector3(-half, 0.0, -half),
		Vector3(half, 0.0, -half),
		Vector3(half, 0.0, half),
		Vector3(-half, 0.0, half),
	])
	nav_mesh.add_polygon(PackedInt32Array([0, 1, 2, 3]))
	nav_reg.navigation_mesh = nav_mesh
	cell_root.add_child(nav_reg)

	var ground_body: StaticBody3D = StaticBody3D.new()
	ground_body.name = "GroundBody"
	if _catalog != null:
		ground_body.collision_layer = _catalog.physics_combined_mask([&"WORLD_SOLID", &"WORLD_CAMERA_SOLID"])
	ground_body.collision_mask = 0
	var ground_col: CollisionShape3D = CollisionShape3D.new()
	var box_shape: BoxShape3D = BoxShape3D.new()
	box_shape.size = Vector3(_cell_size, 1.0, _cell_size)
	ground_col.shape = box_shape
	ground_col.position = Vector3(0.0, -0.5, 0.0)
	ground_body.add_child(ground_col)

	var ground_mesh_inst: MeshInstance3D = MeshInstance3D.new()
	var plane_mesh: PlaneMesh = PlaneMesh.new()
	plane_mesh.size = Vector2(_cell_size, _cell_size)
	ground_mesh_inst.mesh = plane_mesh
	if _asset_loader != null:
		var terrain_mat: Resource = _asset_loader.load_sync("res://assets/environment/terrain_surface.tres", AssetLoader.Scope.REGION)
		if terrain_mat is Material:
			var mat_ref: Material = terrain_mat
			ground_mesh_inst.material_override = mat_ref
	ground_body.add_child(ground_mesh_inst)
	cell_root.add_child(ground_body)

	_spawn_env_props(cell_root)
	_world_root.add_child(cell_root)
	_loaded_cells[p_coord.key()] = cell_root
	if _nav_service != null:
		_nav_service.bind_region(nav_reg)

func _spawn_env_props(p_cell_root: Node3D) -> void:
	if _asset_loader == null:
		return
	var tree_res: Resource = _asset_loader.load_sync("res://assets/environment/pine_tree/prefab.tscn", AssetLoader.Scope.REGION)
	if tree_res is PackedScene:
		var tree_ps: PackedScene = tree_res
		var offsets: Array[Vector3] = [Vector3(-12.0, 0.0, -10.0), Vector3(14.0, 0.0, -14.0), Vector3(-16.0, 0.0, 12.0)]
		for idx: int in range(offsets.size()):
			var tree_node: Node = tree_ps.instantiate()
			if tree_node is Node3D:
				var t3: Node3D = tree_node
				t3.name = "PineTree_%d" % idx
				t3.position = offsets[idx]
				p_cell_root.add_child(t3)
	var rock_res: Resource = _asset_loader.load_sync("res://assets/environment/rock_cliff/prefab.tscn", AssetLoader.Scope.REGION)
	if rock_res is PackedScene:
		var rock_ps: PackedScene = rock_res
		var rock_node: Node = rock_ps.instantiate()
		if rock_node is Node3D:
			var r3: Node3D = rock_node
			r3.name = "RockCliff_0"
			r3.position = Vector3(16.0, 0.0, 14.0)
			p_cell_root.add_child(r3)

func _detect_region(p_pos: Vector3) -> void:
	if _catalog == null:
		return
	var target_reg: StringName = &"mist_valley"
	if p_pos.z < -24.0:
		target_reg = &"storm_ridge"
	if target_reg == _active_region_id:
		return
	_active_region_id = target_reg
	if _event_bus != null:
		var evt: RegionChangedEvent = RegionChangedEvent.new()
		evt.region_id = target_reg
		evt.music_id = &"bgm_mist_valley" if target_reg == &"mist_valley" else &"bgm_storm_ridge"
		evt.biome_id = target_reg
		evt.weather_id = &"clear" if target_reg == &"mist_valley" else &"rain_storm"
		_event_bus.publish(Events.REGION_CHANGED, evt)
		var exp_evt: EnvironmentExposureEvent = EnvironmentExposureEvent.new()
		exp_evt.wetness_target = 0.0 if target_reg == &"mist_valley" else 0.85
		exp_evt.wind_direction = Vector3(0.8, 0.0, 0.6) if target_reg == &"mist_valley" else Vector3(1.4, 0.0, 1.1)
		_event_bus.publish(Events.ENVIRONMENT_EXPOSURE_CHANGED, exp_evt)
"""
```

`tools/p2_layer2_features.gd`
```gdscript
@tool
class_name AoiverseP2Layer2Features
extends EditorScript

func _run() -> void:
	var err: Error = execute("res://")
	if err != OK:
		push_error("P2 Layer2 Features build failed: %s" % error_string(err))
		return
	AoiverseP1Project._rescan_editor()
	print("[AOIVERSE] P2 Layer 2 Features completed.")

static func execute(p_root: String = "res://") -> Error:
	var files: Dictionary[String, String] = {
		"domain/systems/player/states/idle.gd": _src_p_idle(),
		"domain/systems/player/states/move.gd": _src_p_move(),
		"domain/systems/player/states/dodge.gd": _src_p_dodge(),
		"domain/systems/player/states/attack.gd": _src_p_attack(),
		"domain/systems/player/ctrl.gd": _src_player_ctrl(),
		"domain/systems/camera/modes/first_person.gd": _src_cam_fp(),
		"domain/systems/camera/modes/second_person.gd": _src_cam_sp(),
		"domain/systems/camera/modes/third_person.gd": _src_cam_tp(),
		"domain/systems/camera/rig.gd": _src_cam_rig(),
		"domain/systems/artificial_intelligence/states/patrol.gd": _src_ai_patrol(),
		"domain/systems/artificial_intelligence/states/chase.gd": _src_ai_chase(),
		"domain/systems/artificial_intelligence/states/attack.gd": _src_ai_attack(),
		"domain/systems/artificial_intelligence/ctrl.gd": _src_ai_ctrl(),
		"domain/systems/cultivation/progression.gd": _src_cult_prog(),
		"domain/systems/cultivation/breakthrough.gd": _src_cult_brk(),
		"domain/systems/inventory/bag.gd": _src_inv_bag(),
		"domain/systems/inventory/equipment.gd": _src_inv_equip(),
		"domain/systems/quest/tracker.gd": _src_quest_tracker(),
		"domain/systems/dialogue/runner.gd": _src_dialogue_runner(),
		"domain/systems/cinematics/director.gd": _src_cinematics_dir(),
		"domain/systems/audio/sfx_pool.gd": _src_sfx_pool(),
		"domain/systems/audio/music_director.gd": _src_music_dir(),
		"domain/systems/visual_effects/vfx_spawner.gd": _src_vfx_spawner(),
		"domain/systems/visual_effects/warmup.gd": _src_vfx_warmup(),
		"domain/systems/visual_effects/screen_fx.gd": _src_screen_fx(),
	}
	for rel_path: String in files:
		var err: Error = AoiverseP1Project._write_text(p_root, rel_path, files[rel_path])
		if err != OK:
			return err
	return OK

static func _src_p_idle() -> String:
	return r"""class_name PlayerIdleState
extends StateMachine.State

func physics_tick(p_context: Object, p_delta: float) -> StringName:
	var ctrl: PlayerController = p_context as PlayerController
	if ctrl == null:
		return &""
	ctrl.step_locomotion(Vector3.ZERO, 0.0, p_delta)
	if ctrl.consume_buffered_dodge():
		return &"dodge"
	if ctrl.consume_buffered_attack():
		return &"attack"
	if ctrl.get_move_input().length_squared() > 0.01:
		return &"move"
	return &""
"""

static func _src_p_move() -> String:
	return r"""class_name PlayerMoveState
extends StateMachine.State

func physics_tick(p_context: Object, p_delta: float) -> StringName:
	var ctrl: PlayerController = p_context as PlayerController
	if ctrl == null:
		return &""
	if ctrl.consume_buffered_dodge():
		return &"dodge"
	if ctrl.consume_buffered_attack():
		return &"attack"
	var wish_vec: Vector3 = ctrl.get_world_move_direction()
	if wish_vec.length_squared() <= 0.001:
		return &"idle"
	ctrl.step_locomotion(wish_vec, ctrl.get_move_speed(), p_delta)
	return &""
"""

static func _src_p_dodge() -> String:
	return r"""class_name PlayerDodgeState
extends StateMachine.State

var _elapsed: float = 0.0
var _dodge_dir: Vector3 = Vector3.FORWARD

func enter(p_context: Object) -> void:
	_elapsed = 0.0
	var ctrl: PlayerController = p_context as PlayerController
	if ctrl == null:
		return
	var dir: Vector3 = ctrl.get_world_move_direction()
	if dir.length_squared() <= 0.001:
		dir = ctrl.get_forward_flat()
	_dodge_dir = dir.normalized()
	ctrl.grant_dodge_invuln()

func physics_tick(p_context: Object, p_delta: float) -> StringName:
	var ctrl: PlayerController = p_context as PlayerController
	if ctrl == null:
		return &"idle"
	_elapsed += p_delta
	ctrl.step_locomotion(_dodge_dir, ctrl.get_move_speed() * 2.1, p_delta)
	if _elapsed >= 0.30:
		return &"idle"
	return &""
"""

static func _src_p_attack() -> String:
	return r"""class_name PlayerAttackState
extends StateMachine.State

func enter(p_context: Object) -> void:
	var ctrl: PlayerController = p_context as PlayerController
	if ctrl != null:
		ctrl.execute_primary_attack()

func physics_tick(p_context: Object, p_delta: float) -> StringName:
	var ctrl: PlayerController = p_context as PlayerController
	if ctrl == null:
		return &"idle"
	ctrl.step_locomotion(Vector3.ZERO, 0.0, p_delta)
	if not ctrl.is_casting():
		return &"idle"
	return &""
"""

static func _src_player_ctrl() -> String:
	return r"""class_name PlayerController
extends RefCounted

var _body: CharacterBody3D = null
var _motor: LocomotionMotor = null
var _knockback: KnockbackSolver = null
var _stats: StatBlock = null
var _health: HealthComponent = null
var _skills: SkillRunner = null
var _status: StatusRunner = null
var _combat_def: CombatDef = CombatDef.new()
var _fsm: StateMachine = StateMachine.new()

var _move_input: Vector2 = Vector2.ZERO
var _camera_yaw: float = 0.0
var _buffered_attack_timer: float = 0.0
var _buffered_dodge_timer: float = 0.0
var _queued_skill_id: StringName = &"slash_basic"

func setup(p_body: CharacterBody3D, p_motor: LocomotionMotor, p_knockback: KnockbackSolver, p_stats: StatBlock, p_health: HealthComponent, p_skills: SkillRunner, p_status: StatusRunner, p_combat_def: CombatDef) -> void:
	_body = p_body
	_motor = p_motor
	_knockback = p_knockback
	_stats = p_stats
	_health = p_health
	_skills = p_skills
	_status = p_status
	if p_combat_def != null:
		_combat_def = p_combat_def
	_fsm.setup(self)
	_fsm.register_state(&"idle", PlayerIdleState.new())
	_fsm.register_state(&"move", PlayerMoveState.new())
	_fsm.register_state(&"dodge", PlayerDodgeState.new())
	_fsm.register_state(&"attack", PlayerAttackState.new())
	_fsm.transition_to(&"idle")

func set_move_input(p_vec: Vector2, p_camera_yaw: float) -> void:
	_move_input = p_vec.limit_length(1.0)
	_camera_yaw = p_camera_yaw

func queue_attack(p_skill_id: StringName = &"slash_basic") -> void:
	_queued_skill_id = p_skill_id
	_buffered_attack_timer = _combat_def.input_buffer_sec

func queue_dodge() -> void:
	_buffered_dodge_timer = _combat_def.input_buffer_sec

func step(p_delta: float) -> void:
	if _health == null or not _health.is_alive():
		return
	if _buffered_attack_timer > 0.0:
		_buffered_attack_timer = maxf(0.0, _buffered_attack_timer - p_delta)
	if _buffered_dodge_timer > 0.0:
		_buffered_dodge_timer = maxf(0.0, _buffered_dodge_timer - p_delta)
	_health.tick_timers(p_delta)
	if _skills != null:
		_skills.tick(p_delta)
	if _status != null:
		_status.tick(p_delta)
	_fsm.physics_tick(p_delta)

func step_locomotion(p_wish_dir: Vector3, p_speed: float, p_delta: float) -> void:
	if _motor == null:
		return
	var kb_vel: Vector3 = _knockback.step(p_delta) if _knockback != null else Vector3.ZERO
	_motor.step(p_wish_dir, p_speed, kb_vel, p_delta, _combat_def.coyote_time_sec)

func get_move_input() -> Vector2:
	return _move_input

func get_world_move_direction() -> Vector3:
	if _move_input.length_squared() <= 0.001:
		return Vector3.ZERO
	var yaw_basis: Basis = Basis(Vector3.UP, _camera_yaw)
	var world_dir: Vector3 = yaw_basis * Vector3(_move_input.x, 0.0, _move_input.y)
	world_dir.y = 0.0
	return world_dir.normalized()

func get_forward_flat() -> Vector3:
	if _body == null:
		return Vector3.FORWARD
	var fwd: Vector3 = _body.global_basis.z
	fwd.y = 0.0
	return fwd.normalized() if fwd.length_squared() > 0.001 else Vector3.FORWARD

func get_move_speed() -> float:
	return _stats.get_stat(&"move_speed") if _stats != null else 6.5

func consume_buffered_dodge() -> bool:
	if _buffered_dodge_timer <= 0.0:
		return false
	if _motor != null and not _motor.can_coyote_action():
		return false
	if _health != null and not _health.consume_stamina(_combat_def.dodge_stamina_cost):
		return false
	_buffered_dodge_timer = 0.0
	return true

func consume_buffered_attack() -> bool:
	if _buffered_attack_timer <= 0.0:
		return false
	_buffered_attack_timer = 0.0
	return true

func grant_dodge_invuln() -> void:
	if _health != null:
		_health.set_invulnerable(_combat_def.dodge_invuln_sec)

func execute_primary_attack() -> void:
	if _skills != null:
		var _ok: bool = _skills.try_cast(_queued_skill_id)

func is_casting() -> bool:
	return _skills != null and _skills.is_casting()

func get_state_id() -> StringName:
	return _fsm.get_current_id()
"""

static func _src_cam_fp() -> String:
	return r"""class_name FirstPersonCameraMode
extends RefCounted

var fov: float = 75.0
var near: float = 0.08
var far: float = 400.0

func compute_transform(p_anchor_eye: Vector3, p_yaw: float, p_pitch: float) -> Transform3D:
	var rot_basis: Basis = Basis(Vector3.UP, p_yaw) * Basis(Vector3.RIGHT, p_pitch)
	return Transform3D(rot_basis, p_anchor_eye)
"""

static func _src_cam_sp() -> String:
	return r"""class_name SecondPersonCameraMode
extends RefCounted

var fov: float = 55.0
var near: float = 0.1
var far: float = 400.0

func compute_transform(p_player_pos: Vector3, p_observer_pos: Vector3) -> Transform3D:
	var look_target: Vector3 = p_player_pos + Vector3(0.0, 1.2, 0.0)
	var dir: Vector3 = (look_target - p_observer_pos).normalized()
	if dir.length_squared() < 0.001:
		dir = Vector3.FORWARD
	var xform: Transform3D = Transform3D(Basis.looking_at(dir, Vector3.UP), p_observer_pos)
	return xform
"""

static func _src_cam_tp() -> String:
	return r"""class_name ThirdPersonCameraMode
extends RefCounted

var fov: float = 65.0
var near: float = 0.1
var far: float = 400.0
var arm_distance: float = 4.8
var shoulder_offset: Vector3 = Vector3(0.55, 1.55, 0.0)

func compute_pivot_transform(p_player_pos: Vector3, p_yaw: float, p_pitch: float, p_shoulder_side: float) -> Transform3D:
	var rot_basis: Basis = Basis(Vector3.UP, p_yaw) * Basis(Vector3.RIGHT, p_pitch)
	var shoulder_world: Vector3 = Basis(Vector3.UP, p_yaw) * Vector3(shoulder_offset.x * p_shoulder_side, shoulder_offset.y, 0.0)
	return Transform3D(rot_basis, p_player_pos + shoulder_world)
"""

static func _src_cam_rig() -> String:
	return r"""class_name CameraRig
extends Node3D

@export var spring_arm: SpringArm3D = null
@export var camera: Camera3D = null

var _event_bus: EventBus = null
var _settings: PlayerSettings = null
var _rng: DeterministicRng = DeterministicRng.new()
var _target_body: Node3D = null
var _socket_eye: Node3D = null
var _lock_target: Node3D = null
var _second_person_anchor: Vector3 = Vector3(0.0, 2.6, 5.5)

var _fp_mode: FirstPersonCameraMode = FirstPersonCameraMode.new()
var _sp_mode: SecondPersonCameraMode = SecondPersonCameraMode.new()
var _tp_mode: ThirdPersonCameraMode = ThirdPersonCameraMode.new()

var _mode_id: StringName = &"third_person"
var _yaw: float = 0.0
var _pitch: float = -0.25
var _shoulder_side: float = 1.0
var _trauma: float = 0.0
var _shake_decay: float = 1.8

func setup(p_bus: EventBus, p_settings: PlayerSettings, p_collision_mask: int) -> void:
	_event_bus = p_bus
	_settings = p_settings
	if spring_arm != null:
		spring_arm.collision_mask = p_collision_mask
		spring_arm.spring_length = _tp_mode.arm_distance
	if _event_bus != null:
		_event_bus.subscribe(Events.CAMERA_IMPULSE, Callable(self, &"_on_impulse"))
		_event_bus.subscribe(Events.CAMERA_MODE_CHANGED, Callable(self, &"_on_mode_changed"))

func bind_target(p_body: Node3D, p_eye_socket: Node3D) -> void:
	_target_body = p_body
	_socket_eye = p_eye_socket

func set_lock_target(p_target: Node3D) -> void:
	_lock_target = p_target

func add_look_delta(p_delta_xy: Vector2) -> void:
	_yaw -= p_delta_xy.x * 0.004
	_pitch = clampf(_pitch - p_delta_xy.y * 0.004, -1.15, 0.85)

func cycle_mode() -> void:
	if _mode_id == &"third_person":
		set_mode(&"first_person")
	elif _mode_id == &"first_person":
		set_mode(&"second_person")
	else:
		set_mode(&"third_person")

func set_mode(p_mode_id: StringName) -> void:
	_mode_id = p_mode_id
	if _event_bus != null:
		var evt: CameraModeEvent = CameraModeEvent.new()
		evt.mode_id = _mode_id
		evt.shoulder_side = _shoulder_side
		_event_bus.publish(Events.CAMERA_MODE_CHANGED, evt)

func get_mode_id() -> StringName:
	return _mode_id

func get_yaw() -> float:
	return _yaw

func step(p_delta: float) -> void:
	if _target_body == null or camera == null:
		return
	if _lock_target != null and is_instance_valid(_lock_target) and _mode_id != &"second_person":
		var to_t: Vector3 = _lock_target.global_position - _target_body.global_position
		to_t.y = 0.0
		if to_t.length_squared() > 0.01:
			_yaw = lerp_angle(_yaw, atan2(-to_t.x, -to_t.z), clampf(8.0 * p_delta, 0.0, 1.0))

	if _mode_id == &"first_person":
		var eye_pos: Vector3 = _socket_eye.global_position if _socket_eye != null else _target_body.global_position + Vector3(0.0, 1.65, 0.0)
		global_transform = _fp_mode.compute_transform(eye_pos, _yaw, _pitch)
		if spring_arm != null:
			spring_arm.spring_length = 0.0
		camera.fov = _fp_mode.fov
		camera.near = _fp_mode.near
		camera.far = _fp_mode.far
	elif _mode_id == &"second_person":
		var obs_pos: Vector3 = _target_body.global_position + _second_person_anchor
		global_transform = _sp_mode.compute_transform(_target_body.global_position, obs_pos)
		if spring_arm != null:
			spring_arm.spring_length = 0.0
		camera.fov = _sp_mode.fov
		camera.near = _sp_mode.near
		camera.far = _sp_mode.far
	else:
		var pivot_xform: Transform3D = _tp_mode.compute_pivot_transform(_target_body.global_position, _yaw, _pitch, _shoulder_side)
		global_transform = pivot_xform
		if spring_arm != null:
			spring_arm.spring_length = _tp_mode.arm_distance
		camera.fov = _tp_mode.fov
		camera.near = _tp_mode.near
		camera.far = _tp_mode.far

	_apply_shake(p_delta)

func _apply_shake(p_delta: float) -> void:
	if camera == null:
		return
	if _trauma <= 0.001:
		camera.h_offset = 0.0
		camera.v_offset = 0.0
		return
	_trauma = maxf(0.0, _trauma - _shake_decay * p_delta)
	var shake_scale: float = _settings.get_camera_shake_scale() if _settings != null else 1.0
	var mag: float = _trauma * _trauma * 0.25 * shake_scale
	camera.h_offset = _rng.next_range_float(-mag, mag)
	camera.v_offset = _rng.next_range_float(-mag, mag)

func _on_impulse(p_payload: RefCounted) -> void:
	if p_payload is CameraImpulseEvent:
		var evt: CameraImpulseEvent = p_payload
		_trauma = clampf(_trauma + evt.trauma, 0.0, 1.0)

func _on_mode_changed(p_payload: RefCounted) -> void:
	if p_payload is CameraModeEvent:
		var evt: CameraModeEvent = p_payload
		_mode_id = evt.mode_id
		_shoulder_side = evt.shoulder_side
"""

static func _src_ai_patrol() -> String:
	return r"""class_name AiPatrolState
extends StateMachine.State

func physics_tick(p_context: Object, p_delta: float) -> StringName:
	var ctrl: AiController = p_context as AiController
	if ctrl == null:
		return &""
	if ctrl.has_target_in_aggro():
		return &"chase"
	ctrl.step_idle(p_delta)
	return &""
"""

static func _src_ai_chase() -> String:
	return r"""class_name AiChaseState
extends StateMachine.State

func physics_tick(p_context: Object, p_delta: float) -> StringName:
	var ctrl: AiController = p_context as AiController
	if ctrl == null:
		return &""
	if not ctrl.has_target_in_aggro():
		return &"patrol"
	if ctrl.is_target_in_attack_range():
		return &"attack"
	ctrl.step_chase(p_delta)
	return &""
"""

static func _src_ai_attack() -> String:
	return r"""class_name AiAttackState
extends StateMachine.State

func enter(p_context: Object) -> void:
	var ctrl: AiController = p_context as AiController
	if ctrl != null:
		ctrl.try_attack_target()

func physics_tick(p_context: Object, p_delta: float) -> StringName:
	var ctrl: AiController = p_context as AiController
	if ctrl == null:
		return &"patrol"
	ctrl.step_idle(p_delta)
	if not ctrl.is_casting():
		if ctrl.is_target_in_attack_range():
			ctrl.try_attack_target()
			return &""
		return &"chase"
	return &""
"""

static func _src_ai_ctrl() -> String:
	return r"""class_name AiController
extends RefCounted

var _body: CharacterBody3D = null
var _enemy_def: EnemyDef = null
var _motor: LocomotionMotor = null
var _knockback: KnockbackSolver = null
var _stats: StatBlock = null
var _health: HealthComponent = null
var _skills: SkillRunner = null
var _status: StatusRunner = null
var _nav: NavigationService = null
var _target: Node3D = null
var _fsm: StateMachine = StateMachine.new()

func setup(p_body: CharacterBody3D, p_def: EnemyDef, p_motor: LocomotionMotor, p_kb: KnockbackSolver, p_stats: StatBlock, p_health: HealthComponent, p_skills: SkillRunner, p_status: StatusRunner, p_nav: NavigationService) -> void:
	_body = p_body
	_enemy_def = p_def
	_motor = p_motor
	_knockback = p_kb
	_stats = p_stats
	_health = p_health
	_skills = p_skills
	_status = p_status
	_nav = p_nav
	_fsm.setup(self)
	_fsm.register_state(&"patrol", AiPatrolState.new())
	_fsm.register_state(&"chase", AiChaseState.new())
	_fsm.register_state(&"attack", AiAttackState.new())
	_fsm.transition_to(&"patrol")

func set_target(p_target: Node3D) -> void:
	_target = p_target

func step(p_delta: float) -> void:
	if _health == null or not _health.is_alive():
		return
	_health.tick_timers(p_delta)
	if _skills != null:
		_skills.tick(p_delta)
	if _status != null:
		_status.tick(p_delta)
	_fsm.physics_tick(p_delta)

func step_idle(p_delta: float) -> void:
	if _motor == null:
		return
	var kb_vel: Vector3 = _knockback.step(p_delta) if _knockback != null else Vector3.ZERO
	_motor.step(Vector3.ZERO, 0.0, kb_vel, p_delta)

func step_chase(p_delta: float) -> void:
	if _motor == null or _body == null or _target == null or not is_instance_valid(_target):
		return
	var dir: Vector3 = _nav.compute_direction(_body.global_position, _target.global_position) if _nav != null else Vector3.ZERO
	var spd: float = _stats.get_stat(&"move_speed") if _stats != null else 4.5
	var kb_vel: Vector3 = _knockback.step(p_delta) if _knockback != null else Vector3.ZERO
	_motor.step(dir, spd, kb_vel, p_delta)

func has_target_in_aggro() -> bool:
	if _body == null or _target == null or not is_instance_valid(_target) or _enemy_def == null:
		return false
	return _body.global_position.distance_to(_target.global_position) <= _enemy_def.aggro_range

func is_target_in_attack_range() -> bool:
	if _body == null or _target == null or not is_instance_valid(_target) or _enemy_def == null:
		return false
	return _body.global_position.distance_to(_target.global_position) <= _enemy_def.attack_range

func try_attack_target() -> void:
	if _skills != null and _enemy_def != null:
		var _ok: bool = _skills.try_cast(_enemy_def.primary_skill_id)

func is_casting() -> bool:
	return _skills != null and _skills.is_casting()

func get_state_id() -> StringName:
	return _fsm.get_current_id()
"""

static func _src_cult_prog() -> String:
	return r"""class_name CultivationProgression
extends Persistent

class RealmStatSource extends StatSource:
	var _owner: CultivationProgression = null

	func _init(p_owner: CultivationProgression) -> void:
		_owner = p_owner

	func collect_modifiers(p_out_mods: Array[StatModifier]) -> void:
		if _owner == null:
			return
		var realm_def: RealmDef = _owner.get_current_realm()
		if realm_def == null:
			return
		if realm_def.hp_bonus > 0.0:
			p_out_mods.append(StatModifier.create(&"max_hp", StatModifier.Op.FLAT, realm_def.hp_bonus, realm_def.id))
		if realm_def.attack_bonus > 0.0:
			p_out_mods.append(StatModifier.create(&"attack", StatModifier.Op.FLAT, realm_def.attack_bonus, realm_def.id))
		if realm_def.defense_bonus > 0.0:
			p_out_mods.append(StatModifier.create(&"defense", StatModifier.Op.FLAT, realm_def.defense_bonus, realm_def.id))

var _catalog: DomainCatalog = null
var _stats: StatBlock = null
var _stat_source: RealmStatSource = null
var _current_tier: int = 1
var _qi_exp: float = 0.0

func setup(p_catalog: DomainCatalog, p_stats: StatBlock) -> void:
	_catalog = p_catalog
	_stats = p_stats
	if _stat_source == null:
		_stat_source = RealmStatSource.new(self)
	if _stats != null:
		_stats.register_source(_stat_source)

func add_qi_exp(p_amount: float) -> void:
	_qi_exp = maxf(0.0, _qi_exp + maxf(0.0, p_amount))

func get_qi_exp() -> float:
	return _qi_exp

func get_current_tier() -> int:
	return _current_tier

func get_current_realm() -> RealmDef:
	if _catalog == null:
		return null
	return _catalog.get_realm_by_tier(_current_tier)

func get_next_realm() -> RealmDef:
	if _catalog == null:
		return null
	return _catalog.get_realm_by_tier(_current_tier + 1)

func advance_tier(p_new_tier: int, p_qi_spent: float) -> void:
	_current_tier = p_new_tier
	_qi_exp = maxf(0.0, _qi_exp - p_qi_spent)
	if _stats != null:
		_stats.mark_dirty()

func get_persistence_id() -> StringName:
	return &"cultivation"

func export_state() -> Dictionary:
	return {
		"tier": _current_tier,
		"qi_exp": _qi_exp,
	}

func import_state(p_state: Dictionary) -> void:
	_current_tier = maxi(1, Validation.read_int(p_state, "tier", 1))
	_qi_exp = maxf(0.0, Validation.read_float(p_state, "qi_exp", 0.0))
	if _stats != null:
		_stats.mark_dirty()
"""

static func _src_cult_brk() -> String:
	return r"""class_name RealmBreakthrough
extends RefCounted

static func attempt(p_progression: CultivationProgression, p_event_bus: EventBus, p_entity_id: StringName = &"hero") -> bool:
	if p_progression == null:
		return false
	var next_realm: RealmDef = p_progression.get_next_realm()
	if next_realm == null:
		return false
	if p_progression.get_qi_exp() < next_realm.required_qi:
		return false
	var old_tier: int = p_progression.get_current_tier()
	p_progression.advance_tier(next_realm.tier, next_realm.required_qi)
	if p_event_bus != null:
		var evt: RealmBreakthroughEvent = RealmBreakthroughEvent.new()
		evt.entity_id = p_entity_id
		evt.old_tier = old_tier
		evt.new_tier = next_realm.tier
		evt.realm_id = next_realm.id
		p_event_bus.publish(Events.REALM_BREAKTHROUGH, evt)
	return true
"""

static func _src_inv_bag() -> String:
	return r"""class_name InventoryBag
extends Persistent

signal changed()

var _catalog: DomainCatalog = null
var _event_bus: EventBus = null
var _quantities: Dictionary[StringName, int] = {}

func setup(p_catalog: DomainCatalog, p_bus: EventBus) -> void:
	_catalog = p_catalog
	_event_bus = p_bus

func add_item(p_item_id: StringName, p_qty: int = 1) -> int:
	if p_qty <= 0 or _catalog == null:
		return 0
	var def: ItemDef = _catalog.get_item(p_item_id)
	if def == null:
		return 0
	var current: int = _quantities[p_item_id] if _quantities.has(p_item_id) else 0
	var next_qty: int = mini(def.max_stack, current + p_qty)
	var added: int = next_qty - current
	if added > 0:
		_quantities[p_item_id] = next_qty
		changed.emit()
		if _event_bus != null:
			var evt: ItemGrantedEvent = ItemGrantedEvent.new()
			evt.recipient_id = &"hero"
			evt.item_id = p_item_id
			evt.quantity = added
			_event_bus.publish(Events.ITEM_GRANTED, evt)
	return added

func remove_item(p_item_id: StringName, p_qty: int = 1) -> bool:
	if p_qty <= 0 or not _quantities.has(p_item_id):
		return false
	var current: int = _quantities[p_item_id]
	if current < p_qty:
		return false
	var rem: int = current - p_qty
	if rem == 0:
		_quantities.erase(p_item_id)
	else:
		_quantities[p_item_id] = rem
	changed.emit()
	return true

func get_quantity(p_item_id: StringName) -> int:
	return _quantities[p_item_id] if _quantities.has(p_item_id) else 0

func get_all_quantities() -> Dictionary[StringName, int]:
	return _quantities.duplicate()

func get_persistence_id() -> StringName:
	return &"inventory"

func export_state() -> Dictionary:
	var out: Dictionary = {}
	for k: StringName in _quantities.keys():
		out[String(k)] = _quantities[k]
	return out

func import_state(p_state: Dictionary) -> void:
	_quantities.clear()
	for raw_k: Variant in p_state.keys():
		var key_name: StringName = StringName(str(raw_k))
		var qty: int = maxi(0, Validation.read_int(p_state, str(raw_k), 0))
		if qty > 0:
			_quantities[key_name] = qty
	changed.emit()
"""

static func _src_inv_equip() -> String:
	return r"""class_name EquipmentLoadout
extends Persistent

class EquipStatSource extends StatSource:
	var _owner: EquipmentLoadout = null

	func _init(p_owner: EquipmentLoadout) -> void:
		_owner = p_owner

	func collect_modifiers(p_out_mods: Array[StatModifier]) -> void:
		if _owner == null:
			return
		_owner.append_modifiers(p_out_mods)

var _catalog: DomainCatalog = null
var _stats: StatBlock = null
var _stat_source: EquipStatSource = null
var _slots: Dictionary[StringName, StringName] = {}

func setup(p_catalog: DomainCatalog, p_stats: StatBlock) -> void:
	_catalog = p_catalog
	_stats = p_stats
	if _stat_source == null:
		_stat_source = EquipStatSource.new(self)
	if _stats != null:
		_stats.register_source(_stat_source)

func equip_item(p_slot: StringName, p_item_id: StringName) -> bool:
	if _catalog == null:
		return false
	var def: ItemDef = _catalog.get_item(p_item_id)
	if def == null or def.equip_slot != p_slot:
		return false
	_slots[p_slot] = p_item_id
	if _stats != null:
		_stats.mark_dirty()
	return true

func get_equipped(p_slot: StringName) -> StringName:
	return _slots[p_slot] if _slots.has(p_slot) else &""

func append_modifiers(p_out_mods: Array[StatModifier]) -> void:
	if _catalog == null:
		return
	for slot_id: StringName in _slots.keys():
		var item_id: StringName = _slots[slot_id]
		var def: ItemDef = _catalog.get_item(item_id)
		if def == null:
			continue
		if def.attack_bonus > 0.0:
			p_out_mods.append(StatModifier.create(&"attack", StatModifier.Op.FLAT, def.attack_bonus, item_id))
		if def.defense_bonus > 0.0:
			p_out_mods.append(StatModifier.create(&"defense", StatModifier.Op.FLAT, def.defense_bonus, item_id))

func get_persistence_id() -> StringName:
	return &"equipment"

func export_state() -> Dictionary:
	var out: Dictionary = {}
	for slot_id: StringName in _slots.keys():
		out[String(slot_id)] = String(_slots[slot_id])
	return out

func import_state(p_state: Dictionary) -> void:
	_slots.clear()
	for raw_k: Variant in p_state.keys():
		var k_str: String = str(raw_k)
		var v_str: String = Validation.read_str(p_state, k_str)
		if not v_str.is_empty():
			_slots[StringName(k_str)] = StringName(v_str)
	if _stats != null:
		_stats.mark_dirty()
"""

static func _src_quest_tracker() -> String:
	return r"""class_name QuestTracker
extends Persistent

class QuestProgress extends RefCounted:
	var quest_id: StringName = &""
	var current_count: int = 0
	var completed: bool = false

var _catalog: DomainCatalog = null
var _event_bus: EventBus = null
var _active: Dictionary[StringName, QuestProgress] = {}

func setup(p_catalog: DomainCatalog, p_bus: EventBus) -> void:
	_catalog = p_catalog
	_event_bus = p_bus
	if _event_bus != null:
		_event_bus.subscribe(Events.ENTITY_DEFEATED, Callable(self, &"_on_entity_defeated"))

func accept_quest(p_quest_id: StringName) -> bool:
	if _catalog == null or _active.has(p_quest_id):
		return false
	var def: QuestDef = _catalog.get_quest(p_quest_id)
	if def == null:
		return false
	var prog: QuestProgress = QuestProgress.new()
	prog.quest_id = p_quest_id
	_active[p_quest_id] = prog
	_publish_progress(prog, def)
	return true

func get_progress(p_quest_id: StringName) -> QuestProgress:
	return _active[p_quest_id] if _active.has(p_quest_id) else null

func get_active_quests() -> Array[QuestProgress]:
	var out: Array[QuestProgress] = []
	for q_id: StringName in _active.keys():
		out.append(_active[q_id])
	return out

func _on_entity_defeated(p_payload: RefCounted) -> void:
	if not (p_payload is EntityDefeatedEvent) or _catalog == null:
		return
	var evt: EntityDefeatedEvent = p_payload
	for q_id: StringName in _active.keys():
		var prog: QuestProgress = _active[q_id]
		if prog.completed:
			continue
		var def: QuestDef = _catalog.get_quest(q_id)
		if def == null or def.target_enemy_id != evt.def_id:
			continue
		prog.current_count = mini(def.required_count, prog.current_count + 1)
		if prog.current_count >= def.required_count:
			prog.completed = true
		_publish_progress(prog, def)

func _publish_progress(p_prog: QuestProgress, p_def: QuestDef) -> void:
	if _event_bus == null:
		return
	var evt: QuestProgressedEvent = QuestProgressedEvent.new()
	evt.quest_id = p_prog.quest_id
	evt.current_count = p_prog.current_count
	evt.required_count = p_def.required_count
	evt.completed = p_prog.completed
	_event_bus.publish(Events.QUEST_PROGRESSED, evt)

func get_persistence_id() -> StringName:
	return &"quests"

func export_state() -> Dictionary:
	var out: Dictionary = {}
	for q_id: StringName in _active.keys():
		var prog: QuestProgress = _active[q_id]
		out[String(q_id)] = {
			"count": prog.current_count,
			"completed": prog.completed,
		}
	return out

func import_state(p_state: Dictionary) -> void:
	_active.clear()
	for raw_k: Variant in p_state.keys():
		var q_str: String = str(raw_k)
		var q_dict: Dictionary = Validation.read_dict(p_state, q_str)
		var prog: QuestProgress = QuestProgress.new()
		prog.quest_id = StringName(q_str)
		prog.current_count = Validation.read_int(q_dict, "count", 0)
		prog.completed = Validation.read_bool(q_dict, "completed", false)
		_active[prog.quest_id] = prog
"""

static func _src_dialogue_runner() -> String:
	return r"""class_name DialogueRunner
extends RefCounted

signal line_changed(p_speaker_key: StringName, p_text_key: StringName)
signal dialogue_finished(p_dialogue_id: StringName, p_granted_quest_id: StringName)

var _catalog: DomainCatalog = null
var _active_id: StringName = &""
var _lines: Array = []
var _cursor: int = 0
var _grant_quest_id: StringName = &""

func setup(p_catalog: DomainCatalog) -> void:
	_catalog = p_catalog

func start_dialogue(p_dialogue_id: StringName) -> bool:
	if _catalog == null:
		return false
	var d_dict: Dictionary = _catalog.get_dialogue(p_dialogue_id)
	if d_dict.is_empty():
		return false
	_active_id = p_dialogue_id
	_lines = Validation.read_array(d_dict, "lines")
	_grant_quest_id = StringName(Validation.read_str(d_dict, "grant_quest_id"))
	_cursor = 0
	_emit_current()
	return true

func advance() -> void:
	if _active_id == &"":
		return
	_cursor += 1
	if _cursor >= _lines.size():
		var finished_id: StringName = _active_id
		var quest_id: StringName = _grant_quest_id
		_active_id = &""
		_lines = []
		_cursor = 0
		dialogue_finished.emit(finished_id, quest_id)
		return
	_emit_current()

func is_active() -> bool:
	return _active_id != &""

func _emit_current() -> void:
	if _cursor < 0 or _cursor >= _lines.size():
		return
	var raw_line: Variant = _lines[_cursor]
	if raw_line is Dictionary:
		var line_d: Dictionary = raw_line
		var speaker: StringName = StringName(Validation.read_str(line_d, "speaker_key"))
		var text_k: StringName = StringName(Validation.read_str(line_d, "text_key"))
		line_changed.emit(speaker, text_k)
"""

static func _src_cinematics_dir() -> String:
	return r"""class_name CinematicsDirector
extends RefCounted

signal sequence_started(p_sequence_id: StringName)
signal sequence_finished(p_sequence_id: StringName)

var _active_sequence: StringName = &""
var _remaining_sec: float = 0.0

func play_sequence(p_sequence_id: StringName, p_duration_sec: float = 1.5) -> void:
	_active_sequence = p_sequence_id
	_remaining_sec = maxf(0.1, p_duration_sec)
	sequence_started.emit(_active_sequence)

func step(p_delta: float) -> void:
	if _active_sequence == &"":
		return
	_remaining_sec -= p_delta
	if _remaining_sec <= 0.0:
		var finished: StringName = _active_sequence
		_active_sequence = &""
		_remaining_sec = 0.0
		sequence_finished.emit(finished)

func is_playing() -> bool:
	return _active_sequence != &""
"""

static func _src_sfx_pool() -> String:
	return r"""class_name SfxPool
extends RefCounted

class PooledAudio extends Poolable:
	var _player: AudioStreamPlayer3D = null
	var _remaining: float = 0.0
	var _owner_pool: ObjectPool = null

	func _init() -> void:
		_player = AudioStreamPlayer3D.new()
		_player.max_distance = 36.0
		add_child(_player)

	func bind_pool(p_pool: ObjectPool) -> void:
		_owner_pool = p_pool

	func get_pool_key() -> StringName:
		return &"sfx_3d"

	func on_activate(p_params: Dictionary) -> void:
		var pos_var: Variant = p_params.get("position", Vector3.ZERO)
		if pos_var is Vector3:
			global_position = pos_var
		var stream_var: Variant = p_params.get("stream", null)
		if stream_var is AudioStream:
			var s_ref: AudioStream = stream_var
			_player.stream = s_ref
			_player.pitch_scale = Validation.read_float(p_params, "pitch", 1.0)
			_player.volume_db = Validation.read_float(p_params, "volume_db", 0.0)
			_player.play()
		_remaining = Validation.read_float(p_params, "duration", 0.6)

	func on_deactivate() -> void:
		if _player != null:
			_player.stop()
		_remaining = 0.0

	func step_ttl(p_delta: float) -> void:
		if _remaining <= 0.0:
			return
		_remaining -= p_delta
		if _remaining <= 0.0 and _owner_pool != null:
			_owner_pool.release(self)

var _pool: ObjectPool = ObjectPool.new()
var _catalog: DomainCatalog = null
var _asset_loader: AssetLoader = null
var _rng: DeterministicRng = DeterministicRng.new()
var _active_list: Array[PooledAudio] = []

func configure(p_catalog: DomainCatalog, p_loader: AssetLoader) -> void:
	_catalog = p_catalog
	_asset_loader = p_loader
	_pool.configure(null, 12, 20, ObjectPool.OverflowPolicy.DROP_BY_PRIORITY, Callable(self, &"_create_audio_node"))

func prewarm(p_parent: Node, p_budget_usec: int = 2000) -> bool:
	return _pool.prewarm_step(p_parent, p_budget_usec)

func play_sfx(p_sfx_id: StringName, p_pos: Vector3, p_priority: int = 1) -> void:
	if _catalog == null or _asset_loader == null:
		return
	var cfg: Dictionary = _catalog.get_sfx_config(p_sfx_id)
	var stream_path: String = Validation.read_str(cfg, "stream_path")
	var stream_res: Resource = _asset_loader.load_sync(stream_path, AssetLoader.Scope.PERMANENT) if not stream_path.is_empty() else null
	var pitch_min: float = Validation.read_float(cfg, "pitch_min", 0.94)
	var pitch_max: float = Validation.read_float(cfg, "pitch_max", 1.06)
	var params: Dictionary = {
		"position": p_pos,
		"stream": stream_res,
		"pitch": _rng.next_range_float(pitch_min, pitch_max),
		"volume_db": Validation.read_float(cfg, "volume_db", -2.0),
		"duration": Validation.read_float(cfg, "duration_sec", 0.6),
	}
	var acquired: Poolable = _pool.acquire(params, p_priority)
	if acquired is PooledAudio:
		var pa: PooledAudio = acquired
		if not _active_list.has(pa):
			_active_list.append(pa)

func step(p_delta: float) -> void:
	for idx: int in range(_active_list.size() - 1, -1, -1):
		var pa: PooledAudio = _active_list[idx]
		pa.step_ttl(p_delta)
		if not pa.visible:
			_active_list.remove_at(idx)

func _create_audio_node() -> Poolable:
	var inst: PooledAudio = PooledAudio.new()
	inst.bind_pool(_pool)
	return inst
"""

static func _src_music_dir() -> String:
	return r"""class_name MusicDirector
extends RefCounted

var _player: AudioStreamPlayer = null
var _asset_loader: AssetLoader = null
var _current_track_id: StringName = &""

func setup(p_parent: Node, p_loader: AssetLoader) -> void:
	_asset_loader = p_loader
	if _player == null and p_parent != null:
		_player = AudioStreamPlayer.new()
		_player.name = "MusicPlayer"
		p_parent.add_child(_player)

func play_music(p_music_id: StringName) -> void:
	if p_music_id == _current_track_id or _player == null or _asset_loader == null:
		return
	_current_track_id = p_music_id
	var path: String = "res://assets/audio/background_music/%s.ogg" % String(p_music_id)
	var res: Resource = _asset_loader.load_sync(path, AssetLoader.Scope.REGION)
	if res is AudioStream:
		var s_ref: AudioStream = res
		_player.stream = s_ref
		_player.volume_db = -10.0
		_player.play()
"""

static func _src_vfx_spawner() -> String:
	return r"""class_name VfxSpawner
extends RefCounted

class PooledVfxWrapper extends Poolable:
	var _pool_key: StringName = &""
	var _owner_pool: ObjectPool = null
	var _ttl: float = 0.45
	var _visual_child: Node3D = null

	func setup_wrapper(p_key: StringName, p_pool: ObjectPool, p_visual: Node3D) -> void:
		_pool_key = p_key
		_owner_pool = p_pool
		_visual_child = p_visual
		if _visual_child != null:
			add_child(_visual_child)

	func get_pool_key() -> StringName:
		return _pool_key

	func on_activate(p_params: Dictionary) -> void:
		var pos_var: Variant = p_params.get("position", Vector3.ZERO)
		if pos_var is Vector3:
			global_position = pos_var
		_ttl = Validation.read_float(p_params, "duration", 0.45)
		if _visual_child != null:
			_toggle_emitting(_visual_child, true)

	func on_deactivate() -> void:
		if _visual_child != null:
			_toggle_emitting(_visual_child, false)
		_ttl = 0.0

	func step_ttl(p_delta: float) -> void:
		if _ttl <= 0.0:
			return
		_ttl -= p_delta
		if _ttl <= 0.0 and _owner_pool != null:
			_owner_pool.release(self)

	func _toggle_emitting(p_root: Node, p_emit: bool) -> void:
		if p_root is GPUParticles3D:
			var gp: GPUParticles3D = p_root
			gp.emitting = p_emit
			if p_emit:
				gp.restart()
		elif p_root is Trail3D:
			var tr: Trail3D = p_root
			tr.emitting = p_emit
		for child_node: Node in p_root.get_children():
			_toggle_emitting(child_node, p_emit)

var _catalog: DomainCatalog = null
var _asset_loader: AssetLoader = null
var _pools: Dictionary[StringName, ObjectPool] = {}
var _active: Array[PooledVfxWrapper] = []
var _active_tier: StringName = &"medium"

func setup(p_catalog: DomainCatalog, p_loader: AssetLoader) -> void:
	_catalog = p_catalog
	_asset_loader = p_loader

func set_tier(p_tier_id: StringName) -> void:
	_active_tier = p_tier_id

func register_vfx_pool(p_vfx_id: StringName) -> ObjectPool:
	if _pools.has(p_vfx_id):
		return _pools[p_vfx_id]
	if _catalog == null:
		return null
	var cfg: Dictionary = _catalog.get_vfx_config(p_vfx_id)
	if cfg.is_empty():
		return null
	var tier_budget: Dictionary = _catalog.get_tier_budget(_active_tier)
	var max_cap: int = Validation.read_int(cfg, "hard_cap", 12)
	var tier_cap: int = Validation.read_int(tier_budget, "max_pooled_vfx", max_cap)
	var hard_cap: int = mini(max_cap, tier_cap)
	var soft_cap: int = maxi(1, int(hard_cap * 0.75))
	var scene_path: String = Validation.read_str(cfg, "scene_path")
	var pool: ObjectPool = ObjectPool.new()
	pool.configure(null, soft_cap, hard_cap, ObjectPool.OverflowPolicy.STEAL_OLDEST, Callable(self, &"_make_wrapper").bind(p_vfx_id, scene_path, pool))
	_pools[p_vfx_id] = pool
	return pool

func spawn_vfx(p_vfx_id: StringName, p_position: Vector3, p_priority: int = 1) -> void:
	var pool: ObjectPool = register_vfx_pool(p_vfx_id)
	if pool == null:
		return
	var cfg: Dictionary = _catalog.get_vfx_config(p_vfx_id)
	var params: Dictionary = {
		"position": p_position,
		"duration": Validation.read_float(cfg, "duration_sec", 0.45),
	}
	var inst: Poolable = pool.acquire(params, p_priority)
	if inst is PooledVfxWrapper:
		var wrap: PooledVfxWrapper = inst
		if not _active.has(wrap):
			_active.append(wrap)

func step(p_delta: float) -> void:
	for idx: int in range(_active.size() - 1, -1, -1):
		var wrap: PooledVfxWrapper = _active[idx]
		wrap.step_ttl(p_delta)
		if not wrap.visible:
			_active.remove_at(idx)

func get_pool_ids() -> Array[StringName]:
	var out: Array[StringName] = []
	for k: StringName in _pools.keys():
		out.append(k)
	return out

func get_pool(p_vfx_id: StringName) -> ObjectPool:
	return _pools[p_vfx_id] if _pools.has(p_vfx_id) else null

func _make_wrapper(p_vfx_id: StringName, p_scene_path: String, p_pool: ObjectPool) -> Poolable:
	var visual: Node3D = null
	if _asset_loader != null and not p_scene_path.is_empty():
		var res: Resource = _asset_loader.load_sync(p_scene_path, AssetLoader.Scope.PERMANENT)
		if res is PackedScene:
			var ps: PackedScene = res
			var inst: Node = ps.instantiate()
			if inst is Node3D:
				visual = inst
			else:
				inst.queue_free()
	var wrap: PooledVfxWrapper = PooledVfxWrapper.new()
	wrap.setup_wrapper(p_vfx_id, p_pool, visual)
	return wrap
"""

static func _src_vfx_warmup() -> String:
	return r"""class_name VfxWarmup
extends RefCounted

var _spawner: VfxSpawner = null
var _sfx_pool: SfxPool = null
var _parent: Node = null
var _queue_keys: Array[StringName] = []
var _sfx_done: bool = false

func start(p_spawner: VfxSpawner, p_sfx_pool: SfxPool, p_parent: Node, p_vfx_ids: Array[StringName]) -> void:
	_spawner = p_spawner
	_sfx_pool = p_sfx_pool
	_parent = p_parent
	_queue_keys = p_vfx_ids.duplicate()
	_sfx_done = false
	for v_id: StringName in _queue_keys:
		if _spawner != null:
			var _p: ObjectPool = _spawner.register_vfx_pool(v_id)

func step_frame(p_budget_usec: int = 2000) -> bool:
	if not _sfx_done and _sfx_pool != null:
		_sfx_done = _sfx_pool.prewarm(_parent, p_budget_usec)
		return false
	if _queue_keys.is_empty():
		return true
	var front_id: StringName = _queue_keys[0]
	var pool: ObjectPool = _spawner.get_pool(front_id) if _spawner != null else null
	if pool == null or pool.prewarm_step(_parent, p_budget_usec):
		_queue_keys.remove_at(0)
	return _queue_keys.is_empty()
"""

static func _src_screen_fx() -> String:
	return r"""class_name ScreenFxController
extends ColorRect

var _hit_flash_intensity: float = 0.0
var _rain_wetness: float = 0.0

func _process(p_delta: float) -> void:
	if _hit_flash_intensity > 0.0:
		_hit_flash_intensity = maxf(0.0, _hit_flash_intensity - 3.5 * p_delta)
	var mat_ref: Material = material
	if mat_ref is ShaderMaterial:
		var sm: ShaderMaterial = mat_ref
		sm.set_shader_parameter(&"u_hit_flash", _hit_flash_intensity)
		sm.set_shader_parameter(&"u_rain_strength", _rain_wetness)

func trigger_hit_flash(p_strength: float = 0.35) -> void:
	_hit_flash_intensity = clampf(p_strength, 0.0, 1.0)

func set_rain_strength(p_strength: float) -> void:
	_rain_wetness = clampf(p_strength, 0.0, 1.0)
"""
```

`tools/p2_layer3_application.gd`
```gdscript
@tool
class_name AoiverseP2Layer3Application
extends EditorScript

func _run() -> void:
	var err: Error = execute("res://")
	if err != OK:
		push_error("P2 Layer3 Application build failed: %s" % error_string(err))
		return
	AoiverseP1Project._rescan_editor()
	print("[AOIVERSE] P2 Layer 3 Application completed.")

static func execute(p_root: String = "res://") -> Error:
	var files: Dictionary[String, String] = {
		"application/coordinators/input_router.gd": _src_input_router(),
		"application/coordinators/loot_coord.gd": _src_loot_coord(),
		"application/coordinators/env_coord.gd": _src_env_coord(),
		"application/persistence/migrator.gd": _src_migrator(),
		"application/persistence/sanitizer.gd": _src_sanitizer(),
		"application/persistence/recovery.gd": _src_recovery(),
		"application/persistence/coord.gd": _src_persist_coord(),
		"application/live_operations/asset_packs.gd": _src_asset_packs(),
		"application/live_operations/live_patcher.gd": _src_live_patcher(),
		"application/live_operations/cloud_sync.gd": _src_cloud_sync(),
		"application/session/assembly.gd": _src_assembly(),
		"application/session/runner.gd": _src_runner(),
		"application/view_models/hud_vm.gd": _src_hud_vm(),
		"application/view_models/inv_vm.gd": _src_inv_vm(),
		"application/view_models/cult_vm.gd": _src_cult_vm(),
		"application/view_models/quest_vm.gd": _src_quest_vm(),
		"application/view_models/settings_vm.gd": _src_settings_vm(),
		"application/flow.gd": _src_flow(),
	}
	for rel_path: String in files:
		var err: Error = AoiverseP1Project._write_text(p_root, rel_path, files[rel_path])
		if err != OK:
			return err
	return OK

static func _src_input_router() -> String:
	return r"""class_name InputRouter
extends RefCounted

enum DeviceMode {
	KBM = 0,
	GAMEPAD = 1,
	TOUCH = 2,
}

signal device_mode_changed(p_mode: DeviceMode)

var _active_mode: DeviceMode = DeviceMode.KBM
var _touch_active_override: bool = false

func _init() -> void:
	if DisplayServer.is_touchscreen_available():
		_active_mode = DeviceMode.TOUCH
		_touch_active_override = true

func observe_input(p_event: InputEvent) -> void:
	var next_mode: DeviceMode = _active_mode
	if p_event is InputEventScreenTouch or p_event is InputEventScreenDrag:
		next_mode = DeviceMode.TOUCH
	elif p_event is InputEventJoypadButton or p_event is InputEventJoypadMotion:
		next_mode = DeviceMode.GAMEPAD
	elif p_event is InputEventKey or p_event is InputEventMouseButton:
		if not _touch_active_override:
			next_mode = DeviceMode.KBM
	if next_mode != _active_mode:
		_active_mode = next_mode
		device_mode_changed.emit(_active_mode)

func get_device_mode() -> DeviceMode:
	return _active_mode

func should_show_touch_controls() -> bool:
	return _active_mode == DeviceMode.TOUCH or DisplayServer.is_touchscreen_available()

func read_movement_vector() -> Vector2:
	return Input.get_vector(&"move_left", &"move_right", &"move_forward", &"move_backward")
"""

static func _src_loot_coord() -> String:
	return r"""class_name LootCoordinator
extends RefCounted

var _catalog: DomainCatalog = null
var _rng: DeterministicRng = null
var _bag: InventoryBag = null
var _progression: CultivationProgression = null

func setup(p_catalog: DomainCatalog, p_rng: DeterministicRng, p_bus: EventBus, p_bag: InventoryBag, p_prog: CultivationProgression) -> void:
	_catalog = p_catalog
	_rng = p_rng
	_bag = p_bag
	_progression = p_prog
	if p_bus != null:
		p_bus.subscribe(Events.ENTITY_DEFEATED, Callable(self, &"_on_entity_defeated"))

func _on_entity_defeated(p_payload: RefCounted) -> void:
	if not (p_payload is EntityDefeatedEvent):
		return
	var evt: EntityDefeatedEvent = p_payload
	if evt.team_id == 0:
		return
	if _progression != null and evt.xp_reward > 0.0:
		_progression.add_qi_exp(evt.xp_reward)
	if _catalog == null or _bag == null:
		return
	var entries: Array = _catalog.get_loot_entries(evt.loot_table_id)
	for raw_e: Variant in entries:
		if not (raw_e is Dictionary):
			continue
		var d: Dictionary = raw_e
		var chance_val: float = Validation.read_float(d, "chance", 1.0)
		var rolled: bool = _rng.chance(chance_val) if _rng != null else true
		if rolled:
			var item_id: StringName = StringName(Validation.read_str(d, "item_id"))
			var min_q: int = Validation.read_int(d, "min_qty", 1)
			var max_q: int = Validation.read_int(d, "max_qty", 1)
			var qty: int = _rng.next_range_int(min_q, max_q) if _rng != null else min_q
			var _added: int = _bag.add_item(item_id, qty)
"""

static func _src_env_coord() -> String:
	return r"""class_name EnvironmentCoordinator
extends RefCounted

var _current_wetness: float = 0.0
var _target_wetness: float = 0.0
var _wind_dir: Vector3 = Vector3(0.8, 0.0, 0.6)
var _vfx_spawner: VfxSpawner = null
var _music_director: MusicDirector = null
var _screen_fx: ScreenFxController = null
var _sfx_pool: SfxPool = null

func setup(p_bus: EventBus, p_vfx: VfxSpawner, p_sfx: SfxPool, p_music: MusicDirector, p_screen_fx: ScreenFxController) -> void:
	_vfx_spawner = p_vfx
	_sfx_pool = p_sfx
	_music_director = p_music
	_screen_fx = p_screen_fx
	if p_bus != null:
		p_bus.subscribe(Events.ENVIRONMENT_EXPOSURE_CHANGED, Callable(self, &"_on_exposure_changed"))
		p_bus.subscribe(Events.REGION_CHANGED, Callable(self, &"_on_region_changed"))
		p_bus.subscribe(Events.HIT_LANDED, Callable(self, &"_on_hit_landed"))

func step(p_delta: float) -> void:
	_current_wetness = move_toward(_current_wetness, _target_wetness, 0.35 * p_delta)
	RenderingServer.global_shader_parameter_set(&"g_world_wetness", _current_wetness)
	RenderingServer.global_shader_parameter_set(&"g_wind_dir", _wind_dir)
	if _screen_fx != null:
		_screen_fx.set_rain_strength(_current_wetness)

func _on_exposure_changed(p_payload: RefCounted) -> void:
	if p_payload is EnvironmentExposureEvent:
		var evt: EnvironmentExposureEvent = p_payload
		_target_wetness = clampf(evt.wetness_target, 0.0, 1.0)
		_wind_dir = evt.wind_direction

func _on_region_changed(p_payload: RefCounted) -> void:
	if p_payload is RegionChangedEvent:
		var evt: RegionChangedEvent = p_payload
		if _music_director != null and evt.music_id != &"":
			_music_director.play_music(evt.music_id)
		if _vfx_spawner != null and evt.weather_id == &"rain_storm":
			_vfx_spawner.spawn_vfx(&"rain_storm", Vector3.ZERO, 0)

func _on_hit_landed(p_payload: RefCounted) -> void:
	if not (p_payload is HitLandedEvent):
		return
	var evt: HitLandedEvent = p_payload
	if _vfx_spawner != null:
		var v_id: StringName = evt.vfx_id if evt.vfx_id != &"" else &"wind_slash_01"
		_vfx_spawner.spawn_vfx(v_id, evt.hit_position, 2)
	if _sfx_pool != null:
		var s_id: StringName = evt.sfx_id if evt.sfx_id != &"" else &"sword_hit"
		_sfx_pool.play_sfx(s_id, evt.hit_position, 2)
	if _screen_fx != null and evt.victim_id == &"hero":
		_screen_fx.trigger_hit_flash(0.35)
"""

static func _src_migrator() -> String:
	return r"""class_name SaveMigrator
extends RefCounted

const CURRENT_SCHEMA_VERSION: int = 2

static func migrate_to_current(p_payload: Dictionary) -> Result:
	var ver: int = Validation.read_int(p_payload, "schema_version", 1)
	if ver > CURRENT_SCHEMA_VERSION:
		return Result.err(&"UNSUPPORTED_FUTURE_SCHEMA", "Save version %d > %d" % [ver, CURRENT_SCHEMA_VERSION])
	var working: Dictionary = p_payload.duplicate(true)
	while ver < CURRENT_SCHEMA_VERSION:
		if ver == 1:
			working = _migrate_v1_to_v2(working)
			ver = 2
	working["schema_version"] = CURRENT_SCHEMA_VERSION
	return Result.ok(working)

static func _migrate_v1_to_v2(p_v1: Dictionary) -> Dictionary:
	var next_d: Dictionary = p_v1.duplicate(true)
	if not next_d.has("quests"):
		next_d["quests"] = {}
	if not next_d.has("equipment"):
		next_d["equipment"] = {}
	return next_d
"""

static func _src_sanitizer() -> String:
	return r"""class_name BoundsSanitizer
extends RefCounted

static func sanitize(p_state: Dictionary, p_catalog: DomainCatalog) -> Dictionary:
	var clean: Dictionary = p_state.duplicate(true)
	var player_d: Dictionary = Validation.read_dict(clean, "player")
	var px: float = Validation.clamp_float(Validation.read_float(player_d, "x", 0.0), -256.0, 256.0)
	var py: float = Validation.clamp_float(Validation.read_float(player_d, "y", 1.0), 0.0, 128.0)
	var pz: float = Validation.clamp_float(Validation.read_float(player_d, "z", 0.0), -256.0, 256.0)
	if is_nan(px) or is_inf(px):
		px = 0.0
	if is_nan(py) or is_inf(py):
		py = 1.0
	if is_nan(pz) or is_inf(pz):
		pz = 0.0
	player_d["x"] = px
	player_d["y"] = py
	player_d["z"] = pz
	player_d["hp"] = Validation.clamp_float(Validation.read_float(player_d, "hp", 120.0), 1.0, 99999.0)
	clean["player"] = player_d

	var cult_d: Dictionary = Validation.read_dict(clean, "cultivation")
	var max_tier: int = p_catalog.realms.size() if (p_catalog != null and not p_catalog.realms.is_empty()) else 4
	cult_d["tier"] = Validation.clamp_int(Validation.read_int(cult_d, "tier", 1), 1, max_tier)
	cult_d["qi_exp"] = maxf(0.0, Validation.read_float(cult_d, "qi_exp", 0.0))
	clean["cultivation"] = cult_d

	var inv_d: Dictionary = Validation.read_dict(clean, "inventory")
	var clean_inv: Dictionary = {}
	for raw_k: Variant in inv_d.keys():
		var item_str: String = str(raw_k)
		var qty: int = Validation.read_int(inv_d, item_str, 0)
		if p_catalog != null:
			var def: ItemDef = p_catalog.get_item(StringName(item_str))
			if def == null:
				continue
			qty = Validation.clamp_int(qty, 0, def.max_stack)
		if qty > 0:
			clean_inv[item_str] = qty
	clean["inventory"] = clean_inv
	return clean
"""

static func _src_recovery() -> String:
	return r"""class_name SaveRecovery
extends RefCounted

static func build_envelope(p_payload: Dictionary) -> String:
	var payload_json: String = JSON.stringify(p_payload)
	var sha_hex: String = StorageIO.compute_sha256(payload_json)
	var envelope: Dictionary = {
		"magic": "AOISAVE",
		"sha256": sha_hex,
		"payload": p_payload,
	}
	return JSON.stringify(envelope)

static func load_with_fallback(p_storage: StorageIO, p_base_path: String, p_quarantine_dir: String = "user://saves/corrupt") -> Result:
	var candidates: Array[String] = [
		p_base_path,
		p_base_path + ".bak1",
		p_base_path + ".bak2",
		p_base_path + ".bak3",
	]
	for cand_path: String in candidates:
		if not FileAccess.file_exists(cand_path):
			continue
		var txt_res: Result = p_storage.read_text(cand_path)
		if txt_res.is_err():
			continue
		var verified: Result = verify_envelope_json(txt_res.get_str())
		if verified.is_ok():
			return verified
		var _q_err: Error = p_storage.quarantine_file(cand_path, p_quarantine_dir)
	return Result.err(&"NO_VALID_SAVE", "All save candidates corrupted or absent")

static func verify_envelope_json(p_raw_json: String) -> Result:
	var parsed: Variant = JSON.parse_string(p_raw_json)
	if not (parsed is Dictionary):
		return Result.err(&"CORRUPT_JSON", "Root is not Dictionary")
	var env: Dictionary = parsed
	if Validation.read_str(env, "magic") != "AOISAVE":
		return Result.err(&"BAD_MAGIC", "Invalid save magic")
	var expected_sha: String = Validation.read_str(env, "sha256")
	var payload_d: Dictionary = Validation.read_dict(env, "payload")
	var payload_json: String = JSON.stringify(payload_d)
	var actual_sha: String = StorageIO.compute_sha256(payload_json)
	if actual_sha != expected_sha:
		return Result.err(&"SHA_MISMATCH", "Checksum mismatch")
	return Result.ok(payload_d)
"""

static func _src_persist_coord() -> String:
	return r"""class_name PersistenceCoordinator
extends RefCounted

signal save_completed(p_ok: bool)

const DEFAULT_SAVE_PATH: String = "user://saves/slot_01.json"

var _storage: StorageIO = null
var _catalog: DomainCatalog = null
var _logger: AppLogger = null
var _is_writing: bool = false
var _pending_dirty: bool = false
var _latest_payload: Dictionary = {}

func setup(p_storage: StorageIO, p_catalog: DomainCatalog, p_logger: AppLogger) -> void:
	_storage = p_storage
	_catalog = p_catalog
	_logger = p_logger

func save_state_async(p_state: Dictionary, p_path: String = DEFAULT_SAVE_PATH) -> void:
	var clean_state: Dictionary = BoundsSanitizer.sanitize(p_state, _catalog)
	clean_state["schema_version"] = SaveMigrator.CURRENT_SCHEMA_VERSION
	_latest_payload = clean_state
	if _is_writing:
		_pending_dirty = true
		return
	_flush_async(p_path)

func save_state_sync(p_state: Dictionary, p_path: String = DEFAULT_SAVE_PATH) -> Error:
	if _storage == null:
		return ERR_UNAVAILABLE
	var clean_state: Dictionary = BoundsSanitizer.sanitize(p_state, _catalog)
	clean_state["schema_version"] = SaveMigrator.CURRENT_SCHEMA_VERSION
	var envelope_json: String = SaveRecovery.build_envelope(clean_state)
	return _storage.write_atomic_sync(p_path, envelope_json, 3)

func load_state(p_path: String = DEFAULT_SAVE_PATH) -> Result:
	if _storage == null:
		return Result.err(&"STORAGE_UNAVAILABLE", "No StorageIO")
	var rec_res: Result = SaveRecovery.load_with_fallback(_storage, p_path)
	if rec_res.is_err():
		return rec_res
	var mig_res: Result = SaveMigrator.migrate_to_current(rec_res.get_dict())
	if mig_res.is_err():
		return mig_res
	var sanitized: Dictionary = BoundsSanitizer.sanitize(mig_res.get_dict(), _catalog)
	return Result.ok(sanitized)

func has_valid_save(p_path: String = DEFAULT_SAVE_PATH) -> bool:
	return FileAccess.file_exists(p_path) or FileAccess.file_exists(p_path + ".bak1")

func _flush_async(p_path: String) -> void:
	if _storage == null:
		return
	_is_writing = true
	_pending_dirty = false
	var env_json: String = SaveRecovery.build_envelope(_latest_payload)
	var _task_id: int = _storage.write_atomic_async(p_path, env_json, 3, Callable(self, &"_on_write_done").bind(p_path))

func _on_write_done(p_err: Error, p_path: String) -> void:
	_is_writing = false
	if p_err != OK and _logger != null:
		_logger.error(&"SAVE", "Async save failed: %s" % error_string(p_err))
	save_completed.emit(p_err == OK)
	if _pending_dirty:
		_flush_async(p_path)
"""

static func _src_asset_packs() -> String:
	return r"""class_name AssetPackRegistry
extends RefCounted

var _mounted_packs: PackedStringArray = PackedStringArray()

func mount_pack(p_pck_path: String) -> bool:
	if not FileAccess.file_exists(p_pck_path):
		return false
	var ok: bool = ProjectSettings.load_resource_pack(p_pck_path, true)
	if ok and not _mounted_packs.has(p_pck_path):
		_mounted_packs.append(p_pck_path)
	return ok

func get_mounted_packs() -> PackedStringArray:
	return _mounted_packs
"""

static func _src_live_patcher() -> String:
	return r"""class_name LivePatcher
extends RefCounted

var _active_patch_version: String = "1.0.0"

func apply_patch_manifest(p_manifest_dict: Dictionary) -> bool:
	var next_ver: String = Validation.read_str(p_manifest_dict, "version", "")
	if next_ver.is_empty():
		return false
	_active_patch_version = next_ver
	return true

func get_active_version() -> String:
	return _active_patch_version
"""

static func _src_cloud_sync() -> String:
	return r"""class_name CloudSyncCoordinator
extends RefCounted

var _cloud: CloudStorage = null

func setup(p_cloud: CloudStorage) -> void:
	_cloud = p_cloud

func push_snapshot(p_slot: String, p_payload: Dictionary) -> bool:
	if _cloud == null or not _cloud.is_available():
		return false
	return _cloud.upload_snapshot(p_slot, SaveRecovery.build_envelope(p_payload))

func pull_snapshot(p_slot: String) -> Result:
	if _cloud == null or not _cloud.is_available():
		return Result.err(&"CLOUD_UNAVAILABLE", "Cloud storage offline")
	var raw_text: String = _cloud.download_snapshot(p_slot)
	if raw_text.is_empty():
		return Result.err(&"CLOUD_EMPTY", "No snapshot in cloud slot")
	return SaveRecovery.verify_envelope_json(raw_text
