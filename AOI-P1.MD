# TÀI LIỆU THIẾT KẾ GỐC — BẢN 1 (`DOC-01`)
## DỰ ÁN: AOIVERSE (3D Action RPG — Đề tài Tu Tiên / Kiếm Hiệp)
### Chủ đề: Hiến pháp Kiến trúc, Chuẩn Đặt tên Không Mơ hồ & Cây Thư mục Toàn phần

> **CHỈ THỊ DÀNH CHO MỌI AI AGENT ĐỌC TÀI LIỆU NÀY:**
> 1. Bạn **BẮT BUỘC** tuân thủ 100% tên thư mục, quy tắc đặt tên, và ma trận phụ thuộc (DAG) trong tài liệu này.
> 2. **KHÔNG ĐƯỢC TỰ Ý** tạo thêm thư mục ngoài cây thư mục tại Mục 4, **KHÔNG ĐƯỢC** viết tắt mơ hồ hoặc cắt cụt từ tiếng Anh.
> 3. Tài liệu này chịu trách nhiệm **khởi tạo toàn bộ cấu trúc thư mục** và thiết lập luật chung. Mọi chi tiết hàm/class code nằm ở `DOC-02`; mọi dữ liệu `.json`, `.csv`, `.po`, `.tscn`, `.cfg` nằm ở `DOC-03`.
> 4. Ngăn xếp công nghệ khóa cứng: **Godot Engine `4.8-stable`**, **Jolt Physics**, **Forward+ / Mobile / GL Compatibility** [3.1.8, 4.2.2], nền tảng đích **Android (API 36, 16 KB Page Size Aligned)**, **iOS**, **PC**, **Web** [3.4.9].

---

## MỤC 1 — HIẾN PHÁP KIẾN TRÚC & 12 ĐIỀU RĂN NÂNG CẤP (v3.1)

### Điều răn 1 — Đồ thị Phụ thuộc Một chiều (Strict DAG & Pure Dependency Injection)
* Hệ thống phân thành 5 tầng cứng (`Layer 0` đến `Layer 4`) + nhóm `Dev/CI` (`tests/`, `tools/`). Chỉ tầng trên được gọi tầng dưới; **CẤM TUYỆT ĐỐI** phụ thuộc ngược hoặc phụ thuộc vòng.
* **Pure Dependency Injection:** `foundation/application_host.gd` (Autoload duy nhất tên `App`) chỉ đóng vai trò **Composition Root** khởi tạo và giữ vòng đời dịch vụ gốc. **CẤM Layer 2 (`domain/`) truy cập trực tiếp singleton toàn cục `App`**. Toàn bộ `EventBus`, `Clock`, `Logger`, `DataStore`, `ObjectPool` phải được tiêm (inject) từ Layer 3 (`application/session/assembly.gd`) khi lắp ghép hệ thống.

### Điều răn 2 — Cô lập Hệ thống Ngang hàng & Cầu nối `World <-> Entities`
* Các module trong `domain/systems/` chia thành **Bậc 2A** (nền tảng mô phỏng: `attributes`, `locomotion`, `combat`, `navigation`, `world`) và **Bậc 2B** (tính năng: `player`, `camera`, `artificial_intelligence`, `cultivation`, `inventory`, `economy`, `quest`, `dialogue`, `environment`, `audio`, `visual_effects`, `cinematics`).
* **CẤM** các module trong cùng Bậc 2B tham chiếu trực tiếp lẫn nhau. Mọi giao tiếp ngang hàng đi qua `EventBus`, `@abstract` Component/Contract, hoặc được lắp ghép tại Layer 3 (`application/`).
* **Cầu nối Stream Thế giới:** Module `world` (Bậc 2A) chỉ nạp/xả hình học tĩnh và phát sự kiện vùng. Việc sinh/hủy Quái, Nhân vật phụ, Vật phẩm tương tác khi vùng đất mở ra thuộc trách nhiệm của `application/session/population.gd` (Layer 3).

### Điều răn 3 — 1 Autoload Duy nhất & Gắn Công cụ Debug Động
* Toàn dự án chỉ được phép cấu hình **DUY NHẤT 1 Autoload** trong `project.godot`: `App` (`foundation/application_host.gd`).
* `tools/developer_overlay/` **KHÔNG ĐƯỢC** `preload()` tĩnh ở bất kỳ file nào trong `bootstrap/`, `application/` hay `user_interface/`. Phải nạp động có điều kiện (`OS.is_debug_build()` và `ResourceLoader.exists(...)` + `load()`) để khi loại bỏ thư mục `tools/` lúc Export Release, ứng dụng không bị lỗi thiếu tài nguyên.

### Điều răn 4 — Quy tắc Đặt tên "Từ Đầy đủ — Không Viết tắt Mơ hồ — Không Lặp Cha–Con"
* **4A. Cấm Viết tắt Mơ hồ:** Cả **Thư mục** và **Tên file** đều dùng tiếng Anh `snake_case` rõ nghĩa, đọc lên hiểu ngay vai trò. **CẤM TUYỆT ĐỐI** các viết tắt tối nghĩa, đa nghĩa hoặc cắt cụt nguyên âm (chi tiết ở Bảng Mục 2).
* **4B. Tên file Ngắn gọn Theo Ngữ cảnh Thư mục Cha:** Vì đường dẫn thư mục cha đã biểu thị miền ngữ cảnh, tên file bên trong chỉ cần thể hiện vai trò cụ thể (1–3 từ rõ nghĩa).
* **4C. Zero Parent–Child Repetition (Không lặp gốc từ Cha–Con):**
  * Tên file con **KHÔNG ĐƯỢC** lặp lại từ hoặc gốc từ đã có ở thư mục cha trực tiếp.
  * *Hợp lệ:* `domain/systems/visual_effects/camera_overlay.gd`, `domain/systems/audio/music_player.gd`, `domain/systems/attributes/modifier.gd`, `domain/kernel/events/realm_breakthrough.gd`.
  * *Bị cấm:* `visual_effects/screen_effects.gd`, `attributes/attribute_modifier.gd`, `events/quest_event.gd`.

### Điều răn 5 — Hợp đồng `@abstract` & Mô hình Thành phần Năng lực (Capability Component Pattern)
* GDScript trong Godot `4.8` **chỉ hỗ trợ đơn kế thừa** (chưa có `traits`/`interfaces` đa kế thừa) [5.1.3]. Vì vậy cấm thiết kế kiểu một `CharacterBody3D` kế thừa cùng lúc nhiều `@abstract` class.
* Mọi hợp đồng dùng từ khóa `@abstract` (Godot 4.5+) [2.3.2] được chia làm **2 mẫu bắt buộc**:
  1. **Service / Strategy / State (`@abstract class` đơn kế thừa trực tiếp):** Dùng cho dịch vụ nền tảng (`CrashReporter`, `CloudStorage`, `StoreBilling`, `Analytics`), trạng thái (`EntityState`), chế độ máy quay (`CameraMode`).
  2. **Entity Capability (`@abstract class <Tên> extends Node` hoặc Adapter `RefCounted`):** Dùng cho khả năng gắn ghép nhiều vai trò lên một thực thể (`DamageReceiver`, `InteractableSensor`, `StatProvider`, `PersistenceAdapter`, `PoolHandle`). Thực thể (`Player`, `Enemy`, `Chest`) giữ các thành phần này dưới dạng node con hoặc slot đăng ký vào `CapabilityRegistry` lúc `assembly.gd` lắp ráp.

### Điều răn 6 — Tầng 0 Sạch Mã Logic & Model 3D Tự trị Một Tầng
* **Layer 0 (`assets/`) chứa 0% Gameplay Script:** Toàn bộ `.tscn` trong `assets/actors/`, `assets/environment/`, `assets/visual_effects/` và `assets/world_regions/` **KHÔNG ĐƯỢC** gắn bất kỳ `.gd` script nào của Layer 1–4.
* **Tự trị của Actor Prefab:** Toàn bộ mô hình, chất liệu, ảnh bề mặt của mỗi thực thể nằm trong 1 thư mục độc lập `assets/actors/<tên_thực_thể>/`. Thư viện chuyển động dùng chung chuẩn `SkeletonProfileHumanoid` đặt riêng ở `assets/shared_libraries/humanoid_animations/` và được gắn tự động lúc `assembly.gd` khởi tạo; mỗi Actor vẫn chứa hoạt ảnh cơ bản nội bộ (hoặc chạy được ở trạng thái tĩnh) để copy riêng thư mục `<tên_thực_thể>/` sang dự án khác vẫn mở và dùng được ngay.
* **Khóa Tỷ lệ Chuẩn (`Scale = (1, 1, 1)`):** Mọi file `.glb`, `prefab.tscn` và node `Skeleton3D` bắt buộc giữ nguyên tỷ lệ `(1.0, 1.0, 1.0)` nhằm đảm bảo `SpringBoneSimulator3D` hoạt động chính xác không bị nổ vật lý [4.3.9].

### Điều răn 7 — Một Tổ hợp Shader Duy nhất & Phân tách Thực tế Theo Trình Kết xuất
* Toàn bộ shader dùng chung 1 bộ nguồn `.gdshader` / `.gdshaderinc` kết hợp tiền xử lý `CURRENT_RENDERER` (Godot 4.4+) [3.2.1].
* **Phân tách trung thực 3 Trình kết xuất (Renderers):**
  * **`Forward+` (PC / Console / Flagship tùy chọn khởi động lại app):** Hỗ trợ đầy đủ SSR thật, Volumetric Fog thật, SDFGI/SSIL [4.2.8].
  * **`Mobile` (Mặc định Android / iOS):** Hỗ trợ Mip Streaming [3.1.8, 4.1.8], FXAA/MSAA, Clearcoat, Refract — **KHÔNG hỗ trợ** SSR, Volumetric Fog, SDFGI hay SSIL (sử dụng kỹ thuật giả lập tối ưu như Planar Reflection / Depth Fog / LightmapGI).
  * **`GL Compatibility` (OpenGL / Máy cấu hình thấp / Web):** Không hỗ trợ HDR Linear buffer, dùng không gian màu sRGB và NDC Z `[-1.0, 1.0]` [3.2.4, 3.2.6], **không hỗ trợ** Texture Mip-Level Streaming [3.1.8, 4.1.8] và FXAA tích hợp. Bộ `.gdshaderinc` bắt buộc cung cấp hàm chuẩn hóa tọa độ độ sâu và không gian màu chung cho cả 3 renderer; chế độ `Compatibility` áp dụng tự động giới hạn kích thước texture nạp vào (`max_lod_bias`) để giữ vững mức RAM `<= 1.2 GB`.
* **Warm-up Toàn diện:** `bootstrap/warmup.gd` thực hiện khởi động trước (pre-render time-sliced) các Pipeline/Material cốt lõi trên **cả 3 trình kết xuất** (kể cả `Mobile` và `Forward+`), vì Shader Baker không chạy khi build dòng lệnh `--headless` [5.4.6] và không loại bỏ hoàn toàn độ trễ biên dịch driver GPU trên máy di động như Adreno [6.2.2, 6.2.8].

### Điều răn 8 — Triết lý Chất lượng & Kiểm soát Nhịp Khung hình (Swappy)
* Tuyệt đối **KHÔNG tự ý hạ chất lượng đồ họa hay độ phân giải** trong lúc chơi. Người chơi chọn sẵn mức cấu hình phù hợp hoặc tự điều chỉnh trong Cài đặt.
* Cấu hình `swappy_mode` sao cho driver không tự động ép hạ FPS người chơi từ 60 xuống 30 ngoài ý muốn [5.2.1]. Khi người chơi chọn giới hạn 30/40/45/60 FPS, khóa theo ước số nguyên của tần số quét màn hình (`DisplayServer.screen_get_refresh_rate()`) để đảm bảo nhịp khung hình đều [5.2.3].

### Điều răn 9 — Cổng Năng lực Phần cứng Đa Nhánh (Capability Gate)
* Mọi thiết bị khi khởi động đều qua bước kiểm tra năng lực thực tế (`bootstrap/capabilities.gd`) trước khi mở tùy chọn cao cấp:
  * Nhánh `Forward+` / `Mobile`: Đọc từ `RenderingServer.get_rendering_device()` và thông số GPU/VRAM.
  * Nhánh `GL Compatibility`: Vì `get_rendering_device()` trả về `null` và `get_video_adapter_type()` luôn trả về `DEVICE_TYPE_OTHER` [4.2.4, 4.2.7], hệ thống phải dò qua tên GPU (`get_video_adapter_name()`), dung lượng RAM hệ thống (`OS.get_memory_info()`) và bảng nhận diện phần cứng để quyết định cho phép mở tùy chọn nâng cấp lên `Mobile` (sau khi khởi động lại).

### Điều răn 10 — Định kiểu Tĩnh Tuyệt đối (Strict Static Typing) & Ép kiểu Dữ liệu JSON
* Bật mức `Error` cho toàn bộ cảnh báo kiểu dữ liệu GDScript: `UNTYPED_DECLARATION`, `UNSAFE_PROPERTY_ACCESS`, `UNSAFE_METHOD_ACCESS`, `UNSAFE_CAST`, `UNSAFE_CALL_ARGUMENT`, `INFERENCE_ON_VARIANT`, `RETURN_VALUE_DISCARDED` *(bắt buộc mọi hàm trả về `Result` đều phải được kiểm tra)*, `INTEGER_DIVISION`, `SHADOWED_VARIABLE`, `STATIC_CALLED_ON_INSTANCE`, `UNUSED_PARAMETER`. Cho phép dùng `:=` với kiểu tường minh (`INFERRED_DECLARATION = Disabled`).
* **Typed JSON Coercion:** Vì `JSON.parse_string()` chuyển mọi con số thành `float`, mọi dữ liệu nạp từ JSON đi qua `foundation/utilities/json_coercion.gd` để chuyển về đúng kiểu `int`, `bool`, `Vector3`, `Color` trước khi gán vào đối tượng dữ liệu (DTO).

### Điều răn 11 — Chiến đấu Không Cấp phát Bộ nhớ, Nội suy Vật lý & Dịch Gốc Tọa độ
* **Vật lý Không cấp phát (Godot 4.8):** Mọi truy vấn tia và vùng va chạm lặp lại mỗi khung hình (`camera/anti_clip.gd`, `artificial_intelligence/perception.gd`, `combat/hitbox.gd`, `combat/projectile_runner.gd`) **BẮT BUỘC** sử dụng API không cấp phát bộ nhớ `*_into` của Godot `4.8` (`intersect_ray_into()`, `intersect_shape_into()`, `cast_motion_into()`) với đối tượng kết quả cấp phát sẵn một lần duy nhất [3.1.8, 6.1.5].
* **Hồ chứa Tái sử dụng (ObjectPool v2) & Làm sạch `Trail3D`:** Khi tái sử dụng hoặc thu hồi (`STEAL_OLDEST`), mọi `Trail3D` [3.1.8] phải tắt phát tia và xóa sạch bộ đệm điểm (`clear_points()`) trước khi đặt sang vị trí mới; mọi `GPUParticles3D` phải gọi `restart()`.
* **Chống vỡ tiếng & Bão hiệu ứng:** Áp dụng cả gộp không gian (`< 0.5m`), gộp thời gian (`min_retrigger_milliseconds = 40–60ms` cho mỗi âm thanh), giới hạn số hiệu ứng sinh ra trong 1 khung hình (Per-frame Budget), và bộ giới hạn âm lượng (Limiter `-1.0 dBTP`) trên kênh Master.
* **Nội suy Vật lý & Đồng hồ Đa kênh:** Bật `Physics Interpolation` của Godot `4.8` cho mô phỏng 60Hz và camera 90Hz/120Hz; tách Đồng hồ thành 3 kênh: `SimulationClock` (chạy game), `EntityLocalClock` (Hitstop cục bộ cho nhân vật), và `UnscaledClock` (UI, Pause, Camera Shake).
* **Giao thức Dịch gốc Tọa độ (`world/origin_shifting.gd`):** Khi nhân vật vượt quá bán kính `512m`, dịch gốc phải đồng bộ cả `WorldRoot`, cập nhật `g_world_origin_offset` trong shader, cập nhật đường đi `NavigationAgent3D`, xóa/dịch vệt `Trail3D`, và **bắt buộc gọi `reset_physics_interpolation()`** trong cùng một tick vật lý. Lưu trữ tọa độ bắt buộc dùng `WorldPosition` (`CellCoordinates + local_offset`).

### Điều răn 12 — Bảo mật Release, Lưu trữ Nguyên tử & Tuân thủ Mobile 2026–2027
* **Bộ lọc Đóng gói Chính xác:** Trong `export_presets.cfg`, ghi chuẩn **`exclude_filter="tools/*,tests/*"`** (**KHÔNG có khoảng trắng sau dấu phẩy** để tránh lọt thư mục `tests/` vào bản phát hành), kết hợp bật biên dịch bytecode cho script và chạy `tools/release_auditor/` quét kiểm chứng file `.pck` sau khi xuất.
* **Lưu trữ An toàn khi Tạm dừng App (Pause Save Flush):** Khử nhiễu (debounce `300ms`) cho `NOTIFICATION_APPLICATION_PAUSED` (tránh lỗi Android Vulkan bắn sự kiện 2 lần liên tiếp) [7.4.3]. Nếu đang có luồng ghi nền, phải chờ tối đa `1500ms` (tránh bị iOS tắt app sau ~5 giây) [7.4.8] hoặc thực hiện ghi đồng bộ khẩn cấp với `flush()` + đổi tên nguyên tử (Atomic Rename).
* **Bảo mật Live-Ops & Pháp lý:** Bản vá `.pck` tải qua mạng phải xác minh bằng **chữ ký số Ed25519** kết hợp mã băm SHA-256. Tích hợp **Google Play Asset Delivery** qua Native Android Plugin v2 cho gói tải theo yêu cầu (`on-demand`) [7.2.1], đảm bảo thư viện native `.so` căn lề **16 KB Page Size**, nhắm **Android API 36** [3.4.9], và có quy trình **Xóa tài khoản / Đồng ý quyền riêng tư** trong ứng dụng.

---

## MỤC 2 — CHUẨN HÓA TỪ VỰNG & DANH SÁCH CẤM VIẾT TẮT MƠ HỒ

Mọi AI và lập trình viên phải áp dụng nghiêm ngặt bảng quy đổi tên dưới đây để loại bỏ hoàn toàn sự hiểu nhầm giữa các phiên làm việc:

### 2.1. Bảng Cấm Viết tắt Cũ & Tên Chuẩn Bắt buộc Thay thế
| Viết tắt CẤM (Mơ hồ / Cắt cụt) | Tên Chuẩn Bắt buộc (Rõ nghĩa 100%) | Lý do cấm bản cũ |
| :--- | :--- | :--- |
| `mod` | `modifier` | Dễ hiểu nhầm là mod game (game modification) |
| `brkthr` | `breakthrough` | Cắt nguyên âm gây khó đọc cho người và AI |
| `io` / `storage_io` | `file_storage` / `save_storage` | Dễ hiểu nhầm thành hệ thống I/O cấp OS |
| `ns` | `event_names` | Mơ hồ (dễ hiểu nhầm là nanoseconds / namespace) |
| `prog` | `progression` / `progressed` | Mơ hồ (`program` hay `progress`?) |
| `occl` | `occlusion` | Khó đoán nghĩa, không nhất quán |
| `percept` | `perception` | Cắt cụt chữ không cần thiết |
| `ctrl` | `controller` / `controls` | Dễ lẫn với phím Ctrl bàn phím |
| `coord` | `coordinator` | Dễ hiểu nhầm là tọa độ (`coordinate`) |
| `cfg` | `config` hoặc dùng tên miền dữ liệu | Viết tắt kỹ thuật không cần thiết |
| `mgr` / `svc` | Dùng đúng vai trò: `pool`, `loader`, `director`, `runner`, `storage` | Tránh đặt tên chung chung không rõ trách nhiệm |
| `src` | `source` / `provider` | Dễ hiểu nhầm thành thư mục mã nguồn `src/` |
| `dmg` | `damage` | Viết tắt game informal |
| `chg` | `changed` | Khó đọc |
| `env` | `environment` | Dễ nhầm với biến môi trường `.env` |
| `xref` | `cross_reference` | Mơ hồ ngoài ngữ cảnh C/C++ |
| `rpg` | `gameplay` | Quá chung chung |
| `hud` | `heads_up_display` | Tránh viết tắt nếu không nằm trong thuật ngữ cố định |
| `sfx` / `bgm` | `sound_effects` / `music` | Tên đầy đủ giúp phân biệt rõ ràng từng hệ âm thanh |
| `fx` / `vfx` | `visual_effects` (folder) / `overlay` (file con) | Tránh lặp cha-con và mơ hồ |
| `orm` | `surface_masks` | Dễ hiểu nhầm là Object-Relational Mapping (CSDL) |
| `mat` | `material` | Dễ hiểu nhầm thành tấm thảm / ma trận (`matrix`) |
| `equip` | `equipment` | Dùng danh từ đầy đủ đồng bộ |
| `buf` | `buffer` | Dùng danh từ đầy đủ |
| `cli` | `command_line` | Rõ nghĩa hơn trong tên file |
| `rng` | `random_generator` | Rõ nghĩa 100% |
| `npc` | `non_playable_character` hoặc tên vai trò cụ thể (`elder_villager`) | Rõ ràng cho hệ thống dữ liệu & mô hình |

### 2.2. Ngoại lệ Hợp lệ Duy nhất (Từ khóa Ngắn Chuẩn Quốc tế)
Chỉ được phép giữ ngắn gọn với các định dạng file hoặc từ kỹ thuật đơn nghĩa sau:
* Phần mở rộng chuẩn: `.gd`, `.tscn`, `.tres`, `.gdshader`, `.gdshaderinc`, `.json`, `.csv`, `.po`, `.glb`, `.png`, `.ogg`, `.wav`, `.ttf`, `.pck`, `.cfg`, `.uid`.
* Hậu tố/thuật ngữ đơn nghĩa trong tên biến hoặc tên file khi không có nghĩa thứ hai: `id`, `json`, `lod` (Level of Detail trong `lod_proxy.gd`), `state`, `rig`, `bag`, `stack`, `wallet`, `shop`, `quest`, `pool`, `bundle`, `prefab`, `mesh`, `albedo`, `normal`, `base`, `health`, `hitbox`, `hurtbox`, `shake`, `runner`, `pipeline`, `baker`, `streamer`, `migrator`, `recovery`, `patcher`, `settings`, `loading`, `pause`, `widgets`.

---

## MỤC 3 — MA TRẬN PHỤ THUỘC (STRICT DAG) & MÃ MODULE

| Tầng (Layer) | Thư mục Gốc | Mã Module | Quyền Tham chiếu (Chỉ hướng xuống) | Cấm Tuyệt đối |
| :--- | :--- | :--- | :--- | :--- |
| **Layer 0** | `assets/`, `data/`, `configuration/` | `M-00` → `M-15` | Không phụ thuộc bất kỳ file code `.gd` nào (0% script) | Toàn bộ `.gd` ở Layer 1–4 & Dev/CI |
| **Layer 1** | `foundation/` | `M-16` → `M-19` | Chỉ dùng Godot Engine API & Layer 0 (đường dẫn cấu hình) | Layer 2, Layer 3, Layer 4, `tools/`, `tests/` |
| **Layer 2K** | `domain/kernel/` | `M-20` → `M-23` | Layer 1 (`foundation/`) | `domain/systems/`, Layer 3, Layer 4 |
| **Layer 2A** | `domain/systems/{attributes, locomotion, combat, navigation, world}` | `M-24` → `M-28` | Layer 0, Layer 1, Layer 2K (Theo thứ tự: `attributes`/`locomotion` ← `combat`/`navigation` ← `world`) | Layer 2B, Layer 3, Layer 4, singleton `App` |
| **Layer 2B** | `domain/systems/{player, camera, artificial_intelligence, cultivation, inventory, economy, quest, dialogue, environment, audio, visual_effects, cinematics}` | `M-29` → `M-40` | Layer 0, Layer 1, Layer 2K, Layer 2A | Gọi ngang sang module Bậc 2B khác, Layer 3, Layer 4, singleton `App` |
| **Layer 3** | `application/` | `M-41` → `M-45` | Layer 0, Layer 1, Layer 2 (2K, 2A, 2B) | Layer 4 (`user_interface/`), `tools/`, `tests/` |
| **Layer 4** | `user_interface/`, `bootstrap/` | `M-46` → `M-50` | Layer 0, Layer 1 (`Result`, `SafeArea`), Layer 3 (`flow`, `input_router`, `view_models`); `bootstrap/` được mount động `tools/` khi debug | **CẤM gọi thẳng Layer 2 (`domain/`)** |
| **Dev/CI** | `tests/`, `tools/` | `M-51` → `M-54` | Mọi tầng để kiểm thử & công cụ | **Bị loại bỏ 100% khi Export Release** |

---

## MỤC 4 — CÂY THƯ MỤC DỰ ÁN TOÀN PHẦN (PRODUCTION-READY)

> **Quy tắc Tạo Thư mục:** Khi khởi tạo dự án ở Phase 0, tạo đầy đủ toàn bộ cây thư mục dưới đây (có thể đặt `.gitkeep` tạm thời trong các thư mục rỗng trước khi `DOC-02` và `DOC-03` điền file thật, và xóa `.gitkeep` sau khi thư mục đã có file).

```text
aoiverse/
│
├── bootstrap/                                         # [M-50 | Layer 4] Khởi động, Probe phần cứng, Warmup Shader
│
├── configuration/                                     # [M-01 | Layer 0] Cấu hình JSON theo môi trường & đồ họa
│   ├── environments/                                  # Cấu hình dev / staging / production
│   ├── quality_presets/                               # Preset low / medium / high / custom
│   └── telemetry/                                     # Feature flags, ngưỡng cảnh báo nhiệt & hiệu năng
│
├── data/                                              # [M-02 → M-08 | Layer 0] Dữ liệu thuần thiết kế game
│   ├── schemas/                                       # [M-02] 14 JSON Schemas kiểm định toàn bộ catalog & balance
│   ├── registries/                                    # [M-03] Bảng ánh xạ ID -> Đường dẫn Asset / Scene / Sound
│   ├── catalog/                                       # [M-04] Danh mục thực thể (skills, items, enemies, quests, realms...)
│   ├── balance/                                       # [M-05] Thông số cân bằng (combat, cultivation, economy, artificial_intelligence)
│   ├── world/                                         # [M-06] Bản đồ Cell, vùng đất, điểm dịch chuyển, bảng thời tiết
│   ├── dialogues/                                     # [M-07] Cây hội thoại JSON theo từng nhân vật / nhiệm vụ
│   └── localization/                                  # [M-08] Ngôn ngữ nguồn & bản dịch (.csv, .po cho Tiếng Việt / Tiếng Anh)
│
├── assets/                                            # [M-09 → M-15 | Layer 0] Tài nguyên thuần (0% Gameplay Script)
│   ├── shared_libraries/                              # [M-09] Tài nguyên dùng chung không phá tính tự trị Actor
│   │   └── humanoid_animations/                       # Thư viện animation chuẩn SkeletonProfileHumanoid
│   ├── actors/                                        # [M-10] Mỗi thực thể 1 thư mục tự trị duy nhất một tầng
│   │   ├── hero/                                      # Nhân vật chính (.glb, albedo, normal, surface_masks, material, prefab)
│   │   ├── elder_villager/                            # Nhân vật phụ (NPC) mẫu
│   │   ├── spirit_slime/                              # Quái thường mẫu
│   │   └── crimson_sword_boss/                        # Boss mẫu
│   ├── environment/                                   # [M-11] Tài sản môi trường độc lập từng món
│   │   ├── pine_tree/
│   │   ├── ancient_rock/
│   │   ├── sect_pavilion/
│   │   └── water_plane/
│   ├── world_regions/                                 # [M-12] Các vùng bản đồ tĩnh ghép sẵn để Streamer nạp theo Cell
│   │   ├── bamboo_valley/                             # Vùng tân thủ (Static meshes + Terrain + NavMesh + Lightmap + Anchors)
│   │   └── cloud_sect/                                # Vùng tông môn
│   ├── visual_effects/                                # [M-13] Scene hiệu ứng thuần hình ảnh (GPUParticles3D + Trail3D, 0 script)
│   │   ├── combat/
│   │   ├── weather/
│   │   └── environmental/
│   ├── shaders/                                       # [M-14] 1 tổ hợp shader thống nhất (Forward+ / Mobile / Compatibility)
│   │   └── includes/                                  # Các file .gdshaderinc dùng chung (NDC, sRGB, gió, ẩm ướt, độ sâu)
│   ├── fonts/                                         # Bộ chữ hỗ trợ đầy đủ Unicode Tiếng Việt & MSDF
│   ├── audio/                                         # [M-15] Tệp âm thanh gốc (.ogg, .wav)
│   │   ├── music/
│   │   ├── sound_effects/
│   │   └── ambience/
│   └── themes/                                        # Giao diện Theme Godot, icon và ảnh nền UI
│       ├── icons/
│       └── textures/
│
├── foundation/                                        # [M-16 → M-19 | Layer 1] Hạ tầng kỹ thuật độc lập Game Logic
│   ├── interfaces/                                    # [M-16] Hợp đồng nền tảng (@abstract CrashReporter, CloudStorage, Poolable...)
│   ├── patterns/                                      # [M-17] Result, Typed EventBus, ObjectPool v2, FiniteStateMachine
│   ├── services/                                      # [M-18] SaveStorage, DataStore, AssetLoader, PoolAdapter, Telemetry, PlatformAdapters
│   └── utilities/                                     # [M-19] MultiChannelClock, RandomGenerator, JsonCoercion, Validation, Freeze, SafeArea
│
├── domain/                                            # [M-20 → M-40 | Layer 2] Toàn bộ Quy tắc & Mô phỏng Gameplay
│   ├── kernel/                                        # [Layer 2K] Định nghĩa cốt lõi dùng chung toàn Domain
│   │   ├── definitions/                               # [M-20] Lớp dữ liệu tĩnh ánh xạ từ JSON (Combat, Skill, Item, Realm, Economy)
│   │   ├── interfaces/                                # [M-21] Hợp đồng Capability Component (Damageable, Persistent, StatSource, Interactable)
│   │   ├── value_objects/                             # [M-22] Dữ liệu giá trị bất biến (DamagePayload, WorldPosition)
│   │   └── events/                                    # [M-23] Event DTOs (Base, EventNames, HitLanded, RealmBreakthrough, RegionChanged...)
│   └── systems/                                       # Hệ thống mô phỏng Gameplay (Không gọi Singleton App!)
│       ├── attributes/                                # [M-24 | 2A] StatBlock, Modifier, Calculator (Pipeline tính chỉ số)
│       ├── locomotion/                                # [M-25 | 2A] Vật lý di chuyển, Root Motion, leo trèo, mặt nước
│       ├── combat/                                    # [M-26 | 2A] DamageMath, Pipeline, Health, ResourcePool, Hitbox/Hurtbox, Projectiles, Targeting, Loadout
│       ├── navigation/                                # [M-27 | 2A] Quản lý NavigationRegion3D theo Cell & tối ưu Agent
│       ├── world/                                     # [M-28 | 2A] CellStreamer, OriginShifting (512m), CellState, LodProxy
│       ├── player/                                    # [M-29 | 2B] Bộ não điều khiển nhân vật chính & Bộ đệm lệnh Input
│       │   └── states/                                # Máy trạng thái nhân vật (Idle, Move, Attack, Dodge, Hurt, Dead)
│       ├── camera/                                    # [M-30 | 2B] Rig, OffsetRig, AntiClip (*_into), Shake, Occlusion
│       │   └── modes/                                 # Chế độ máy quay (FirstPerson, ThirdPerson, LockOn, Cinematic)
│       ├── artificial_intelligence/                   # [M-31 | 2B] Director (Token tấn công), Perception (*_into), Controller, BehaviorTree
│       ├── cultivation/                               # [M-32 | 2B] Tu luyện Linh khí, Cảnh giới, Độ kiếp (Breakthrough)
│       ├── inventory/                                 # [M-33 | 2B] Túi đồ (Bag), Trang bị (Equipment), Xếp chồng (Stack)
│       ├── economy/                                   # [M-34 | 2B] Ví Linh thạch (Wallet), Cửa hàng (Shop), Luyện đan & Rèn khí (Crafting)
│       ├── quest/                                     # [M-35 | 2B] Theo dõi tiến độ và điều kiện nhiệm vụ
│       ├── dialogue/                                  # [M-36 | 2B] Bộ chạy hội thoại rẽ nhánh dựa trên cờ thế giới
│       ├── environment/                               # [M-37 | 2B] Chu kỳ Ngày/Đêm (TimeCycle) & Bộ điều phối Thời tiết (WeatherDirector)
│       ├── audio/                                     # [M-38 | 2B] MusicPlayer, SoundEffectsPlayer (Coalescing + Limiter), SpatialAudio
│       ├── visual_effects/                            # [M-39 | 2B] Pooled Spawner, CameraOverlay (Canvas), DepthCompositor (Forward+/Mobile)
│       └── cinematics/                                # [M-40 | 2B] Khung chạy cắt cảnh nội bộ (Cutscenes)
│
├── application/                                       # [M-41 → M-45 | Layer 3] Ca sử dụng, Lắp ráp DI, Lưu trữ, Live-Ops
│   ├── session/                                       # [M-41] SessionRunner (Teardown Gate), Assembly (Pure DI), Population (Spawn theo Cell)
│   ├── coordinators/                                  # [M-42] Điều phối liên miền (Loot, Rewards, Interact, FastTravel, DeathRespawn)
│   ├── persistence/                                   # [M-43] SaveCoordinator (Pause Flush), Bundle, SchemaMigrator, QuarantineRecovery
│   ├── view_models/                                   # [M-44] Chuyển Domain Events -> Signals cho UI (HUD, Inventory, Cultivation, Shop, Map...)
│   └── live_operations/                               # [M-45] AssetPacks (PAD/ODR), Patcher (Ed25519), RemoteConfig, PrivacyAccount
│
├── user_interface/                                    # [M-46 → M-49 | Layer 4] Giao diện (Chỉ liên kết ViewModels Layer 3)
│   ├── screens/                                       # [M-46] Màn hình toàn cảnh
│   │   ├── main_menu/                                 # Màn hình chính & Quản lý khe lưu
│   │   ├── settings/                                  # Cài đặt Đồ họa, Âm thanh, Ngôn ngữ & Chỉnh vị trí nút cảm ứng
│   │   ├── loading/                                   # Màn hình chờ Stream & Warmup Shader
│   │   └── pause/                                     # Màn hình tạm dừng
│   ├── heads_up_display/                              # [M-47] Thanh máu, Linh lực, Ô chiêu thức, Bản đồ nhỏ (Minimap)
│   ├── panels/                                        # [M-48] Các bảng chức năng mở đè
│   │   ├── inventory/
│   │   ├── cultivation/
│   │   ├── quest/
│   │   ├── dialogue/
│   │   ├── shop_and_crafting/
│   │   └── world_map/
│   └── widgets/                                       # [M-49] Thành phần tái sử dụng (TouchControls, Dialogs, Tooltips, StatRows)
│
├── tests/                                             # [M-51 | Dev/CI Only — Loại bỏ khi Release]
│   ├── foundation/                                    # Kiểm thử ObjectPool, Result, EventBus, JsonCoercion
│   ├── data/                                          # Kiểm thử Schema & Cross-Reference giữa các JSON/Registries
│   ├── combat/                                        # Kiểm thử công thức DamageMath, Status, Projectile
│   ├── integration/                                   # Kiểm thử chu trình Gameplay hoàn chỉnh (Combat -> Loot -> Quest -> Save -> Reload)
│   └── benchmarks/                                    # Đo lường rò rỉ bộ nhớ, Orphan Nodes & Stress Test Pool
│
└── tools/                                             # [M-52 → M-54 | Dev/CI Only — Loại bỏ khi Release]
    ├── data_validator/                                # [M-52] Công cụ dòng lệnh kiểm tra Schema, Cross-Ref & Dấu Tiếng Việt
    ├── developer_overlay/                             # [M-53] Bảng thông số Debug & Lệnh Cheat (chỉ nạp động khi Debug)
    ├── release_auditor/                               # [M-54] Quét .pck/.aab sau build xác nhận 0% tools/*, tests/* & 16KB ELF Alignment
    └── build_scripts/                                 # Script CI/CD, đồng bộ .uid và xuất bản đa nền tảng
```

### Danh sách Phẳng Toàn bộ Thư mục (Dành cho AI Agent Tạo Hàng loạt Không Sai Sót)
AI ở Phase 0 dùng đúng danh sách 104 đường dẫn dưới đây để tạo cây thư mục nguyên vẹn (0 thiếu, 0 thừa):

```text
bootstrap
configuration/environments
configuration/quality_presets
configuration/telemetry
data/schemas
data/registries
data/catalog
data/balance
data/world
data/dialogues
data/localization
assets/shared_libraries/humanoid_animations
assets/actors/hero
assets/actors/elder_villager
assets/actors/spirit_slime
assets/actors/crimson_sword_boss
assets/environment/pine_tree
assets/environment/ancient_rock
assets/environment/sect_pavilion
assets/environment/water_plane
assets/world_regions/bamboo_valley
assets/world_regions/cloud_sect
assets/visual_effects/combat
assets/visual_effects/weather
assets/visual_effects/environmental
assets/shaders/includes
assets/fonts
assets/audio/music
assets/audio/sound_effects
assets/audio/ambience
assets/themes/icons
assets/themes/textures
foundation/interfaces
foundation/patterns
foundation/services
foundation/utilities
domain/kernel/definitions
domain/kernel/interfaces
domain/kernel/value_objects
domain/kernel/events
domain/systems/attributes
domain/systems/locomotion
domain/systems/combat
domain/systems/navigation
domain/systems/world
domain/systems/player/states
domain/systems/camera/modes
domain/systems/artificial_intelligence
domain/systems/cultivation
domain/systems/inventory
domain/systems/economy
domain/systems/quest
domain/systems/dialogue
domain/systems/environment
domain/systems/audio
domain/systems/visual_effects
domain/systems/cinematics
application/session
application/coordinators
application/persistence
application/view_models
application/live_operations
user_interface/screens/main_menu
user_interface/screens/settings
user_interface/screens/loading
user_interface/screens/pause
user_interface/heads_up_display
user_interface/panels/inventory
user_interface/panels/cultivation
user_interface/panels/quest
user_interface/panels/dialogue
user_interface/panels/shop_and_crafting
user_interface/panels/world_map
user_interface/widgets
tests/foundation
tests/data
tests/combat
tests/integration
tests/benchmarks
tools/data_validator
tools/developer_overlay
tools/release_auditor
tools/build_scripts
```

---

## MỤC 5 — LỘ TRÌNH THỰC THI TỔNG THỂ & CỔNG KIỂM ĐỊNH (PHASE 0 → PHASE 7)

Mọi tiến độ đều bị chặn bởi Cổng Kiểm định (Gate). Không vượt Phase khi Gate trước chưa đạt 100%.

| Giai đoạn | Phạm vi Hệ thống & Module Mã | Cổng Kiểm định Bắt buộc (Definition of Done) |
| :--- | :--- | :--- |
| **Phase 0: Nền tảng & Khung Thư mục** | Khởi tạo toàn bộ cây thư mục Mục 4, `project.godot`, `export_presets.cfg`, `.gitattributes`, Autoload `App` (`M-16..M-54` khung), `bootstrap/` (`M-50`). | Mở Godot `4.8` 0 lỗi parser; `exclude_filter="tools/*,tests/*"`; đủ toàn bộ cờ Strict Typing; chạy được màn hình Entry + Capability Probe giả lập cả 3 renderer. |
| **Phase 1: Hạ tầng & Schema Dữ liệu** | `foundation/` (`M-16..M-19`), `data/schemas/` (`M-02`), `tools/data_validator/` (`M-52`), `tests/foundation/` & `tests/data/`. | `JsonCoercion` hoạt động đúng kiểu `int`/`Vector3`; toàn bộ 14 schemas + bộ kiểm tra Cross-Reference + kiểm tra ký tự Tiếng Việt chạy Pass 100% ở chế độ `--headless`. |
| **Phase 2: Miền Cốt lõi & Pure DI** | `domain/kernel/` (`M-20..M-23`), `application/session/assembly.gd` (`M-41`), `application/persistence/` (`M-43`). | 0 cảnh báo vòng lặp phụ thuộc DAG; `Result` được xử lý 100% nhờ `RETURN_VALUE_DISCARDED = Error`; Save/Load vượt qua bài test mất điện đột ngột (Atomic Rename + Quarantine) và Flush khi Pause. |
| **Phase 3: Nhân vật, Camera & Bộ Shader** | `assets/` mẫu (`M-09..M-14`), `locomotion` (`M-25`), `player` (`M-29`), `camera` (`M-30`), `visual_effects` (`M-39`). | Scale toàn bộ model `= (1,1,1)`; `camera/anti_clip.gd` chạy 100% bằng `*_into()` 0 allocation; Camera + Nhân vật mượt ở 90Hz/120Hz nhờ Physics Interpolation; Bộ shader biên dịch sạch cả `Forward+`, `Mobile`, `GL Compatibility`. |
| **Phase 4: Chiến đấu, AI & Kiểm soát Ngân sách** | `attributes` (`M-24`), `combat` (`M-26`), `artificial_intelligence` (`M-31`), `audio` (`M-38`), `tests/combat/` & `benchmarks/`. | 0 allocation mới trong Combat Loop; `Trail3D` không kéo vệt lỗi khi Pool thu hồi; Âm thanh không clipping khi đánh AOE 15 quái; Pass CI Headless Leak Test + Pass Trace thực tế trên máy Android 3–4 GB RAM (`<= 33.3ms`, `<= 150 Draw Calls`). |
| **Phase 5: Vòng lặp RPG, Kinh tế & Giao diện** | `cultivation` (`M-32`), `inventory` (`M-33`), `economy` (`M-34`), `quest` (`M-35`), `dialogue` (`M-36`), `coordinators` (`M-42`), `view_models` (`M-44`), `user_interface/` (`M-46..M-49`). | Hoàn thành luồng chơi khép kín không lỗi: Đánh quái -> Nhặt đồ -> Trả nhiệm vụ -> Mua/Luyện đan -> Đột phá cảnh giới -> Lưu -> Đổi Slot Save sạch sẽ qua Session Teardown Gate; Chỉnh layout nút cảm ứng hoạt động đúng. |
| **Phase 6: Thế giới Mở, Thời tiết & Live-Ops** | `navigation` (`M-27`), `world` (`M-28`), `environment` (`M-37`), `cinematics` (`M-40`), `session/population.gd` (`M-41`), `live_operations` (`M-45`). | Streaming đa Cell + `OriginShifting` ở 512m không giật hình, không hỏng AI path, không sai tọa độ Save; Vá `.pck` xác thực thành công chữ ký Ed25519; Flow xóa tài khoản/quyền riêng tư đầy đủ. |
| **Phase 7: Xuất bản & Kiểm toán Release** | `tools/release_auditor/` (`M-54`), `tools/build_scripts/`, Xuất bản Android AAB, iOS, PC, Web. | `release_auditor` xác nhận gói xuất chứa **0% `tools/*` & `tests/*`**; Base AAB `<= 150MB`; Toàn bộ thư viện `.so` căn lề 16 KB (API 36); Test máy thật 30 phút liên tục không tràn RAM, không văng app. |

---

### Quy tắc Điều phối AI giữa các Tài liệu (`DOC-01` -> `DOC-02` -> `DOC-03`)
* Khi bạn giao cho AI **tạo thư mục**: chỉ cần đưa **BẢN 1 (`DOC-01`)**.
* Khi bạn giao cho AI **viết code bất kỳ module nào** (ví dụ `M-26 Combat` hoặc `M-43 Persistence`): bạn đưa **BẢN 1 (`DOC-01`)** + phần đặc tả module đó trong **BẢN 2 (`DOC-02`)** -> AI sẽ tạo đúng đường dẫn, đúng tên file, đúng chữ ký hàm, đúng Dependency Injection và khớp 100% với code của các AI khác đang viết các module còn lại.
* Khi bạn giao cho AI **tạo dữ liệu `.json`, `.csv`, `.po`, `.tscn`, `.cfg`**: bạn đưa **BẢN 1 (`DOC-01`)** + **BẢN 3 (`DOC-03`)**.
