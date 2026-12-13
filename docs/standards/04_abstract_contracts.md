# Standards 04: Abstract Communication Contracts (`res://source/engine/contracts/`)

**Document ID:** `STD-04`  
**Module Path:** `res://source/engine/contracts/`  
**Dependencies:** `PLAN-00`, `STD-01`, `STD-02`, `STD-03`

---

## 1. Mục Đích Kiến Trúc

Để tầng `res://source/engine/` tái sử dụng 100% cho bất kỳ dự án game Godot nào mà không có bất kỳ liên kết chéo (circular dependency) nào tới `res://source/gameplay/`, mọi tương tác giữa 2 tầng bắt buộc đi qua **5 Hợp Đồng Trừu Tượng (`*Contract`)**.

---

## 2. Mã Nguồn 5 Hợp Đồng Chuẩn Godot v4.8-Stable

### 2.1. `subsystem_contract.gd` — Vòng Đời 3 Pha Cho Mọi Dịch Vụ Lõi
```gdscript
# res://source/engine/contracts/subsystem_contract.gd
class_name SubsystemContract
extends Node

func on_subsystem_init() -> void:
	pass

func on_subsystem_ready() -> void:
	pass

func on_subsystem_shutdown() -> void:
	pass
```

### 2.2. `poolable_contract.gd` — Thành Phần Giao Diện Thực Thể Cấp Phát Tĩnh (Composition)
`PoolableContract` kế thừa `Node` và gắn làm node con của mọi thực thể cần tái sử dụng (`CharacterBody3D`, `GPUParticles3D`, `Node3D`) để không xung đột cây kế thừa của Godot 4.8.

```gdscript
# res://source/engine/contracts/poolable_contract.gd
class_name PoolableContract
extends Node

signal pool_acquired(spawn_context: Dictionary)
signal pool_released
signal pool_return_requested(handle: PoolableContract)

var _pool_active: bool = false

func get_host_3d() -> Node3D:
	return get_parent() as Node3D

func is_pool_active() -> bool:
	return _pool_active

func on_pool_acquire(spawn_context: Dictionary) -> void:
	_pool_active = true
	var host: Node3D = get_host_3d()
	if host != null:
		host.visible = true
		host.process_mode = Node.PROCESS_MODE_INHERIT
		if host is GPUParticles3D:
			(host as GPUParticles3D).restart()
			(host as GPUParticles3D).emitting = true
		elif host is CPUParticles3D:
			(host as CPUParticles3D).restart()
			(host as CPUParticles3D).emitting = true
	pool_acquired.emit(spawn_context)

func on_pool_release() -> void:
	_pool_active = false
	var host: Node3D = get_host_3d()
	if host != null:
		if host is GPUParticles3D:
			(host as GPUParticles3D).emitting = false
		elif host is CPUParticles3D:
			(host as CPUParticles3D).emitting = false
		host.visible = false
		host.process_mode = Node.PROCESS_MODE_DISABLED
	pool_released.emit()

func request_return_to_pool() -> void:
	if _pool_active:
		pool_return_requested.emit(self)

static func find_in(host: Node) -> PoolableContract:
	if host == null:
		return null
	for child: Node in host.get_children():
		if child is PoolableContract:
			return child as PoolableContract
	return null
```

### 2.3. `saveable_contract.gd` — Tuần Tự Hóa & Di Trú Phiên Bản Dữ Liệu
```gdscript
# res://source/engine/contracts/saveable_contract.gd
class_name SaveableContract
extends RefCounted

const CURRENT_SCHEMA_VERSION: int = 1

func get_save_key() -> String:
	return ""

func serialize_state() -> Dictionary:
	return {"schema_version": CURRENT_SCHEMA_VERSION}

func deserialize_state(raw_data: Dictionary) -> void:
	var ver: int = int(raw_data.get("schema_version", 1))
	var migrated: Dictionary = migrate_save_data(raw_data, ver)
	_apply_migrated_state(migrated)

func migrate_save_data(data: Dictionary, _from_version: int) -> Dictionary:
	return data

func _apply_migrated_state(_data: Dictionary) -> void:
	pass
```

### 2.4. `cullable_contract.gd` — Phản Hồi Ẩn/Hiện Từ `SpatialCullingSubsystem`
```gdscript
# res://source/engine/contracts/cullable_contract.gd
class_name CullableContract
extends Node3D

func on_culling_visibility_changed(_is_visible: bool) -> void:
	pass
```

### 2.5. `encryptable_contract.gd` — Hợp Đồng Bảo Mật & Xóa Sạch Bộ Nhớ Nhạy Cảm
Mọi lớp lưu trữ hoặc bộ nhớ đệm chứa dữ liệu người dùng phải triển khai hợp đồng mã hóa qua `SecuritySubsystem` (sử dụng `AESContext` + `HMACContext` C++):

```gdscript
# res://source/engine/contracts/encryptable_contract.gd
class_name EncryptableContract
extends RefCounted

func get_encryption_domain() -> StringName:
	return &"default"

func seal_payload(plaintext: PackedByteArray) -> PackedByteArray:
	var sec: SecuritySubsystem = GameEngine.get_subsystem(SecuritySubsystem) as SecuritySubsystem
	if sec == null:
		return PackedByteArray()
	return sec.encrypt_and_sign(plaintext, get_encryption_domain())

func unseal_payload(sealed_blob: PackedByteArray) -> PackedByteArray:
	var sec: SecuritySubsystem = GameEngine.get_subsystem(SecuritySubsystem) as SecuritySubsystem
	if sec == null:
		return PackedByteArray()
	return sec.verify_and_decrypt(sealed_blob, get_encryption_domain())
```
