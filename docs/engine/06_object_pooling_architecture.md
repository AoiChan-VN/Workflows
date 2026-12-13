# Engine 06: Zero-Runtime-Allocation & 5 Segregated Pools Architecture

**Document ID:** `ENG-06`  
**Module Paths:** `ActorPool`, `CompanionPool`, `VfxPool`, `AudioPool`, `FloatingUiPool`  
**Dependencies:** `STD-01`, `STD-04`, `ENG-05`

---

## 1. Luật Không Cấp Phát Rác Trong Vòng Lặp Gameplay

Mỗi lần gọi `.instantiate()` hay `.queue_free()` trên SceneTree trong lúc chiến đấu đều tạo ra đột biến CPU (stutter) và phân mảnh bộ nhớ heap. Toàn bộ đối tượng xuất hiện/biến mất trong gameplay phải tuân thủ kiến trúc **5 Bể Cấp Phát Tĩnh Chuyên Biệt** gắn thành phần `PoolableContract` (`STD-04`):

| Tên Pool | Tầng | Giới Hạn Tĩnh | Chính Sách Khi Đầy | Trách Nhiệm Giải Phóng |
| :--- | :--- | :--- | :--- | :--- |
| **`ActorPool`** | Gameplay | `25` CombatActor + `35` LootDrop | Từ chối spawn hoặc thu hồi quái xa ngoài tầm | Gọi `SpatialCullingSubsystem.unregister_visual()` trước khi ẩn |
| **`CompanionPool`** | Gameplay | `6` Companion/Mount | Tái sử dụng slot cũ theo ID | Dừng AI & `FlightAbility`, ẩn khỏi lưới culling |
| **`VfxPool`** | Engine | `0 / 15 / 30 / 45` (theo `vfx_quality`) | **Ring-Buffer**: ghi đè VFX cũ nhất (trừ cảnh báo đỏ Boss) | Reset `GPUParticles3D.emitting = false` |
| **`AudioPool`** | Engine | `20` kênh 3D + `AudioStreamPolyphonic` | **Priority Stealing**: giữ âm Player, đè kênh xa Camera nhất | Dừng player, trả về bus tương ứng |
| **`FloatingUiPool`** | Gameplay | `35` Damage + `20` HP Bar + `8` SpeechBubble | Ring-Buffer xoay vòng nhãn cũ nhất | `visible = false`, dừng Tween |

---

## 2. Quy Trình Vòng Đời Một Đối Tượng Trong Pool

1. **Boot Pre-Allocation (Pha 6):** Cấp phát theo từng mẻ nhỏ (`4–6` instances/frame) để thanh tiến trình `BootView` mượt mà, đặt toàn bộ vào trạng thái `on_pool_release()` (`visible = false`, `process_mode = PROCESS_MODE_DISABLED`).
2. **Acquire (`O(1)`):** Lấy con trỏ kế tiếp (từ Free-Stack hoặc Ring-Buffer cursor), cập nhật transform, gọi `on_pool_acquire(context)` và đăng ký vào `SpatialCullingSubsystem` nếu là thực thể 3D.
3. **Release (`O(1)`):** Thực thể gọi `request_return_to_pool()`, bể thu hồi sẽ chạy `on_pool_release()`, gỡ khỏi lưới Culling để không bao giờ xảy ra lỗi hiển thị lại xác cũ khi Camera quay lại vùng cũ.
