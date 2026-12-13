# Gameplay 03: Region Streaming & World Transition (`WorldState`)

**Document ID:** `GDD-03`  
**Module Path:** `res://source/gameplay/world/world_state.gd`  
**Dependencies:** `STD-03`, `ENG-05`, `ENG-06`, `ENG-09`

---

## 1. Quy Trình Chuyển Vùng Không Rò Rỉ Bộ Nhớ (Zero-Leak Transition)

1. Phát `region_transition_started` qua `SignalSubsystem` để UI mở màn che chuyển cảnh.
2. Thu hồi 100% thực thể động (`ActorPool`, `CompanionPool`, `VfxPool`, `FloatingUiPool`) trước khi xóa cảnh cũ.
3. Gọi `SpatialCullingSubsystem.clear_region_buckets()` để xóa sạch tham chiếu ô lưới 32x32m cũ.
4. `queue_free()` Scene vùng cũ và chờ `2` khung hình cho trình dọn rác VRAM/GLES3 thu hồi tài nguyên.
5. Dùng `ResourceLoader.load_threaded_request()` (luồng nền C++) để nạp Scene vùng mới mượt mà.

---

## 2. Mã Nguồn Chuẩn Production

```gdscript
# res://source/gameplay/world/world_state.gd
class_name WorldState
extends SubsystemContract

var _active_region_id: StringName = &""
var _active_region_node: Node3D = null

func load_region_async(region_id: StringName, scene_path: String) -> void:
	var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
	if sig != null:
		sig.region_transition_started.emit(region_id)

	_unload_current_region()
	await get_tree().process_frame
	await get_tree().process_frame

	var err: Error = ResourceLoader.load_threaded_request(scene_path, "PackedScene")
	if err != OK:
		return

	while ResourceLoader.load_threaded_get_status(scene_path) == ResourceLoader.THREAD_LOAD_IN_PROGRESS:
		await get_tree().process_frame

	if ResourceLoader.load_threaded_get_status(scene_path) != ResourceLoader.THREAD_LOAD_LOADED:
		return

	var packed: PackedScene = ResourceLoader.load_threaded_get(scene_path) as PackedScene
	if packed != null:
		_active_region_node = packed.instantiate() as Node3D
		_active_region_id = region_id
		add_child(_active_region_node)

	if sig != null:
		sig.region_transition_finished.emit(region_id)

func _unload_current_region() -> void:
	var actor_pool: ActorPool = GameEngine.get_subsystem(ActorPool) as ActorPool
	if actor_pool != null:
		actor_pool.release_all_actors()
	var comp_pool: CompanionPool = GameEngine.get_subsystem(CompanionPool) as CompanionPool
	if comp_pool != null:
		comp_pool.release_all_companions()
	var vfx_pool: VfxPool = GameEngine.get_subsystem(VfxPool) as VfxPool
	if vfx_pool != null:
		vfx_pool.release_all_vfx()
	var culling: SpatialCullingSubsystem = GameEngine.get_subsystem(SpatialCullingSubsystem) as SpatialCullingSubsystem
	if culling != null:
		culling.clear_region_buckets()
	if is_instance_valid(_active_region_node):
		_active_region_node.queue_free()
		_active_region_node = null
	_active_region_id = &""
```
