# Engine 02: Zero-Allocation Signal Bus (`SignalSubsystem`)

**Document ID:** `ENG-02`  
**Module Path:** `res://source/engine/kernel/signal_subsystem.gd`  
**Dependencies:** `STD-04`, `ENG-01`

---

## 1. Vai Trò Kiến Trúc

`SignalSubsystem` là cầu nối sự kiện trung tâm theo mô hình Publish–Subscribe giữa các `SubsystemContract` và các thành phần Gameplay mà **không tạo tham chiếu chéo cứng** và **không cấp phát Dictionary/Object tạm thời** mỗi lần phát tín hiệu.

### Quy Tắc Bắt Buộc
1. Mọi tham số truyền qua Signal phải là kiểu nguyên thủy (`int`, `float`, `bool`, `Vector3`, `Rect2i`, `StringName`) hoặc tham chiếu trực tiếp (`Node3D`).
2. Không tạo `Dictionary` mới mỗi frame khi bắn tín hiệu combat/HUD.
3. Chỉ kết nối tín hiệu trong pha `on_subsystem_ready()` của `SubsystemContract` và ngắt kết nối tự động khi node bị giải phóng.

---

## 2. Mã Nguồn Chuẩn Production

```gdscript
# res://source/engine/kernel/signal_subsystem.gd
class_name SignalSubsystem
extends SubsystemContract

@warning_ignore("unused_signal")
signal sync_state_before_save
@warning_ignore("unused_signal")
signal exit_confirmation_requested
@warning_ignore("unused_signal")
signal render_distance_changed(new_radius_chunks: int)
@warning_ignore("unused_signal")
signal vfx_quality_changed(quality_tier: int)
@warning_ignore("unused_signal")
signal drs_config_changed(enabled: bool, base_scale: float)
@warning_ignore("unused_signal")
signal ui_safe_area_updated(safe_rect: Rect2i)
@warning_ignore("unused_signal")
signal region_transition_started(region_id: StringName)
@warning_ignore("unused_signal")
signal region_transition_finished(region_id: StringName)
@warning_ignore("unused_signal")
signal damage_number_requested(world_pos: Vector3, amount: int, is_crit: bool, tag_key: StringName)
@warning_ignore("unused_signal")
signal hit_stop_triggered(duration_sec: float, time_scale: float)
@warning_ignore("unused_signal")
signal speech_bubble_requested(target_node: Node3D, text_key: StringName, duration_sec: float)
@warning_ignore("unused_signal")
signal security_tamper_detected(domain: StringName, reason: String)
@warning_ignore("unused_signal")
signal graphics_quality_changed(shadow_quality: int, brightness: float)
@warning_ignore("unused_signal")
signal shader_pack_changed
```
