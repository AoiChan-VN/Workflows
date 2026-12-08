# MASTER TECHNICAL SPECIFICATION — MOBILE ACTION-RPG STUDIO ARCHITECTURE (v6.0)
**ENGINE:** GODOT 4.7.2 STABLE (GDSCRIPT 2.0) | **RENDERER:** MOBILE / GLES3 (VULKAN MOBILE)
**TARGET PLATFORMS:** ANDROID (API 24+) / iOS (15.0+) — LANDSCAPE ONLY
**GAME MODE:** 100% PURE SINGLEPLAYER OFFLINE MOBILE (NO PC / NO GAME SERVER / NO MULTIPLAYER)
**CORE ARCHITECTURE:** BOOT-TIME FULL PRE-ALLOCATION + SPATIAL CULLING GRID + 60Hz ACTION COMBAT + LOCAL LEVELDB (WAL/ZSTD) + FAIL-SAFE STATIC CDN HOT-UPDATE

---

## PHẦN 1: QUY TẮC BẤT DI BẤT DỊCH & RÀNG BUỘC KỸ THUẬT (AAA STUDIO STANDARDS)

Mọi hệ thống, tệp mã nguồn, cấu trúc dữ liệu và cảnh (Scene) được sinh ra cho dự án này **BẮT BUỘC** tuân thủ tuyệt đối 10 nguyên tắc sau:

1. **100% Pure Offline Singleplayer Mobile (Loại bỏ hoàn toàn PC, Server & Multiplayer):**
   * Không tồn tại `dedicated.tscn`, không cấu hình export PC, không tích hợp bất kỳ hệ thống mạng Multiplayer/Co-op/WebRTC/ENet nào.
   * Game khởi chạy từ một điểm vào duy nhất (`res://source/main.tscn`) và vận hành 100% độc lập trên thiết bị di động kể cả khi bật chế độ máy bay (Offline hoàn toàn).
2. **Nạp 1 Lần Vào RAM Lúc Khởi Động (Zero-Runtime-Allocation):**
   * Toàn bộ tài nguyên nghệ thuật, bảng thông số cân bằng, gói cập nhật `.pck` (nếu có), biên dịch Shader (PSO Pre-warming) và các bể đối tượng chuyên biệt (Pools) được nạp và cấp phát **1 lần duy nhất** tại màn hình khởi động (`BootScreen`).
   * **CẤM TUYỆT ĐỐI** gọi `load()`, `ResourceLoader.load()`, `.instantiate()`, hoặc `.queue_free()` trong lúc đang chiến đấu hoặc di chuyển ngoài thế giới mở. Mọi đối tượng động chỉ vận hành qua cơ chế **Lấy từ Pool -> Bật hiển thị (`visible = true`) -> Tắt hiển thị (`visible = false`) -> Trả về Pool**.
3. **Phân Loại Bể Đối Tượng Chuyên Biệt (Segregated Typed Pools — Chuẩn AAA):**
   * Tuyệt đối không dùng một bể tổng hợp cho mọi loại Node. Phải tách biệt hoàn toàn 4 bể độc lập theo ngân sách phần cứng Mobile:
     * `ActorPool` (`source/gameplay/combat/actor_pool.gd`): Quản lý Quái vật (`CombatActor`) và Vật phẩm rơi (`LootDrop`).
     * `VFXPool` (`source/engine/rendering/vfx_pool.gd`): Quản lý hiệu ứng hạt, vệt chém, va chạm với cơ chế **Ring-Buffer** (tự động thu hồi hiệu ứng cũ nhất nếu vượt ngưỡng GPU).
     * `AudioPool` (`source/engine/core/audio_pool.gd`): Quản lý các kênh phát âm thanh 3D (`AudioStreamPlayer3D`) tái sử dụng.
     * `FloatingUIPool` (`source/gameplay/interface/floating_ui_pool.gd`): Quản lý các nhãn số sát thương 2D bay lên màn hình.
4. **Bản Chất Của Chunks (Spatial Culling Grid — Tuyệt Đối Không Phải Map `.tscn`):**
   * Thế giới là một thực thể dữ liệu thống nhất và duy nhất (`WorldState`).
   * **Chunk (`32m x 32m`) chỉ là các ô lưới không gian ảo (Spatial Visibility Cells)** đóng vai trò bộ lọc hiển thị quanh người chơi.
   * **Chunk KHÔNG CÓ QUYỀN thay đổi dữ liệu thế giới** (không tự sinh quái, không tự lưu trạng thái địa hình, không được tách thành các file `.tscn` địa hình nhỏ).
   * `WorldCullingGrid` chỉ thực hiện đúng một nhiệm vụ: Kiểm tra tọa độ các đối tượng hiển thị của thế giới; ô lưới nào nằm trong bán kính `Render Distance` (tùy chỉnh từ `2` đến `8` Chunks trong Settings) thì **BẬT (`visible = true`, `PROCESS_MODE_INHERIT`)**, ô lưới nào ra ngoài bán kính thì **TẮT (`visible = false`, `PROCESS_MODE_DISABLED`)**.
5. **Vòng Đời Ứng Dụng Mobile (`PlatformLifecycle` — Phân Biệt Tạm Ẩn App vs Thoát Hẳn Game):**
   * **Trường hợp A — Người dùng về màn hình chính (Home), chuyển sang lướt web, xem phim, nghe gọi hoặc khóa màn hình (`NOTIFICATION_APPLICATION_PAUSED` / `NOTIFICATION_APPLICATION_FOCUS_OUT`):**
     * Đây là trạng thái **Suspend (Tạm ngưng)**, **KHÔNG PHẢI** thoát game.
     * Hệ thống thực hiện: Tạm dừng vòng lặp 60Hz (`get_tree().paused = true`), tắt tiếng tổng (`AudioServer.set_bus_mute(0, true)`), và ghi **Checkpoint Save Atomic** xuống đĩa để phòng hờ người dùng vuốt tắt app từ đa nhiệm.
     * **NGHIÊM CẤM** giải phóng RAM hay xóa Pool ở trạng thái này. Khi người dùng quay lại app (`NOTIFICATION_APPLICATION_RESUMED`), game mở tiếng và tiếp tục chạy ngay lập tức tại đúng khung hình cũ.
   * **Trường hợp B — Người dùng chủ động nhấn nút "Thoát Game" (`NOTIFICATION_WM_CLOSE_REQUEST` hoặc xác nhận từ `NOTIFICATION_WM_GO_BACK_REQUEST`):**
     * Hiển thị lớp phủ khóa toàn màn hình (`ShutdownScreen`) với thông báo: *"Đang lưu dữ liệu an toàn, vui lòng không tắt ứng dụng..."*.
     * Thực thi tuần tự 4 bước có thanh tiến trình: Dừng mô phỏng 60Hz (25%) -> Đồng bộ toàn bộ `WorldState` vào `SaveRepository` (50%) -> Nén ZSTD, ghi Atomic Rename & đóng File Handle (85%) -> Giải phóng tuần tự các Pool trên RAM (100%) -> Gọi `get_tree().quit()`.
6. **Tốc Độ Mô Phỏng Chiến Đấu 60Hz (Không Dùng 20Hz):**
   * Vòng lặp chiến đấu chạy cố định ở **60Hz (`16.67ms/tick`)** tại `physics/common/physics_ticks_per_second = 60`.
   * Tích hợp **Input Buffering (`0.15s`)** để ghi nhận thao tác bấm nút trước khi đòn đánh cũ kết thúc, và **Hit-Stop (`time_scale = 0.05` trong `0.04s`)** để tạo cảm giác va chạm vật lý đầm tay.
7. **Hệ Thống Lưu Trữ Cục Bộ Chuẩn LevelDB (Zero-VPS Cost):**
   * Không sử dụng VPS/MySQL để lưu dữ liệu người chơi.
   * Sử dụng `BinaryWalStorage` kết hợp **MemTable (RAM)** + **Write-Ahead Log (`active.wal` ghi nối tiếp kèm mã băm CRC32 trong `< 0.15ms`)** + **Compacted SSTable (`profile.sst`, `world_delta.sst` nén ZSTD với cơ chế ghi tạm `.tmp` rồi `rename_absolute` chống hỏng file khi sập nguồn)**.
8. **Hạ Tầng Cập Nhật Nóng An Toàn Tuyệt Đối & Độc Lập Cấu Hình (Fail-Safe & Zero-Coupling CDN):**
   * **Công tắc Bật/Tắt chủ động:** Quản lý qua cờ `hot_update_enabled` trong `res://content/schemas/live_ops_config.json`. Khi Dev đặt `false`, hệ thống bỏ qua toàn bộ kiểm tra mạng và khởi động ngay lập tức.
   * **Cơ chế Fail-Safe (Không bao giờ chặn/dừng game):** Nếu bật Hot-Update nhưng người chơi mất mạng (Offline), URL trống, lỗi HTTP (404/500), timeout, hoặc trên server chưa có bản vá mới (`has_active_patch == false` hoặc `patch_url == ""`), hệ thống **không bao giờ báo lỗi dừng ứng dụng** mà lập tức chuyển sang bước nạp RAM tiếp theo bằng dữ liệu hiện có.
   * **Tách biệt hoàn toàn hạ tầng lưu trữ:** Mọi URL (Cloudflare Pages, GitHub Pages, R2/S3 Storage, trang Wiki, trang Tin tức) đều nằm gọn trong `live_ops_config.json`. Khi Dev đổi tên miền Web hoặc đổi kho lưu trữ file `.pck`, **chỉ cần thay URL trong file JSON này**, tuyệt đối không phải sửa code của bất kỳ hệ thống nào khác.
   * **Rolling Single File:** Thư mục `user://patches/` luôn chỉ giữ duy nhất 1 file `active_patch.pck` (mã hóa AES-256, xác thực SHA-256). Tải xong bản mới -> Xác thực SHA-256 -> Xóa sạch file cũ -> Đổi tên thành `active_patch.pck`.
9. **Quy Trình Dữ Liệu & Đa Ngôn Ngữ Chuẩn Studio:**
   * Thiết kế số liệu trên **Excel (`.xlsx`)** -> Export sang **JSON** (`res://content/schemas/`). Không đưa trực tiếp file `.xlsx` hay `.pdf` vào gói cài đặt game.
   * Đa ngôn ngữ tách biệt 2 tầng:
     * **Chuỗi ngắn (UI, HUD, Tên vật phẩm, Tên kỹ năng):** Dùng chuẩn **GNU Gettext (`.po`)** viết thuần text (chỉnh sửa trực tiếp trên GitHub Web hoặc Notepad), nạp vào `TranslationServer` C++ của Godot.
     * **Văn bản dài (Truyền thuyết vật phẩm, cốt truyện, thư từ):** Tách thành từng file **`.bbcode`** riêng lẻ trong `res://content/locales/<lang>/lore/`, chỉ tải khi người chơi bấm xem chi tiết và giải phóng ngay khi đóng bảng.
10. **Chốt Chặn Kỹ Thuật Godot 4.7.2 (Cấm Lỗi Biên Dịch & Runtime):**
    * **100% Static Typing:** Khai báo tường minh mọi kiểu biến, tham số và kiểu trả về (`Array[Node3D]`, `Dictionary[StringName, Variant]`).
    * Ép kiểu `float()` trước mọi phép chia số nguyên để tránh cảnh báo/lỗi `INTEGER_DIVISION`.
    * Sử dụng `HashingContext` (`HASH_SHA256` / `HASH_MD5`) + `.hex_encode()`, tuyệt đối không gọi `.md5_text()` trực tiếp trên `PackedByteArray`.
    * Kiểm tra `dir.length_squared() > 0.001` và `absf(dir.normalized().dot(Vector3.UP)) < 0.98` trước khi gọi `Basis.looking_at()`.
    * Sử dụng `Viewport.SCALING_3D_MODE_BILINEAR` cho thanh trượt Render Scale trên Mobile Renderer.

---

## PHẦN 2: QUY HOẠCH CÂY THƯ MỤC CHUẨN STUDIO (`res://` VÀ `user://`)

### 2.1. Cấu Trúc Thư Mục Mã Nguồn & Tài Nguyên (`res://` — Read-Only Bundle)

```text
res://
├── project.godot                                [Cấu hình chuẩn Mobile: 60Hz, GLES3/Mobile, Landscape]
│
├── content/                                     [TẦNG 3: NỘI DUNG GAME, NGHỆ THUẬT & DỮ LIỆU TĨNH]
│   ├── art/                                     [Tài nguyên 3D/2D tách biệt hoàn toàn khỏi mã nguồn]
│   │   ├── characters/                          (Mesh, Skeleton, AnimationTree của Player & Mobs)
│   │   ├── environments/                        (Mesh địa hình liên tục, kiến trúc, đá, props)
│   │   ├── vegetation/                          (Mesh cây, cỏ tối ưu cho MultiMeshInstance3D)
│   │   ├── items/                               (Mesh vũ khí, vật phẩm rơi 3D, icon trang bị 2D)
│   │   └── liquids/                             (Normal map, texture mặt nước & dung nham)
│   ├── vfx/                                     (Particle textures, mesh trails, impact decals)
│   ├── shaders/                                 [Shader tối ưu riêng cho GPU Mobile Adreno/Mali/Apple]
│   │   ├── toon_mobile.gdshader                 (Cel-shading 2 nấc + Rim Light + Hit Flash)
│   │   ├── vegetation_wind.gdshader             (Vertex displacement gió theo global parameter)
│   │   └── stylized_water.gdshader              (Dual-layer normal scroll + depth shore foam)
│   ├── audio/                                   (BGM nén OGG, SFX chiến đấu nén WAV/OGG)
│   ├── fonts/                                   (Font chữ hỗ trợ đầy đủ tiếng Việt & đa ngôn ngữ)
│   ├── schemas/                                 [Dữ liệu JSON chuẩn hóa xuất từ Excel & Config CDN]
│   │   ├── live_ops_config.json                 (Công tắc Bật/Tắt Hot-Update & URL Web/CDN tách biệt)
│   │   ├── items.json                           (Thông số vũ khí, giáp, vật phẩm tiêu hao)
│   │   ├── skills.json                          (Frame data, sát thương, hồi chiêu, VFX ID)
│   │   ├── actors.json                          (Chỉ số HP, tốc độ, tầm nhìn AI của quái)
│   │   └── quality_tiers.json                   (Preset đồ họa: Tiết kiệm pin / Cân bằng / Mượt / Cực đại)
│   └── locales/                                 [Hệ thống Đa ngôn ngữ 2 tầng]
│       ├── vi/
│       │   ├── strings/
│       │   │   ├── ui_hud.po                    (Văn bản giao diện, nút bấm, thông báo)
│       │   │   └── catalog.po                   (Tên ngắn vật phẩm, kỹ năng, quái vật)
│       │   └── lore/                            (Văn bản dài load theo yêu cầu, không chiếm RAM)
│       │       ├── items/
│       │       │   └── sword_origin.bbcode
│       │       └── quests/
│       │           └── chapter_01.bbcode
│       └── en/
│           ├── strings/
│           │   ├── ui_hud.po
│           │   └── catalog.po
│           └── lore/
│               └── ...
│
└── source/                                      [MÃ NGUỒN PHÂN TÁCH LÕI ENGINE VS LÕI GAMEPLAY]
├── engine/                                  [TẦNG 1: HẠ TẦNG ENGINE DÙNG CHUNG]
│   ├── core/
│   │   ├── game_instance.gd                 (Autoload: Thực thể trung tâm điều phối Boot & Subsystems)
│   │   ├── platform_lifecycle.gd            (Autoload: Xử lý Suspend khi ẩn app vs Graceful Shutdown)
│   │   ├── gameplay_events.gd               (Autoload: Kênh tín hiệu nội bộ 0 cấp phát rác)
│   │   ├── user_settings.gd                 (Autoload: Lưu/Nạp cấu hình Graphics, Culling, Audio)
│   │   └── audio_pool.gd                    (Bể tái sử dụng AudioStreamPlayer3D & SFX)
│   ├── storage/
│   │   ├── binary_wal_storage.gd            (Lõi lưu trữ MemTable + WAL CRC32 + ZSTD Atomic Write)
│   │   └── save_repository.gd               (Quản lý đọc/ghi Slot Save, Backup & khôi phục lỗi)
│   ├── live_ops/
│   │   ├── patch_downloader.gd              (Fail-Safe Hot-Update: Tắt/bật được, không treo khi thiếu link)
│   │   └── portal_bridge.gd                 (Mở trang Giới thiệu/Wiki/Hướng dẫn từ URL trong config)
│   ├── rendering/
│   │   ├── pso_prewarmer.gd                 (Biên dịch trước 100% Shaders lúc Boot chống giật khung hình)
│   │   ├── vfx_pool.gd                      (Bể tái sử dụng Particles/Trails với cơ chế Ring-Buffer)
│   │   └── environment_fx.gd                (Điều khiển tham số gió, sóng nước, sương mù tầm xa)
│   └── spatial/
│       └── world_culling_grid.gd            (Lưới tọa độ ảo 32x32m lọc Bật/Tắt hiển thị quanh Player)
│
├── gameplay/                                [TẦNG 2: LÕI GAMEPLAY ACTION-RPG 60Hz]
│   ├── data/
│   │   ├── data_registry.gd                 (Autoload: Kho dữ liệu tĩnh O(1) đọc từ schemas/*.json)
│   │   └── locale_service.gd                (Nạp .po vào TranslationServer & đọc .bbcode theo yêu cầu)
│   ├── world/
│   │   ├── world_state.gd                   (Nguồn chân lý duy nhất giữ toàn bộ trạng thái thế giới)
│   │   └── world_scene.tscn                 (Bản đồ thế giới liên tục duy nhất chứa Mesh & MultiMesh)
│   ├── combat/
│   │   ├── combat_clock.gd                  (Vòng lặp 60Hz cố định, Hit-Stop, Input Buffer 150ms)
│   │   ├── combat_formulas.gd               (Công thức sát thương, chí mạng, kháng cự - static func)
│   │   └── actor_pool.gd                    (Bể đối tượng chuyên biệt cho Quái vật & Vật phẩm rơi)
│   ├── actors/
│   │   ├── action_camera.gd                 (Camera hành động góc nhìn thứ 3, Lock-on, chống xuyên tường)
│   │   ├── combat_actor.gd                  (Lớp nền nhân vật/quái: Sockets vũ khí, Hit-flash, State)
│   │   └── loot_drop.gd                     (Vật phẩm rơi tự hút về phía người chơi)
│   └── interface/
│       ├── boot_screen.tscn/.gd             (Màn hình Loading nạp toàn bộ RAM & biên dịch Shader)
│       ├── shutdown_screen.tscn/.gd         (Lớp phủ khóa màn hình chờ lưu xong khi thoát game)
│       ├── combat_hud.tscn/.gd              (HUD Mobile 2026-2027: Minimap, HP mảnh, Nút hình quạt)
│       ├── touch_rig.gd                     (Dynamic Floating Joystick & Vuốt xoay Camera mượt)
│       ├── floating_ui_pool.gd              (Bể tái sử dụng nhãn số sát thương 2D)
│       └── settings_panel.tscn/.gd          (Cài đặt Đồ họa, Bán kính Culling 2-8, Âm thanh, Điều khiển)
│
└── main.tscn/.gd                            [ĐIỂM KHỞI CHẠY DUY NHẤT CỦA TRÒ CHƠI]
```

2.2. Cấu Trúc Thư Mục Bộ Nhớ Thiết Bị (user:// — Writable Private Storage)

```text
user:// 
├── saves/                                       [Dữ liệu tiến trình người chơi - Chống hỏng file] 
│   ├── meta.bin                                 (Thông tin tóm tắt các slot: Cấp độ, thời gian chơi) 
│   └── slot_0/ 
│       ├── profile.sst                          (Dữ liệu nhân vật, túi đồ, nhiệm vụ đã nén ZSTD) 
│       ├── world_delta.sst                      (Biến động thế giới: rương đã mở, boss đã hạ) 
│       ├── active.wal                           (Write-Ahead Log ghi nối tiếp thời gian thực + CRC32) 
│       └── backup_prev.sst                      (Bản sao lưu tự động của lần lưu thành công liền trước) 
│ ├── patches/                                     [Cập nhật nóng từ Cloudflare/GitHub Pages - Single File] 
│   ├── manifest.json                            (Lưu patch_version hiện tại & mã SHA-256 chuẩn) 
│   └── active_patch.pck                         (Duy nhất 1 gói vá tích lũy đã mã hóa AES-256) 
│ ├── config/                                      [Cài đặt cá nhân của người chơi] 
│   └── preferences.cfg                          (Preset đồ họa, Culling Radius 2-8, Render Scale, Âm thanh)
│ ├── cache/                                       [Bộ nhớ đệm tạm - An toàn để xóa khi dọn bộ nhớ] 
│   └── web_banners/                             (Ảnh sự kiện, tin tức tải từ trang Web tĩnh) 
│ └── logs/                                        [Nhật ký vận hành & chẩn đoán lỗi] 
└── session_latest.log                       (Ghi nhận lỗi runtime để hỗ trợ kỹ thuật) 
```

PHẦN 3: CẤU HÌNH project.godot CHUẨN STUDIO AAA (60Hz MOBILE)

```ini
config_version=5
[application]
config/name="MobileActionRPG"
run/main_scene="res://source/main.tscn"
config/features=PackedStringArray("4.7", "Mobile")
[autoload]
GameplayEvents="*res://source/engine/core/gameplay_events.gd"
UserSettings="*res://source/engine/core/user_settings.gd"
DataRegistry="*res://source/gameplay/data/data_registry.gd"
PlatformLifecycle="*res://source/engine/core/platform_lifecycle.gd"
GameInstance="*res://source/engine/core/game_instance.gd"
[display]
window/size/viewport_width=1280
window/size/viewport_height=720
window/stretch/mode="canvas_items"
window/stretch/aspect="expand"
window/handheld/orientation=6
[input_devices]
pointing/emulate_touch_from_mouse=true
[physics]
common/physics_ticks_per_second=60
common/max_physics_steps_per_frame=4
[rendering]
renderer/rendering_method="mobile"
renderer/rendering_method.mobile="gl_compatibility"
textures/vram_compression/import_etc2_astc=true
scaling_3d/mode=0
scaling_3d/scale=1.0
anti_aliasing/quality/msaa_3d=0
shadows/directional_shadow/size=2048
environment/defaults/default_clear_color=Color(0.08, 0.1, 0.14, 1)
```

PHẦN 4: ĐẶC TẢ CHI TIẾT CÁC PHÂN HỆ LÕI (TẦNG 1: source/engine/)

4.1. Thực Thể Trung Tâm & Vòng Đời Thiết Bị (source/engine/core/)

• game_instance.gd (GameInstance):
	• Đóng vai trò thực thể điều phối cấp cao nhất của trò chơi (tương đương UGameInstance trong kiến trúc AAA).
	• Sở hữu và khởi tạo tuần tự các Subsystem cốt lõi tại màn hình BootScreen: SaveRepository, PatchDownloader, DataRegistry, LocaleService, PSOPrewarmer, ActorPool, VFXPool, AudioPool, FloatingUIPool, WorldCullingGrid.
	• Đảm bảo toàn bộ tài nguyên được nạp 1 lần duy nhất vào RAM trước khi mở khóa giao diện người chơi.
• platform_lifecycle.gd (PlatformLifecycle):
	• Kiểm soát toàn bộ tín hiệu vòng đời của Android/iOS (_notification(what)):
	• Lúc khởi tạo, gọi get_tree().set_auto_accept_quit(false) để ngăn hệ điều hành đóng tiến trình đột ngột khi chưa lưu xong.
	• Khi nhận NOTIFICATION_APPLICATION_PAUSED / NOTIFICATION_APPLICATION_FOCUS_OUT (người chơi nhấn nút Home, chuyển sang lướt web/xem phim, nghe gọi, tắt màn hình):
		• Đặt _is_suspended = true, tạm dừng cây xử lý (get_tree().paused = true), tắt tiếng tổng (AudioServer.set_bus_mute(0, true)).
		• Phát tín hiệu GameplayEvents.sync_world_to_storage và gọi SaveRepository.checkpoint_flush() để nén dữ liệu hiện tại xuống ổ cứng phòng hờ người dùng vuốt tắt app từ đa nhiệm.
		• Tuyệt đối không giải phóng RAM hay xóa Pool. Khi nhận NOTIFICATION_APPLICATION_RESUMED, mở tiếng và tiếp tục chạy ngay tại đúng khung hình cũ.
	• Khi nhận NOTIFICATION_WM_GO_BACK_REQUEST (nút Back trên Android):
		• Phát tín hiệu GameplayEvents.exit_confirmation_requested để mở hộp thoại hỏi xác nhận thoát game.
	• Khi xác nhận Thoát Game (request_graceful_shutdown()):
		• Hiển thị ShutdownScreen khóa toàn bộ thao tác chạm với thông báo: "Đang lưu tiến trình và đóng trò chơi an toàn...".
		• Chạy tuần tự 4 bước có thanh tiến trình: Dừng mô phỏng 60Hz (25%) -> Đồng bộ toàn bộ WorldState vào SaveRepository (50%) -> Nén ZSTD, ghi Atomic Rename & đóng File Handle (85%) -> Giải phóng tuần tự các Pool trên RAM (100%) -> Gọi get_tree().quit().

4.2. Phân Hệ Lưu Trữ Chuẩn LevelDB (source/engine/storage/)

• binary_wal_storage.gd (BinaryWalStorage):
	• Vận hành theo mô hình LSM-Tree thu gọn gồm _memtable: Dictionary[String, Variant] trên RAM (O(1)) và tệp nhật ký ghi nối tiếp active.wal trên đĩa.
	• Ghi thời gian thực (put(key, value, immediate_flush)):
		• Cập nhật _memtable[key] = value.
		• Đóng gói {k, v} bằng var_to_bytes(), tính mã kiểm tra toàn vẹn 32-bit bằng HashingContext (HASH_SHA256 lấy 4 byte đầu).
		• Ghi nối tiếp vào cuối active.wal theo định dạng nhị phân: [MAGIC_HEADER: 4 bytes (0x47444C44)] + [PAYLOAD_SIZE: 4 bytes] + [CHECKSUM: 4 bytes] + [PAYLOAD_BYTES]. Thời gian thực thi < 0.15ms.
	• Nén & Ghi An Toàn (compact_to_sstable(target_path)):
		• Nén toàn bộ _memtable bằng FileAccess.COMPRESSION_ZSTD.
		• Sao lưu tệp cũ sang backup_prev.sst.
		• Ghi dữ liệu nén vào target_path + ".tmp", gọi .flush() và .close().
		• Dùng DirAccess.rename_absolute() đổi tên tệp .tmp thành target_path (Atomic Rename chống hỏng file khi sập nguồn).
		• Làm trống active.wal.
	• Phục hồi khi khởi động (open()):
		• Đọc target_path (nếu hỏng checksum tự động khôi phục từ backup_prev.sst), sau đó chạy lại (replay) các bản ghi hợp lệ trong active.wal cho đến mili-giây cuối cùng.

4.3. Phân Hệ Cập Nhật Nóng Fail-Safe & Tách Biệt Cấu Hình (source/engine/live_ops/)

• Tệp cấu hình độc lập (res://content/schemas/live_ops_config.json):
	• Toàn bộ công tắc Bật/Tắt và URL hạ tầng Web/CDN được gom vào tệp này. Khi Dev đổi tên miền Cloudflare Pages, đổi sang GitHub Pages, hoặc đổi kho lưu trữ file .pck, chỉ cần thay URL trong tệp JSON này, không đụng chạm bất kỳ dòng code nào:json

```json
{
  "hot_update_enabled": true,
  "request_timeout_sec": 4.0,
  "primary_manifest_url": "https://pages.dev",
  "fallback_manifest_url": "https://github.io",
  "portal_home_url": "https://pages.dev",
  "portal_wiki_url": "https://pages.dev",
  "portal_guide_url": "https://pages.dev"
}
```

• Tệp điều khiển trên Web tĩnh (version.json):
  json { "has_active_patch": true, "patch_version": 1, "patch_url": "https://pages.dev", "patch_sha256": "8f434346648f6b96df89dda901c5176b10a6d83961dd3c1ac88b59b2dc327aa4", "patch_size_bytes": 3845120 }   
• Quy trình patch_downloader.gd (Đảm bảo KHÔNG BAO GIỜ làm dừng ứng dụng):
	1. Đọc live_ops_config.json. Nếu hot_update_enabled == false hoặc cả 2 URL manifest đều rỗng -> Bỏ qua ngay bước kiểm tra mạng, chỉ mount user://patches/active_patch.pck (nếu đã tồn tại hợp lệ) rồi chuyển sang bước nạp RAM tiếp theo.
	2. Kiểm tra tính toàn vẹn của user://patches/active_patch.pck hiện có trên máy bằng mã SHA-256 trong manifest.json. Nếu bị người dùng chỉnh sửa làm sai mã băm -> Xóa ngay file bị sửa đó.
	3. Gửi HTTPRequest tới primary_manifest_url (timeout 4s, tự động thử fallback_manifest_url nếu lỗi).
	4. Cơ chế Fail-Safe: Nếu mất mạng (Offline), lỗi HTTP (404/500), timeout, has_active_patch == false, patch_url == "", hoặc file .pck trên server bị thiếu -> TUYỆT ĐỐI KHÔNG chặn hay dừng game. Hệ thống ghi log nhẹ và tiếp tục khởi động bình thường bằng dữ liệu hiện có.
	5. Khi có bản vá mới hợp lệ: Tải về download.tmp -> Xác thực SHA-256 khớp 100% -> Xóa sạch active_patch.pck cũ -> Đổi tên download.tmp thành active_patch.pck -> Cập nhật manifest.json -> Gọi ProjectSettings.load_resource_pack("user://patches/active_patch.pck", true).

4.4. Phân Hệ Lưới Lọc Hiển Thị Không Gian (source/engine/spatial/world_culling_grid.gd)

• Chia không gian 3D theo mặt phẳng (X, Z) thành các ô lưới tọa độ ảo 32.0m x 32.0m (CHUNK_SIZE = 32.0).
• Quản lý bảng băm _buckets: Dictionary[Vector2i, Array] lưu tham chiếu tới các đối tượng hiển thị của thế giới (Node3D, MultiMeshInstance3D, CombatActor).
• Khi Player di chuyển hoặc thay đổi thanh trượt Render Distance (2 -> 8 Chunks) trong SettingsPanel:
	• Tính tập các ô lưới nằm trong hình tròn bán kính render_radius (dx*dx + dz*dz <= render_radius*render_radius + 1).
	• Tắt hiển thị (visible = false, process_mode = PROCESS_MODE_DISABLED) toàn bộ các ô lưới vừa rời khỏi vùng nhìn.
	• Bật hiển thị (visible = true, process_mode = PROCESS_MODE_INHERIT) toàn bộ các ô lưới mới bước vào vùng nhìn.
	• Cập nhật khoảng cách sương mù Environment.fog_depth_end = float(render_radius) * 32.0 để che phủ ranh giới tầm nhìn tự nhiên.

4.5. Phân Hệ Đồ Họa, Shader Pre-Warming & VFX Pool (source/engine/rendering/)

• pso_prewarmer.gd: Tạo tạm các QuadMesh ẩn ngoài tầm nhìn, gán toàn bộ Material chứa .gdshader lên và render 2 khung hình lúc Boot để ép GPU driver biên dịch sẵn 100% Shader, triệt tiêu hiện tượng giật khung hình lần đầu xuất chiêu.
• vfx_pool.gd: Cấp phát cố định 40 hiệu ứng hạt/vệt chém lúc Boot với cơ chế Ring-Buffer Index (_cursor = (_cursor + 1) % _capacity) để tự động thu hồi hiệu ứng cũ nhất khi giao tranh cường độ cao, giữ ổn định tuyệt đối 60 FPS trên điện thoại.

