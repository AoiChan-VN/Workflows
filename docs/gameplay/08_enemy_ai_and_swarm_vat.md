# Gameplay 08: Enemy AI (`EnemyAi`), VAT Swarm (`SwarmMultiMesh`), `ActorPool` & `LootDrop`

**Document ID:** `GDD-08`  
**Module Paths:** `res://source/gameplay/actors/enemy_ai.gd`, `combat_actor.gd`, `swarm_multimesh.gd`, `loot_drop.gd`, `res://source/gameplay/combat/actor_pool.gd`  
**Dependencies:** `STD-03`, `STD-04`, `ENG-06`, `ENG-09`, `GDD-06`, `GDD-07`

---

## 1. Trí Tuệ Nhân Tạo (`EnemyAi`) & Tối Ưu CPU

1. **Máy Trạng Thái Gọn Nhẹ:** `AI_PATROL` (tuần tra bán kính `8.0m` quanh điểm neo) -> `AI_PURSUIT` (phát hiện `14.0m`, giới hạn đuổi `24.0m`) -> `AI_TELEGRAPH` (cảnh báo đỏ `0.35s` trước khi tung đòn, luôn được ưu tiên render kể cả khi `vfx_quality = 0`).
2. **Tìm Đường C++ `NavigationServer3D`:** Khi có vật cản phức tạp, gọi `NavigationServer3D.map_get_path()` tối đa **`4Hz`** (`0.25s/lần`), tuyệt đối không tự viết thuật toán A* trong GDScript.
3. **Throttling Khi Ngoài Màn Hình:** Gắn `VisibleOnScreenNotifier3D`; khi `screen_exited` -> tắt `AnimationTree.active = false` và hạ tần suất suy nghĩ AI từ `60Hz` xuống **`5Hz`**.
4. **Thoại Nổi Boss (`SpeechBubble`):** Phát `speech_bubble_requested` qua `SignalSubsystem` khi chuyển Phase (`2.5s`) lấy nhãn từ `FloatingUiPool`.

---

## 2. Bầy Quái Số Lượng Lớn (`SwarmMultiMesh` — 1 Draw Call Trên `gl_compatibility`)

* Khi cần hiển thị đàn 50–200 sinh vật nhỏ (cá, dơi, côn trùng, tiểu yêu), không dùng 200 `CombatActor`.
* Dùng 1 `MultiMeshInstance3D` kết hợp **Vertex Animation Texture (VAT)**, đẩy ma trận biến đổi qua `RenderingServer.multimesh_instance_set_transform()` và pha hoạt ảnh qua `multimesh_instance_set_custom_data()` -> tốn đúng **1 Draw Call**.

---

## 3. `ActorPool` & `LootDrop`

* **`ActorPool`:** Cấp phát tĩnh tối đa `25` `CombatActor` và `35` `LootDrop` lúc Boot. Khi thu hồi đối tượng, bắt buộc gọi `SpatialCullingSubsystem.unregister_visual()` trước khi gọi `on_pool_release()`.
* **`LootDrop`:** Kế thừa `PoolableContract`, văng parabol nhẹ kèm tia sáng màu độ hiếm; tự động hút về Player (`3.5m`) hoặc Companion ở `MODE_SUPPORT` (`10.0m`); khi nhặt ghi `SaveSubsystem.put_profile()` và phát âm thanh qua `AudioPool`.
