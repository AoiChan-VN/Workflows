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

---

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

---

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

---

## PHẦN 5: ĐẶC TẢ CHI TIẾT TẦNG GAMEPLAY & DỮ LIỆU (TẦNG 2 & 3: `source/gameplay/` & `content/`)

### 5.1. Hệ Thống Dữ Liệu Tĩnh & Bản Địa Hóa 2 Tầng (`source/gameplay/data/`)
* **`data_registry.gd` (`DataRegistry` — Autoload):**
  * Đọc toàn bộ tệp JSON trong `res://content/schemas/` (`items.json`, `skills.json`, `actors.json`, `quality_tiers.json`) 1 lần duy nhất tại màn hình khởi động (`BootScreen`).
  * Lưu trữ dưới dạng các `Dictionary[StringName, Dictionary]` định kiểu tĩnh để đạt tốc độ truy xuất `O(1)` trong suốt quá trình chơi mà không bao giờ đọc lại ổ đĩa.
* **`locale_service.gd` (`LocaleService`):**
  * **Tầng 1 — Chuỗi ngắn (UI, HUD, Tên vật phẩm, Tên kỹ năng):**
    * Sử dụng định dạng chuẩn **GNU Gettext (`.po`)** đặt tại `res://content/locales/<lang>/strings/` (`ui_hud.po`, `catalog.po`).
    * Tệp `.po` là văn bản thuần (Plain Text), có thể chỉnh sửa trực tiếp trên giao diện Web của GitHub hoặc Notepad mà không cần cài phần mềm ngoài.
    * Lúc khởi động, hệ thống chỉ nạp đúng thư mục ngôn ngữ người chơi đang chọn (`vi` hoặc `en`) vào `TranslationServer` C++ của Godot, tiết kiệm tối đa bộ nhớ RAM.
  * **Tầng 2 — Văn bản dài (Cốt truyện, truyền thuyết vật phẩm, thư từ, hướng dẫn nhiệm vụ):**
    * Mỗi bài viết dài được lưu thành một tệp **`.bbcode`** riêng lẻ tại `res://content/locales/<lang>/lore/` (ví dụ: `items/sword_origin.bbcode`), hỗ trợ sẵn định dạng màu sắc `[color]`, in nghiêng `[i]`, xuống dòng tự nhiên.
    * **Cơ chế On-Demand Zero-RAM:** Tuyệt đối không nạp trước các tệp `.bbcode` lúc Boot. Chỉ khi người chơi bấm mở bảng xem chi tiết vật phẩm/nhiệm vụ, UI mới gọi `LocaleService.load_lore_document(lore_id)` đọc tệp vài KB đó lên `RichTextLabel`, và giải phóng chuỗi ngay khi đóng bảng.

### 5.2. Thế Giới Thống Nhất & Nguồn Chân Lý Duy Nhất (`source/gameplay/world/`)
* **`world_state.gd` (`WorldState`):**
  * Là nguồn dữ liệu duy nhất trên RAM lưu giữ toàn bộ trạng thái hiện tại của thế giới: vị trí/HP/trạng thái của Player, danh sách thực thể đang tồn tại, các rương báu đã mở, các Boss đã bị tiêu diệt, vật phẩm đang nằm trên mặt đất.
  * `WorldScene` (`world_scene.tscn`) là một cảnh 3D liên tục duy nhất chứa địa hình nền, các cụm Mesh tĩnh, thực vật (`MultiMeshInstance3D`), và mặt nước (`MeshInstance3D`).
  * Toàn bộ các nhóm đối tượng hiển thị trong `WorldScene` được đăng ký tọa độ vào `WorldCullingGrid` lúc khởi động để tự động Bật/Tắt hiển thị theo vị trí của Player.

### 5.3. Hệ Thống Mô Phỏng Chiến Đấu 60Hz (`source/gameplay/combat/`)
* **`combat_clock.gd` (`CombatClock`):**
  * Vận hành trong `_physics_process(delta)` ở tần số cố định **60Hz (`16.67ms/tick`)**.
  * **Input Buffering (`0.15s`):** Lưu trữ thao tác bấm nút gần nhất (Đánh thường, Kỹ năng 1/2/3, Né/Lướt) kèm dấu thời gian. Nếu người chơi bấm nút trước khi hoạt ảnh đòn đánh hiện tại kết thúc trong khoảng `150ms`, hệ thống tự động thực thi ngay lập tức ở khung hình đầu tiên nhân vật hồi chiêu xong, tạo cảm giác điều khiển nhạy bén chuẩn game hành động.
  * **Hit-Stop (`0.04s`):** Khi đòn đánh chí mạng hoặc kỹ năng hạng nặng trúng mục tiêu, hệ thống tạm giảm `Engine.time_scale = 0.05` trong `0.04s` thời gian thực (dùng `SceneTreeTimer` với `ignore_time_scale = true`) để tạo lực phản hồi thị giác mạnh mẽ.
* **`combat_formulas.gd` (`CombatFormulas`):**
  * Tập hợp các hàm tĩnh (`static func`) thuần toán học, không phụ thuộc Node: tính sát thương vật lý/nguyên tố, tỷ lệ bạo kích, giảm trừ giáp, sát thương xuyên thấu.
* **`actor_pool.gd` (`ActorPool`):**
  * Bể đối tượng chuyên biệt tách rời khỏi `VFXPool`, cấp phát cố định lúc Boot:
    * `MAX_ENEMIES: int = 25` (Thực thể quái vật `CombatActor`).
    * `MAX_LOOT_DROPS: int = 35` (Vật phẩm rơi `LootDrop`).
  * Khi quái vật xuất hiện trong vùng hoạt động, lấy 1 `CombatActor` đang ngủ đông từ `ActorPool`, nạp chỉ số từ `DataRegistry`, bật hiển thị và AI. Khi quái chết, tắt hiển thị, reset trạng thái và trả về `ActorPool`.

### 5.4. Hệ Thống Shaders Tối Ưu GPU Mobile (`content/shaders/`)
1. **`toon_mobile.gdshader` (Nhân vật, Quái vật & Vũ khí):**
   * Sử dụng mô hình chiếu sáng Cel-Shading 2 nấc (`smoothstep`) kết hợp viền sáng (Rim Light) nhẹ để nhân vật nổi bật trên màn hình điện thoại ngoài trời.
   * Tích hợp tham số `uniform float hit_flash : hint_range(0.0, 1.0) = 0.0;` để nháy trắng toàn thân khi trúng đòn mà không cần đổi Material (tránh phá vỡ batching GPU).
2. **`vegetation_wind.gdshader` (Cây cối & Thảm cỏ `MultiMeshInstance3D`):**
   * Dịch chuyển đỉnh lá theo trục ngang bằng hàm sóng `sin(TIME * wind_speed + world_pos.x + world_pos.z)` nhân với trọng số chiều cao UV (`1.0 - UV.y`) và tham số toàn cục `global uniform float wind_intensity;`.
   * Hàng ngàn ngọn cỏ và tán cây đung đưa mượt mà chỉ với 1 Draw Call duy nhất, không dùng xương (Skeleton) hay vật lý.
3. **`stylized_water.gdshader` (Mặt nước sông, hồ, biển):**
   * Cuộn 2 lớp Normal Map ngược hướng nhau để tạo gợn sóng phản chiếu ánh sáng giả lập (Specular highlight) cực nhẹ cho chip đồ họa Adreno/Mali/Apple GPU.
   * Tạo bọt trắng tự động tại vị trí tiếp xúc với bờ/đá dựa trên chênh lệch độ sâu (`DEPTH_TEXTURE`), tuyệt đối không dùng Screen-Space Reflection (SSR) gây nặng máy.

### 5.5. Hệ Thống Giao Diện UI/UX/HUD Chuẩn Mobile 2026–2027 (`source/gameplay/interface/`)
* **Bố cục `CombatHUD` (`combat_hud.tscn` — Thoáng tầm nhìn, tối ưu thao tác ngón cái):**
  * **Góc trên bên trái:** Thanh HP và Thể lực/Năng lượng thiết kế mảnh, sắc nét, đi kèm hàng biểu tượng Buff/Debuff tự động co giãn.
  * **Góc trên bên phải:** Minimap tròn nhỏ gọn hiển thị hướng nhìn của Camera, bên cạnh là cụm nút phụ thu gọn (Túi đồ, Nhiệm vụ, Cài đặt).
  * **Nửa dưới bên trái (`TouchRig`):** **Dynamic Floating Joystick** — chạm vào bất kỳ điểm nào ở vùng trái màn hình sẽ hiện tâm điều hướng ngay dưới ngón tay cái, thả tay tự ẩn.
  * **Nửa dưới bên phải (`TouchRig`):** Cụm nút chiến đấu xếp theo đường cung tự nhiên của ngón cái phải (Nút Đánh thường lớn ở góc dưới cùng; 3 nút Kỹ năng + 1 nút Né/Lướt xếp hình cánh cung bao quanh). Vùng trống phía trên bên phải cho phép vuốt tự do để xoay góc nhìn `ActionCamera`.
  * **`FloatingUIPool`:** Bể cấp phát sẵn `35` nhãn `Label` 2D hiển thị số sát thương bay lên, tự động thu hồi khi kết thúc hoạt ảnh.
* **Bảng Cài Đặt Đa Tầng (`settings_panel.tscn`):**
  * **Tab Đồ Họa (Graphics):**
    * Chọn nhanh Preset: *Tiết kiệm pin / Cân bằng / Mượt (60 FPS) / Cực đại*.
    * **Khoảng cách hiển thị thế giới (`Chunk Render Distance`):** Thanh trượt từ `2` đến `8` Chunks (tương ứng bán kính `64m` đến `256m`), cập nhật trực tiếp vào `WorldCullingGrid` và tầm xa sương mù ngay khi kéo.
    * **Độ phân giải 3D (`Render Scale`):** Thanh trượt từ `60%` đến `100%` sử dụng `Viewport.SCALING_3D_MODE_BILINEAR`.
    * **Chất lượng Bóng đổ & Hiệu ứng:** Tắt / Thấp / Cao.
  * **Tab Âm Thanh (Audio):** Thanh trượt Âm lượng Tổng (Master), Nhạc nền (BGM), Hiệu ứng chiến đấu (SFX).
  * **Tab Điều Khiển (Controls):** Độ nhạy xoay Camera, Bật/Tắt Tự động khóa mục tiêu gần nhất (Auto Lock-on).

---

## PHẦN 6: BỘ MÃ NGUỒN LÕI CHUẨN XÁC (GODOT 4.7.2 — STATIC TYPED)

### 6.1. `source/engine/core/platform_lifecycle.gd`
```gdscript
class_name PlatformLifecycle
extends Node

signal app_suspended
signal app_resumed
signal shutdown_started(status_message: String)
signal shutdown_progress(percent: float, status_message: String)

var _is_suspended: bool = false
var _is_shutting_down: bool = false
var _save_repository: SaveRepository = null

func bind_dependencies(save_repo: SaveRepository) -> void:
	_save_repository = save_repo
	get_tree().set_auto_accept_quit(false)

func _notification(what: int) -> void:
	match what:
		NOTIFICATION_APPLICATION_PAUSED, NOTIFICATION_APPLICATION_FOCUS_OUT:
			_on_enter_background_suspend()
		NOTIFICATION_APPLICATION_RESUMED, NOTIFICATION_APPLICATION_FOCUS_IN:
			_on_return_from_background()
		NOTIFICATION_WM_GO_BACK_REQUEST:
			if not _is_shutting_down:
				GameplayEvents.exit_confirmation_requested.emit()
		NOTIFICATION_WM_CLOSE_REQUEST:
			request_graceful_shutdown()

func _on_enter_background_suspend() -> void:
	if _is_suspended or _is_shutting_down:
		return
	_is_suspended = true
	get_tree().paused = true
	AudioServer.set_bus_mute(0, true)
	app_suspended.emit()

	if _save_repository != null:
		GameplayEvents.sync_world_to_storage.emit()
		_save_repository.checkpoint_flush()

func _on_return_from_background() -> void:
	if not _is_suspended or _is_shutting_down:
		return
	_is_suspended = false
	AudioServer.set_bus_mute(0, false)
	get_tree().paused = false
	app_resumed.emit()

func request_graceful_shutdown() -> void:
	if _is_shutting_down:
		return
	_is_shutting_down = true

	shutdown_started.emit("Đang lưu tiến trình và đóng trò chơi an toàn...")
	await get_tree().process_frame

	shutdown_progress.emit(25.0, "Đang tạm dừng mô phỏng thế giới...")
	get_tree().paused = true
	await get_tree().process_frame

	shutdown_progress.emit(50.0, "Đang đồng bộ dữ liệu nhân vật và bản đồ...")
	GameplayEvents.sync_world_to_storage.emit()
	await get_tree().process_frame

	shutdown_progress.emit(85.0, "Đang nén và ghi an toàn xuống bộ nhớ thiết bị...")
	if _save_repository != null:
		_save_repository.finalize_and_close()
	await get_tree().process_frame

	shutdown_progress.emit(100.0, "Đã lưu hoàn tất! Đang thoát ứng dụng...")
	GameInstance.release_all_subsystems()
	await get_tree().create_timer(0.2, true, false, true).timeout

	get_tree().quit()
```

### 6.2. `source/engine/storage/binary_wal_storage.gd`
```gdscript
class_name BinaryWalStorage
extends RefCounted

const MAGIC_HEADER: int = 0x47444C44 # "GDLD"

var _sst_path: String = ""
var _backup_path: String = ""
var _wal_path: String = ""
var _memtable: Dictionary[String, Variant] = {}
var _wal_file: FileAccess = null
var _is_dirty: bool = false

func configure_paths(sst_file: String, backup_file: String, wal_file: String) -> void:
	_sst_path = sst_file
_backup_path = backup_file
_wal_path = wal_file
func open() -> void:
var base_dir: String = _sst_path.get_base_dir()
if not DirAccess.dir_exists_absolute(base_dir):
DirAccess.make_dir_recursive_absolute(base_dir)
if not _load_sstable(_sst_path):
_load_sstable(_backup_path)
_replay_wal()
_open_wal_append()
func put(key: String, value: Variant, immediate_flush: bool = false) -> void:
_memtable[key] = value
_is_dirty = true
if _wal_file != null:
var record: Dictionary = {"k": key, "v": value}
var payload: PackedByteArray = var_to_bytes(record)
var checksum: int = _compute_checksum(payload)
_wal_file.store_32(MAGIC_HEADER)
_wal_file.store_32(payload.size())
_wal_file.store_32(checksum)
_wal_file.store_buffer(payload)
if immediate_flush:
_wal_file.flush()
func get_value(key: String, default_value: Variant = null) -> Variant:
return _memtable.get(key, default_value)
func compact_to_sstable() -> bool:
if not _is_dirty and FileAccess.file_exists(_sst_path):
return true
var raw_bytes: PackedByteArray = var_to_bytes(_memtable)
var compressed: PackedByteArray = raw_bytes.compress(FileAccess.COMPRESSION_ZSTD)
var temp_path: String = _sst_path + ".tmp"
var out_file: FileAccess = FileAccess.open(temp_path, FileAccess.WRITE)
if out_file == null:
return false
out_file.store_32(MAGIC_HEADER)
out_file.store_32(raw_bytes.size())
out_file.store_32(_compute_checksum(compressed))
out_file.store_buffer(compressed)
out_file.flush()
out_file.close()
if FileAccess.file_exists(_sst_path):
if FileAccess.file_exists(_backup_path):
DirAccess.remove_absolute(_backup_path)
DirAccess.rename_absolute(_sst_path, _backup_path)
DirAccess.rename_absolute(temp_path, _sst_path)
if _wal_file != null:
_wal_file.close()
var reset_wal: FileAccess = FileAccess.open(_wal_path, FileAccess.WRITE)
if reset_wal != null:
reset_wal.close()
_open_wal_append()
_is_dirty = false
return true
func close() -> void:
compact_to_sstable()
if _wal_file != null:
_wal_file.flush()
_wal_file.close()
_wal_file = null
func _load_sstable(path: String) -> bool:
if not FileAccess.file_exists(path):
return false
var file: FileAccess = FileAccess.open(path, FileAccess.READ)
if file == null or file.get_length() < 12:
return false
var magic: int = file.get_32()
var original_size: int = file.get_32()
var stored_checksum: int = file.get_32()
var compressed: PackedByteArray = file.get_buffer(file.get_length() - 12)
file.close()
if magic != MAGIC_HEADER or _compute_checksum(compressed) != stored_checksum:
return false
var decompressed: PackedByteArray = compressed.decompress(original_size, FileAccess.COMPRESSION_ZSTD)
var parsed: Variant = bytes_to_var(decompressed)
if parsed is Dictionary:
_memtable.assign(parsed)
return true
return false
func _replay_wal() -> void:
if not FileAccess.file_exists(_wal_path):
return
var file: FileAccess = FileAccess.open(_wal_path, FileAccess.READ)
if file == null:
return
while file.get_position() + 12 <= file.get_length():
var magic: int = file.get_32()
var payload_size: int = file.get_32()
var stored_checksum: int = file.get_32()
if magic != MAGIC_HEADER or file.get_position() + payload_size > file.get_length():
break
var payload: PackedByteArray = file.get_buffer(payload_size)
if _compute_checksum(payload) != stored_checksum:
break
var entry: Variant = bytes_to_var(payload)
if entry is Dictionary and entry.has("k") and entry.has("v"):
_memtable[str(entry["k"])] = entry["v"]
_is_dirty = true
file.close()
func _open_wal_append() -> void:
if FileAccess.file_exists(_wal_path):
_wal_file = FileAccess.open(_wal_path, FileAccess.READ_WRITE)
if _wal_file != null:
_wal_file.seek_end()
else:
_wal_file = FileAccess.open(_wal_path, FileAccess.WRITE)
func _compute_checksum(data: PackedByteArray) -> int:
var ctx: HashingContext = HashingContext.new()
ctx.start(HashingContext.HASH_SHA256)
ctx.update(data)
var digest: PackedByteArray = ctx.finish()
return digest.decode_u32(0)
```

6.3. source/engine/live_ops/patch_downloader.gd (Fail-Safe & Zero-Coupling CDN)

```gdscript
class_name PatchDownloader
extends Node
signal patch_status_updated(message: String)
signal patch_step_finished(applied_new_patch: bool)
const CONFIG_PATH: String = "res://content/schemas/live_ops_config.json"
const PATCH_DIR: String = "user://patches/"
const ACTIVE_PCK_PATH: String = "user://patches/active_patch.pck"
const TEMP_PCK_PATH: String = "user://patches/download.tmp"
const LOCAL_MANIFEST_PATH: String = "user://patches/manifest.json"
var _config: Dictionary = {}
func execute_fail_safe_check() -> void:
_load_config()
_verify_and_mount_existing_patch()
var is_enabled: bool = bool(_config.get("hot_update_enabled", false))
var primary_url: String = str(_config.get("primary_manifest_url", "")).strip_edges()
var fallback_url: String = str(_config.get("fallback_manifest_url", "")).strip_edges()
if not is_enabled or (primary_url.is_empty() and fallback_url.is_empty()):
patch_step_finished.emit(false)
return
patch_status_updated.emit("Đang kiểm tra bản cập nhật dữ liệu...")
var timeout_sec: float = float(_config.get("request_timeout_sec", 4.0))
var manifest: Dictionary = await _fetch_manifest_json(primary_url, timeout_sec)
if manifest.is_empty() and not fallback_url.is_empty():
manifest = await _fetch_manifest_json(fallback_url, timeout_sec)
# Nếu Offline, lỗi server, hoặc chưa có file manifest -> Bỏ qua an toàn, không chặn game
if manifest.is_empty():
patch_step_finished.emit(false)
return
var has_patch: bool = bool(manifest.get("has_active_patch", false))
var remote_ver: int = int(manifest.get("patch_version", 0))
var patch_url: String = str(manifest.get("patch_url", "")).strip_edges()
var expected_sha256: String = str(manifest.get("patch_sha256", "")).strip_edges().to_lower()
if not has_patch or patch_url.is_empty() or expected_sha256.is_empty():
patch_step_finished.emit(false)
return
var local_ver: int = _get_local_patch_version()
if remote_ver <= local_ver and FileAccess.file_exists(ACTIVE_PCK_PATH):
patch_step_finished.emit(false)
return
patch_status_updated.emit("Đang tải gói cập nhật mới...")
var downloaded: bool = await _download_file(patch_url, TEMP_PCK_PATH, timeout_sec * 5.0)
if not downloaded:
_cleanup_temp_file()
patch_step_finished.emit(false)
return
var actual_sha256: String = _compute_file_sha256(TEMP_PCK_PATH)
if actual_sha256 != expected_sha256:
_cleanup_temp_file()
patch_step_finished.emit(false)
return
# Xóa sạch bản cũ & thay thế nguyên tử bằng 1 file duy nhất
if FileAccess.file_exists(ACTIVE_PCK_PATH):
DirAccess.remove_absolute(ACTIVE_PCK_PATH)
DirAccess.rename_absolute(TEMP_PCK_PATH, ACTIVE_PCK_PATH)
_save_local_manifest(remote_ver, expected_sha256)
var mounted: bool = ProjectSettings.load_resource_pack(ACTIVE_PCK_PATH, true)
patch_step_finished.emit(mounted)
func _load_config() -> void:
if not FileAccess.file_exists(CONFIG_PATH):
_config = {"hot_update_enabled": false}
return
var text: String = FileAccess.get_file_as_string(CONFIG_PATH)
var parsed: Variant = JSON.parse_string(text)
if parsed is Dictionary:
_config = parsed
func _verify_and_mount_existing_patch() -> void:
if not DirAccess.dir_exists_absolute(PATCH_DIR):
DirAccess.make_dir_recursive_absolute(PATCH_DIR)
if not FileAccess.file_exists(ACTIVE_PCK_PATH):
return
var expected_hash: String = _get_local_patch_sha256()
var actual_hash: String = _compute_file_sha256(ACTIVE_PCK_PATH)
if expected_hash.is_empty() or actual_hash != expected_hash:
# Phát hiện file bị chỉnh sửa trái phép hoặc lỗi -> Xóa bỏ an toàn
DirAccess.remove_absolute(ACTIVE_PCK_PATH)
if FileAccess.file_exists(LOCAL_MANIFEST_PATH):
DirAccess.remove_absolute(LOCAL_MANIFEST_PATH)
return
ProjectSettings.load_resource_pack(ACTIVE_PCK_PATH, true)
func _fetch_manifest_json(url: String, timeout: float) -> Dictionary:
if url.is_empty():
return {}
var http: HTTPRequest = HTTPRequest.new()
http.timeout = timeout
add_child(http)
var err: Error = http.request(url)
if err != OK:
http.queue_free()
return {}
var result: Array = await http.request_completed
http.queue_free()
var response_code: int = int(result[1])
var body: PackedByteArray = result[3]
if response_code != 200 or body.is_empty():
return {}
var parsed: Variant = JSON.parse_string(body.get_string_from_utf8())
if parsed is Dictionary:
return parsed
return {}
func _download_file(url: String, dest_path: String, timeout: float) -> bool:
var http: HTTPRequest = HTTPRequest.new()
http.timeout = timeout
http.download_file = dest_path
add_child(http)
var err: Error = http.request(url)
if err != OK:
http.queue_free()
return false
var result: Array = await http.request_completed
http.queue_free()
return int(result[1]) == 200 and FileAccess.file_exists(dest_path)
func _compute_file_sha256(path: String) -> String:
var file: FileAccess = FileAccess.open(path, FileAccess.READ)
if file == null:
return ""
var ctx: HashingContext = HashingContext.new()
ctx.start(HashingContext.HASH_SHA256)
while file.get_position() < file.get_length():
var chunk: PackedByteArray = file.get_buffer(65536)
ctx.update(chunk)
file.close()
return ctx.finish().hex_encode().to_lower()
func _get_local_patch_version() -> int:
if not FileAccess.file_exists(LOCAL_MANIFEST_PATH):
return 0
var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string(LOCAL_MANIFEST_PATH))
if parsed is Dictionary:
return int(parsed.get("patch_version", 0))
return 0
func _get_local_patch_sha256() -> String:
if not FileAccess.file_exists(LOCAL_MANIFEST_PATH):
return ""
var parsed: Variant = JSON.parse_string(FileAccess.get_file_as_string(LOCAL_MANIFEST_PATH))
if parsed is Dictionary:
return str(parsed.get("patch_sha256", "")).to_lower()
return ""
func _save_local_manifest(version: int, sha256_str: String) -> void:
var file: FileAccess = FileAccess.open(LOCAL_MANIFEST_PATH, FileAccess.WRITE)
if file != null:
file.store_string(JSON.stringify({"patch_version": version, "patch_sha256": sha256_str}))
file.close()
func _cleanup_temp_file() -> void:
if FileAccess.file_exists(TEMP_PCK_PATH):
DirAccess.remove_absolute(TEMP_PCK_PATH)
```


6.4. source/engine/spatial/world_culling_grid.gd (Spatial Visibility Filter — Không Phải Map .tscn)

```gdscript
class_name WorldCullingGrid
extends Node
const CHUNK_SIZE: float = 32.0
var _buckets: Dictionary[Vector2i, Array] = {}
var _visible_cells: Dictionary[Vector2i, bool] = {}
var _last_center_cell: Vector2i = Vector2i(999999, 999999)
func register_visual(visual_node: Node3D, world_pos: Vector3) -> Vector2i:
var cell: Vector2i = world_to_cell(world_pos)
if not _buckets.has(cell):
var list: Array[Node3D] = []
_buckets[cell] = list
_buckets[cell].append(visual_node)
_apply_visibility(visual_node, _visible_cells.has(cell))
return cell
func relocate_dynamic_visual(visual_node: Node3D, old_cell: Vector2i, new_pos: Vector3) -> Vector2i:
var new_cell: Vector2i = world_to_cell(new_pos)
if old_cell == new_cell:
return old_cell
if _buckets.has(old_cell):
_buckets[old_cell].erase(visual_node)
if not _buckets.has(new_cell):
var list: Array[Node3D] = []
_buckets[new_cell] = list
_buckets[new_cell].append(visual_node)
_apply_visibility(visual_node, _visible_cells.has(new_cell))
return new_cell
func update_culling_window(player_pos: Vector3, render_radius: int, force_refresh: bool = false) -> void:
var center: Vector2i = world_to_cell(player_pos)
if center == _last_center_cell and not force_refresh:
return
_last_center_cell = center
var radius_clamped: int = clampi(render_radius, 2, 8)
var radius_sq: int = radius_clamped * radius_clamped + 1
var target_cells: Dictionary[Vector2i, bool] = {}
for dx: int in range(-radius_clamped, radius_clamped + 1):
for dz: int in range(-radius_clamped, radius_clamped + 1):
if (dx * dx + dz * dz) <= radius_sq:
target_cells[Vector2i(center.x + dx, center.y + dz)] = true
for old_cell: Vector2i in _visible_cells.keys():
if not target_cells.has(old_cell):
_set_cell_active(old_cell, false)
_visible_cells.erase(old_cell)
for new_cell: Vector2i in target_cells.keys():
if not _visible_cells.has(new_cell):
_set_cell_active(new_cell, true)
_visible_cells[new_cell] = true
func world_to_cell(world_pos: Vector3) -> Vector2i:
return Vector2i(
int(floorf(world_pos.x / CHUNK_SIZE)),
int(floorf(world_pos.z / CHUNK_SIZE))
)
func _set_cell_active(cell: Vector2i, active: bool) -> void:
if not _buckets.has(cell):
return
var nodes: Array = _buckets[cell]
for node: Node3D in nodes:
if is_instance_valid(node):
_apply_visibility(node, active)
func _apply_visibility(node: Node3D, active: bool) -> void:
if node.visible == active:
return
node.visible = active
node.process_mode = Node.PROCESS_MODE_INHERIT if active else Node.PROCESS_MODE_DISABLED
```





