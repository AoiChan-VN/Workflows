# Standards 03: Mandatory Godot C++ Low-Level Server Laws

**Document ID:** `STD-03`  
**Engine:** Godot Engine v4.8-Stable (`gl_compatibility`)  
**Dependencies:** `PLAN-00`, `STD-01`, `STD-02`

---

## 1. Nguyên Tắc Tối Thượng: Không Bao Giờ Tự Dựng Lại Những Gì C++ Đã Có

Mọi vòng lặp chạy trong GDScript đều chịu chi phí thông dịch/VM cao hơn C++ từ `10x–40x` và tạo áp lực lớn lên CPU di động. Trước khi viết bất kỳ hệ thống nào, bắt buộc đối chiếu bảng ánh xạ **C++ Server First** bên dưới:

| Tác Vụ | Cách Làm Sai (Cấm) | Bắt Buộc Dùng Godot C++ Server / API Lõi | Lợi Ích Hiệu Năng & Bộ Nhớ |
| :--- | :--- | :--- | :--- |
| **Hiển thị hàng trăm đạn/lá/vật phẩm** | Spawn hàng trăm `MeshInstance3D` / `Node3D` | **`RenderingServer.instance_create2()`**, **`MultiMesh`** (`multimesh_instance_set_transform()`), **`GeometryInstance3D.visibility_range_begin/end`** | Giảm 95% Node Tree overhead, gom về 1 Draw Call trên `gl_compatibility` |
| **Hiệu ứng hạt** | Mảng `Sprite3D` cập nhật vị trí trong `_process()` | **`GPUParticles3D`** (Transform Feedback trên GLES3) hoặc **`CPUParticles3D`** cho chip yếu | Giải phóng hoàn toàn Main Thread GDScript |
| **Kiểm tra Hitbox / Raycast / Lock-on / Hút Loot** | Spawn/free `Area3D` hoặc `RayCast3D` mỗi lần chém | **`PhysicsServer3D.space_get_direct_state()`** (`intersect_shape()`, `intersect_ray()`) với `Shape3D` cấp phát sẵn + Bitmask Layers 1–8 | Zero allocation, 0 Node vào SceneTree, lọc bitmask ở tầng C++ |
| **Đạn đạo số lượng lớn** | Dùng `CharacterBody3D` / `Area3D` SceneTree cho từng viên đạn | **`PhysicsServer3D.area_create()`** + `RenderingServer.instance_create2()` | Tiết kiệm >80% RAM/CPU cho hệ thống đạn dày đặc |
| **Tìm đường vượt vật cản (Boss/Quái)** | Tự viết A*, BFS, Dijkstra bằng GDScript | **`NavigationServer3D.map_get_path()`** giới hạn tần suất `2Hz–5Hz` | Thực thi C++ tối ưu hóa bộ nhớ đệm L1/L2 + Funnel smoothing |
| **Đi theo cho Thú cưng / Linh sủng** | Gắn `NavigationAgent3D` cho Companion | Rubber-Banding Steering (`lerp` về `FollowAnchor`) + Distance Warp | Loại bỏ chi phí cập nhật NavMesh liên tục mỗi frame |
| **Âm thanh, Bus & DSP** | Viết `_process()` chỉnh `volume_db` từng node để fade/lọc | **`AudioServer`** (`Master`, `BGM`, `SFX`, `Voice`, `UI`), `AudioEffectLowPassFilter`, **`AudioStreamPolyphonic`** | Trộn âm & DSP hoàn toàn trong luồng C++ Audio riêng biệt |
| **Đa ngôn ngữ chuỗi ngắn** | Tạo `Dictionary` khổng lồ bằng GDScript | **`TranslationServer`** nạp `.po` và gọi `tr()` | Tra cứu C++ hash table, chỉ nạp 1 ngôn ngữ vào RAM |
| **Nén ZSTD, Mã hóa AES, HMAC, SHA-256** | Tự viết AES/SHA/CRC bằng GDScript | **`Crypto`**, **`AESContext`**, **`HMACContext`**, **`HashingContext`**, `PackedByteArray.compress(COMPRESSION_ZSTD)` | Tận dụng thư viện mbedTLS C++ với tốc độ phần cứng native |
| **Tác vụ nền (Save Compaction / Giải nén)** | Nén/mã hóa đồng bộ trên Main Thread hoặc `Thread.new()` thủ công | **`WorkerThreadPool.add_task()`** | Tái sử dụng thread pool hệ thống, không khựng frame |
| **Chuyển vùng & Tải tài nguyên** | `ResourceLoader.load()` đồng bộ gây đứng màn hình | **`ResourceLoader.load_threaded_request()`** + **`load_threaded_get_status()`** | Streaming nền giữ UI mượt ở 60/90/120 FPS |
| **Hoạt ảnh & Chuyển tiếp** | Tự xoay xương `Skeleton3D` trong `_process()` | **`AnimationTree`** (C++ StateMachine / BlendSpace) & **`create_tween()`** (C++ `Tween`) | Đánh giá đường cong Bezier & blend pose ở tốc độ C++ |
| **Thông số màn hình & Cảm biến** | Hardcode độ phân giải hoặc margin tai thỏ | **`DisplayServer`** (`get_display_safe_area()`, `screen_get_refresh_rate()`) & **`Input`** (`get_gyroscope()`, `get_gravity()`) | Tương thích chính xác mọi màn hình Android/iOS |

---

## 2. Ma Trận Collision Layers & Masks Chuẩn C++ (Layers 1–8)

Tuyệt đối không dùng `if body.is_in_group("enemy")` sau khi va chạm; toàn bộ lọc đối tượng thực hiện qua bitmask ở tầng C++ `PhysicsServer3D`:

| Layer Bit | Bitmask Value | Tên Layer | Mục Đích & Quy Tắc Tương Tác |
| :--- | :--- | :--- | :--- |
| `1` | `1 << 0` (`1`) | `Terrain` | Địa hình tĩnh, vách đá, tường thành, sàn đứng |
| `2` | `1 << 1` (`2`) | `PlayerBody` | `CharacterBody3D` của Player (va chạm `Terrain` = `1`) |
| `3` | `1 << 2` (`4`) | `EnemyBody` | `CharacterBody3D` của Quái/Boss (va chạm `Terrain` + đẩy nhẹ nhau) |
| `4` | `1 << 3` (`8`) | `PlayerHurtbox` | Vùng nhận sát thương của Player (lọc bởi truy vấn quái) |
| `5` | `1 << 4` (`16`) | `EnemyHurtbox` | Vùng nhận sát thương của Quái/Boss (lọc bởi `CombatLoop`) |
| `6` | `1 << 5` (`32`) | `LootSensor` | Cảm biến hút vật phẩm rơi (chỉ tương tác Player/Companion) |
| `7` | `1 << 6` (`64`) | `Interactable` | NPC thoại, Cổng chuyển vùng, Rương kho báu |
| `8` | `1 << 7` (`128`) | `CameraOccluder` | Vật cản địa hình làm `ActionCamera` tự thu ngắn tay đòn |
