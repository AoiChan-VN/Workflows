# 02. ENGINE KERNEL & MOBILE LIFECYCLE (LÕI KHỞI ĐỘNG & VÒNG ĐỜI THIẾT BỊ)
**DOCUMENT ID:** `DOC-02` | **MODULE PATH:** `res://source/engine/core/` | **DEPENDENCIES:** `DOC-01`

> **MỤC TIÊU KIẾN TRÚC:** Thiết lập bộ khung điều phối trung tâm của Engine (`GameInstance`) để nạp toàn bộ tài nguyên vào RAM **1 lần duy nhất** lúc khởi động, đồng thời kiểm soát chặt chẽ vòng đời hệ điều hành Android/iOS (`PlatformLifecycle`) nhằm bảo vệ dữ liệu người chơi tuyệt đối mà không làm gián đoạn trải nghiệm khi chuyển đổi đa nhiệm.

---

## 1. KIẾN TRÚC `GameInstance` (`source/engine/core/game_instance.gd`)

Trong kiến trúc Studio AAA, `GameInstance` là thực thể Autoload cấp cao nhất tồn tại xuyên suốt từ lúc mở ứng dụng cho đến khi tắt hẳn. `GameInstance` sở hữu các hệ thống con (`Subsystems`) và điều phối chuỗi khởi động (Boot Sequence) theo đúng thứ tự phụ thuộc.

### 1.1. Quy Trình Nạp 1 Lần Vào RAM (Boot-Time Full Pre-Allocation Pipeline)
Khi ứng dụng mở lên tại `res://source/main.tscn`, lớp phủ `BootScreen` hiển thị thanh tiến trình thực tế trong khi `GameInstance` thực thi tuần tự **6 giai đoạn khởi tạo**:

1. **Giai đoạn 1 — Khởi tạo Cấu hình & Kênh Sự kiện (`0% -> 10%`):**
   * Nạp `UserSettings` từ `user://config/preferences.cfg` (nếu chưa có thì tạo mặc định theo cấu hình phần cứng thiết bị).
   * Áp dụng ngay `Render Scale`, `Target FPS` và `Audio Volume` lên Engine.
2. **Giai đoạn 2 — Kiểm tra Cập nhật Nóng Fail-Safe (`10% -> 30%`):**
   * Gọi `PatchDownloader.execute_fail_safe_check()`.
   * Nếu tính năng Hot-Update được bật và có gói `.pck` mới hợp lệ trên CDN -> Tải về, xác thực SHA-256 và gọi `ProjectSettings.load_resource_pack()`.
   * Nếu Offline, lỗi mạng hoặc Dev tắt Hot-Update -> Bỏ qua ngay trong `< 10ms` mà không báo lỗi chặn màn hình.
3. **Giai đoạn 3 — Mở Kho Lưu Trữ & Khôi Phục Dữ Liệu (`30% -> 45%`):**
   * Khởi động `SaveRepository` (`BinaryWalStorage`), đọc tệp `profile.sst` và `world_delta.sst` đã nén ZSTD.
   * Tự động chạy lại (`Replay`) tệp nhật ký `active.wal` để khôi phục dữ liệu đến mili-giây cuối cùng trước lần tắt app gần nhất.
4. **Giai đoạn 4 — Nạp Bảng Dữ Liệu Tĩnh & Bản Địa Hóa (`45% -> 60%`):**
   * `DataRegistry` đọc 100% tệp JSON trong `res://content/schemas/` vào các `Dictionary` định kiểu tĩnh trên RAM (`O(1)` lookup).
   * `LocaleService` chỉ nạp các tệp chuỗi ngắn (`.po`) của ngôn ngữ hiện tại vào `TranslationServer` C++.
5. **Giai đoạn 5 — Biên Dịch Trước Toàn Bộ Shaders (`60% -> 75%`):**
   * `PSOPrewarmer` đưa toàn bộ `Material` chứa `.gdshader` (nhân vật, quái, gió thực vật, nước, VFX) lên các `QuadMesh` ẩn và render 2 khung hình để ép GPU driver (Vulkan/GLES3) biên dịch sẵn 100% mã máy Shader.
6. **Giai đoạn 6 — Cấp Phát Tĩnh Các Bể Đối Tượng Chuyên Biệt (`75% -> 100%`):**
   * Khởi tạo theo từng mẻ nhỏ (batch) mỗi khung hình để thanh loading chạy mượt:
     * `ActorPool`: Cấp phát sẵn `25` Quái vật (`CombatActor`) + `35` Vật phẩm rơi (`LootDrop`).
     * `VFXPool`: Cấp phát sẵn `40` Hiệu ứng hạt/vệt chém.
     * `AudioPool`: Cấp phát sẵn `20` Kênh phát âm thanh 3D (`AudioStreamPlayer3D`).
     * `FloatingUIPool`: Cấp phát sẵn `35` Nhãn số sát thương 2D.
   * **Chốt khóa bộ nhớ:** Sau khi đạt `100%`, `GameInstance` khóa trạng thái khởi tạo. Từ giây phút này trở đi, dung lượng RAM của game giữ nguyên một đường thẳng ổn định cho đến khi thoát ứng dụng.

---

## 2. KIẾN TRÚC VÒNG ĐỜI MOBILE (`source/engine/core/platform_lifecycle.gd`)

Hệ điều hành Android và iOS có cơ chế quản lý tiến trình khác hoàn toàn với máy tính PC. `PlatformLifecycle` bắt chặn toàn bộ tín hiệu hệ thống (`_notification`) để xử lý chính xác 3 tình huống thực tế của người chơi di động:

### 2.1. Tình Huống 1: Tạm Ẩn Ứng Dụng (Background Suspend)
* **Hành vi người dùng:** Đang chơi thì bấm nút **Home**, vuốt thanh điều hướng để chuyển sang **lướt Web, xem YouTube, trả lời tin nhắn**, có cuộc gọi đến, hoặc bấm nút nguồn **tắt màn hình**.
* **Tín hiệu hệ điều hành:** `NOTIFICATION_APPLICATION_PAUSED` và `NOTIFICATION_APPLICATION_FOCUS_OUT`.
* **Quy trình xử lý của `PlatformLifecycle`:**
  1. Đặt cờ `_is_suspended = true`.
  2. Tạm dừng ngay vòng lặp chiến đấu 60Hz (`get_tree().paused = true`) để nhân vật không bị quái đánh chết khi người chơi đang nghe điện thoại.
  3. Tắt toàn bộ kênh âm thanh (`AudioServer.set_bus_mute(0, true)`) để không phát nhạc nền đè lên ứng dụng khác và tiết kiệm pin.
  4. Phát tín hiệu `GameplayEvents.sync_world_to_storage` và gọi `SaveRepository.checkpoint_flush()` để nén dữ liệu hiện tại xuống ổ cứng (phòng trường hợp sau đó người chơi vuốt tắt app từ trình đa nhiệm).
  5. **NGHIÊM CẤM giải phóng RAM hay xóa Pool.** Toàn bộ trạng thái thế giới và nhân vật được giữ nguyên vẹn trên bộ nhớ.

### 2.2. Tình Huống 2: Quay Lại Ứng Dụng (Foreground Resume)
* **Hành vi người dùng:** Mở lại biểu tượng game hoặc chạm vào thẻ game trong trình đa nhiệm.
* **Tín hiệu hệ điều hành:** `NOTIFICATION_APPLICATION_RESUMED` và `NOTIFICATION_APPLICATION_FOCUS_IN`.
* **Quy trình xử lý của `PlatformLifecycle`:**
  1. Đặt cờ `_is_suspended = false`.
  2. Mở lại âm thanh (`AudioServer.set_bus_mute(0, false)`).
  3. Bỏ tạm dừng (`get_tree().paused = false`).
  4. Người chơi tiếp tục điều khiển ngay lập tức tại đúng khung hình họ đã rời đi với **0 giây chờ đợi**.

### 2.3. Tình Huống 3: Thoát Hẳn Trò Chơi (Graceful Shutdown)
* **Hành vi người dùng:** Nhấn nút **Thoát Game** trong Menu Cài đặt, hoặc nhấn nút **Back** vật lý/cử chỉ trên Android (`NOTIFICATION_WM_GO_BACK_REQUEST`) và chọn "Đồng ý thoát".
* **Tín hiệu hệ điều hành:** `NOTIFICATION_WM_CLOSE_REQUEST` (đã bị chặn tự động tắt bằng `get_tree().set_auto_accept_quit(false)`).
* **Quy trình xử lý tuần tự 4 bước (Có giao diện khóa màn hình `ShutdownScreen`):**
  * **Bước 1 (`25%`):** Khóa mọi thao tác cảm ứng, hiện bảng thông báo *"Đang lưu tiến trình và đóng trò chơi an toàn, vui lòng không tắt nguồn..."*, dừng vòng lặp vật lý 60Hz (`get_tree().paused = true`).
  * **Bước 2 (`50%`):** Thu thập toàn bộ biến động mới nhất từ `WorldState` và `PlayerState` đẩy vào `SaveRepository`.
  * **Bước 3 (`85%`):** Thực thi `SaveRepository.finalize_and_close()`: Sao lưu file cũ sang `backup_prev.sst`, nén ZSTD dữ liệu mới ra file tạm `.tmp`, thực hiện **Atomic Rename** đè lên file chính, làm sạch `active.wal` và đóng toàn bộ File Handle xuống ổ cứng.
  * **Bước 4 (`100%`):** Gọi `GameInstance.release_all_subsystems()` để giải phóng tuần tự `ActorPool`, `VFXPool`, `AudioPool`, `FloatingUIPool` -> Chờ 0.2s xác nhận -> Gọi `get_tree().quit()`.

---

## 3. HỆ THỐNG SỰ KIỆN & CẤU HÌNH LÕI (`source/engine/core/`)

### 3.1. `gameplay_events.gd` (`GameplayEvents` — Autoload)
* Kênh tín hiệu trung tâm giúp các module giao tiếp với nhau mà không cần tham chiếu chéo (Decoupled Architecture):
  * `signal sync_world_to_storage` (Yêu cầu các hệ thống đẩy dữ liệu mới nhất vào `SaveRepository` trước khi lưu).
  * `signal exit_confirmation_requested` (Yêu cầu UI mở hộp thoại xác nhận thoát game khi bấm nút Back trên Android).
  * `signal render_distance_changed(new_radius: int)` (Thông báo cho `WorldCullingGrid` và `EnvironmentFX` cập nhật vùng nhìn ngay khi kéo thanh trượt trong Settings).
  * `signal damage_dealt(world_pos: Vector3, amount: int, is_crit: bool)` (Kích hoạt `FloatingUIPool` hiện số sát thương và `VFXPool` phát hiệu ứng trúng đòn).
  * `signal hit_stop_requested(duration: float, time_scale: float)` (Kích hoạt hiệu ứng khựng khung hình va chạm trong `CombatClock`).

### 3.2. `user_settings.gd` (`UserSettings` — Autoload)
* Quản lý tệp `user://config/preferences.cfg` qua lớp `ConfigFile` chuẩn của Godot:
  * `quality_preset: int` (`0`: Tiết kiệm pin, `1`: Cân bằng, `2`: Mượt 60 FPS, `3`: Cực đại).
  * `chunk_render_radius: int` (Mặc định `4`, giới hạn `2` đến `8` Chunks).
  * `render_scale_3d: float` (Mặc định `0.85`, giới hạn `0.6` đến `1.0`, áp dụng qua `get_viewport().scaling_3d_scale`).
  * `target_fps: int` (`30` hoặc `60`, áp dụng qua `Engine.max_fps`).
  * `master_volume: float`, `bgm_volume: float`, `sfx_volume: float` (`0.0` đến `1.0`).
  * `camera_sensitivity: float` (Mặc định `1.0`).
  * `auto_lock_on: bool` (Mặc định `true`).
