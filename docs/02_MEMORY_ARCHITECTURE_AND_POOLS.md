# 02. TWO-TIER MEMORY ARCHITECTURE & SEGREGATED POOLS
**DOCUMENT ID:** `DOC-02` | **MODULE PATHS:** `res://source/engine/memory/`, `source/engine/rendering/`, `source/gameplay/combat/` | **DEPENDENCIES:** `DOC-01`

> **CHỈ THỊ KỸ THUẬT CHO AI:** Tài liệu này quy định kiến trúc quản lý bộ nhớ RAM theo tiêu chuẩn các game Mobile thế giới mở AAA (Genshin Impact, Zenless Zone Zero, Wuthering Waves) nhằm đảm bảo hoạt động ổn định trên cả thiết bị tầm trung RAM 4GB (giới hạn cấp phát OS ~1.2GB–1.5GB) lẫn thiết bị cao cấp RAM 12GB+, đồng thời cấm tuyệt đối việc cấp phát rác trong vòng lặp gameplay.

---

## 1. KIẾN TRÚC BỘ NHỚ 2 TẦNG (CHỐNG TRÀN RAM / OOM CRASH TRÊN MÁY 4GB)

Nếu nạp toàn bộ tài nguyên của cả lục địa rộng lớn vào RAM cùng một lúc khi mở ứng dụng, các thiết bị Android/iOS RAM 4GB sẽ bị hệ điều hành thu hồi tiến trình ngay lập tức (Out-Of-Memory Crash). Hệ thống bắt buộc chia tài nguyên làm **2 Tầng Bộ Nhớ** rõ ràng:

### 1.1. Tầng 1 — Bộ Nhớ Thường Trú (`Persistent Resident Memory` — Nạp 1 Lần Lúc Boot)
* **Thời điểm nạp:** Thực hiện duy nhất 1 lần tại màn hình khởi động (`BootScreen`).
* **Thời gian tồn tại:** Giữ cố định trên RAM từ lúc mở game cho đến khi người chơi thoát hẳn ứng dụng (`Graceful Shutdown`).
* **Thành phần bao gồm (~350MB – 450MB RAM):**
  * Toàn bộ mã nguồn Engine & Gameplay (`GameEngine` và các `EngineSubsystem`).
  * Bảng dữ liệu số học tĩnh (`DataRegistry` từ `schemas/*.json`) và chuỗi bản địa hóa (`.po` của ngôn ngữ đang chọn).
  * Mô hình, Rig, AnimationTree và trang bị của **Nhân vật chính (Player)**.
  * Hệ thống giao diện (`CombatHUD`, `CharacterInventoryOverlay`, `SettingsPanel`, Font chữ).
  * Toàn bộ Shaders đã biên dịch sẵn (`ShaderCacheSubsystem` / `PSOPrewarmer`).
  * **4 Bể Đối Tượng Chuyên Biệt** (`ActorPool`, `VFXPool`, `AudioPool`, `FloatingUIPool`).

### 1.2. Tầng 2 — Bộ Nhớ Phân Vùng Thế Giới (`Region / Zone Streaming Memory`)
* **Thời điểm nạp:** Nạp bất đồng bộ qua `ResourceLoader.load_threaded_request()` khi người chơi khởi đầu tại Vùng 1, hoặc khi người chơi di chuyển tới cổng chuyển Vùng (Region Boundary / Portal) sang Vùng 2, Vùng 3...
* **Thành phần bao gồm:**
  * Địa hình chi tiết, kiến trúc đặc thù, kết cấu (Texture) môi trường, thực vật (`MultiMesh`) và Boss đặc thù của riêng Vùng đó.
* **Quy Trình Chuyển Vùng An Toàn (Zero-Leak Region Transition):**
  1. Thu hồi toàn bộ thực thể đang hoạt động của Vùng cũ về các Pool.
  2. Gỡ bỏ Scene/Tài nguyên của Vùng cũ (`queue_free()` và xóa tham chiếu) -> Ép giải phóng bộ nhớ VRAM/RAM của Vùng cũ trước.
  3. Nạp tài nguyên Vùng mới vào RAM và biên dịch bổ sung Shader đặc thù (nếu có) trước khi mở màn hình cho người chơi điều khiển.

---

## 2. PHÂN LOẠI 4 BỂ ĐỐI TƯỢNG CHUYÊN BIỆT (SEGREGATED TYPED POOLS)

Tuyệt đối cấm dùng một bể tổng hợp chung cho mọi loại đối tượng. Hệ thống tách biệt 4 bể độc lập theo ngân sách phần cứng Mobile:

### 2.1. `ActorPool` (`res://source/gameplay/combat/actor_pool.gd`)
* **Đối tượng quản lý:** Thực thể quái vật chiến đấu (`CombatActor`) và Vật phẩm rơi (`LootDrop`).
* **Ngân sách cố định (Cấp phát lúc Boot):**
  * `MAX_ACTIVE_ENEMIES: int = 25`
  * `MAX_LOOT_DROPS: int = 35`
* **Giao diện tái sử dụng (`IPoolableActor`):**
  * `on_spawn_from_pool(config_data: Dictionary, spawn_pos: Vector3) -> void`: Nạp chỉ số từ `DataRegistry`, bật `CollisionShape3D`, đặt `visible = true`, chuyển `process_mode = PROCESS_MODE_INHERIT`.
  * `on_return_to_pool() -> void`: Xóa sạch trạng thái bất lợi (Status Effects), tắt va chạm, đặt `visible = false`, chuyển `process_mode = PROCESS_MODE_DISABLED`, đưa tọa độ về `Vector3(0.0, -500.0, 0.0)`.

### 2.2. `VFXPool` (`res://source/engine/rendering/vfx_pool.gd`)
* **Đối tượng quản lý:** Hiệu ứng hạt (`GPUParticles3D`), vệt chém vũ khí, vòng sóng va chạm.
* **Ngân sách động theo cấu hình `UserSettings.vfx_quality`:**
  * `OFF`: `0` (Chỉ giữ lại vạch cảnh báo đòn đánh nguy hiểm của Boss).
  * `LOW`: `15` instances.
  * `MEDIUM`: `30` instances.
  * `HIGH`: `45` instances.
* **Chính sách Ring-Buffer (Chống sập FPS khi giao tranh hỗn loạn):**
  * Sử dụng con trỏ vòng `_cursor = (_cursor + 1) % _capacity`. Khi toàn bộ bể đang chạy cùng lúc, tự động ngắt và tái sử dụng hiệu ứng cũ nhất thay vì tạo thêm Draw Call làm quá tải GPU Mobile.

### 2.3. `AudioPool` (`res://source/engine/core/audio_pool.gd`)
* **Đối tượng quản lý:** Kênh phát âm thanh 3D (`AudioStreamPlayer3D`).
* **Ngân sách cố định:** `MAX_AUDIO_CHANNELS: int = 20`.
* **Chính sách Priority Stealing:** Âm thanh của Player (chém, né, trúng đòn) luôn được ưu tiên tuyệt đối; nếu 20 kênh đều bận, hệ thống ghi đè lên kênh âm thanh nằm ở khoảng cách xa Camera nhất.

### 2.4. `FloatingUIPool` (`res://source/gameplay/interface/floating_ui_pool.gd`)
* **Đối tượng quản lý:** Nhãn 2D (`Label`) hiển thị số sát thương, hồi máu và chữ "Chí mạng" / "Phản đòn".
* **Ngân sách cố định:** `MAX_FLOATING_LABELS: int = 35` (vận hành theo cơ chế Ring-Buffer, tự ẩn sau `0.75s`).

---

## 3. KIỂM SOÁT NGÂN SÁCH BỘ NHỚ & TỰ ĐỘNG GIẢM TẢI (MEMORY & THERMAL GUARD)

* `MemorySubsystem` (`res://source/engine/memory/memory_subsystem.gd`) theo dõi định kỳ mỗi `5.0s` (không chạy mỗi frame để tránh tốn CPU):
  * Kiểm tra `OS.get_static_memory_usage()` và `Performance.get_monitor(Performance.RENDER_VIDEO_MEM_USED)`.
  * Nếu bật tùy chọn **Dynamic Resolution Scaling (DRS)** trong Settings và FPS trung bình giảm xuống dưới `85%` mục tiêu (do máy nóng hoặc giao tranh quá đông), tự động hạ tạm thời `Render Scale` xuống `10%` và phục hồi lại ngay khi nhiệt độ/FPS ổn định.
