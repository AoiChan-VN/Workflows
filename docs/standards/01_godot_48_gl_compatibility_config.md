# Standards 01: Godot v4.8-Stable `gl_compatibility` Configuration & Compiler Rules

**Document ID:** `STD-01`  
**Engine:** Godot Engine v4.8-Stable (GDScript 2.0)  
**Renderer:** `gl_compatibility` (OpenGL ES 3.0 / ANGLE)  
**Dependencies:** `PLAN-00`

---

## 1. Cấu Hình `res://project.godot` Chuẩn Production Mobile (`gl_compatibility`)

Tệp `project.godot` khóa cứng phương thức kết xuất **`gl_compatibility`** cho cả Desktop preview lẫn Mobile export, tắt hoàn toàn Vulkan (`mobile`) và `forward_plus`. Đồng thời cấu hình sẵn 8 lớp va chạm vật lý, nội suy vật lý 60Hz và `shader_globals`.

```ini
config_version=5

[application]
config/name="MobileActionRPG"
run/main_scene="res://source/main.tscn"
config/features=PackedStringArray("4.8", "GL Compatibility", "Mobile")

[autoload]
GameEngine="*res://source/engine/kernel/game_engine.gd"

[audio]
buses/default_bus_layout="res://default_bus_layout.tres"

[display]
window/size/viewport_width=1280
window/size/viewport_height=720
window/stretch/mode="canvas_items"
window/stretch/aspect="expand"
window/handheld/orientation=6

[input_devices]
pointing/emulate_touch_from_mouse=true
sensors/enable_gyroscope=true
sensors/enable_accelerometer=true

[layer_names]
3d_physics/layer_1="Terrain"
3d_physics/layer_2="PlayerBody"
3d_physics/layer_3="EnemyBody"
3d_physics/layer_4="PlayerHurtbox"
3d_physics/layer_5="EnemyHurtbox"
3d_physics/layer_6="LootSensor"
3d_physics/layer_7="Interactable"
3d_physics/layer_8="CameraOccluder"

[physics]
common/physics_ticks_per_second=60
common/max_physics_steps_per_frame=4
common/physics_interpolation=true

[rendering]
renderer/rendering_method="gl_compatibility"
renderer/rendering_method.mobile="gl_compatibility"
textures/vram_compression/import_etc2_astc=true
textures/default_filters/anisotropic_filtering_level=1
scaling_3d/mode=0
scaling_3d/scale=1.0
anti_aliasing/quality/msaa_3d=0
anti_aliasing/quality/screen_space_aa=0
occlusion_culling/use_occlusion_culling=true
shadows/directional_shadow/size=1024
shadows/directional_shadow/soft_shadow_filter_quality=0
lights_and_shadows/positional_shadow/atlas_size=1024
environment/defaults/default_clear_color=Color(0.08, 0.1, 0.14, 1)

[shader_globals]
wind_strength={
"type": "float",
"value": 0.35
}
wind_direction={
"type": "vec2",
"value": Vector2(1, 0.4)
}
```

---

## 2. Giới Hạn Phần Cứng Bắt Buộc Của `gl_compatibility` (GLES3 / ANGLE)

Để không phát sinh lỗi đen màn hình, vỡ shader hoặc sụt FPS trên GPU Mali/Adreno/Apple:

1. **Giới hạn Sampler & Uniform:** Mỗi `.gdshader` chỉ dùng tối đa **6–8 `sampler2D`** (trần GLES3 là 16 textures gồm cả shadow map). Gom các map phụ (`Roughness`, `Metallic`, `AO`) vào 1 ảnh kênh RGB (`ORM Texture`) để tiết kiệm 2 texture slot và 66% VRAM.
2. **Cấm Compute Shader & `RenderingDevice`:** `gl_compatibility` không có Vulkan `RenderingDevice`. Mọi hiệu ứng hạt dùng `GPUParticles3D` (chế độ Transform Feedback của GLES3) hoặc `CPUParticles3D` gọn nhẹ cho mobile siêu yếu.
3. **Chính sách `DEPTH_TEXTURE` & `SCREEN_TEXTURE`:**
   * Trên OpenGL ES 3.0, đọc `DEPTH_TEXTURE` ép GPU sao chép depth buffer gây tốn băng thông trên Tile-Based Renderer (Mali/Adreno). Chỉ bật `use_depth_foam` ở mức đồ họa Cao (`Preset >= HD`), mặc định dùng **Vertex Color Alpha / Height Fade** với chi phí bằng `0`.
   * Khi dùng `DEPTH_TEXTURE`, bắt buộc chuẩn hóa NDC theo `#if CURRENT_RENDERER == RENDERER_COMPATIBILITY` (`raw_depth * 2.0 - 1.0`).
4. **Shadow Atlas Tối Ưu:** Giữ `directional_shadow/size = 1024` (Balanced) hoặc `2048` (HD), dùng `soft_shadow_filter_quality = 0` (Hard/2-tap PCF) để tránh stall fragment shader.
5. **Tắt Glow/SSR/SSAO/SSIL Mặc Định:** Trong `gl_compatibility`, hiệu ứng hậu kỳ đa pass (multi-pass post-processing) tiêu tốn fill-rate rất nặng. Sử dụng ánh sáng Toon Rim + Baked Lightmap + Vertex AO để đạt hình ảnh sắc nét mà vẫn giữ 60–120 FPS.

---

## 3. 10 Luật Thép Biên Dịch Godot v4.8-Stable (0 Errors & 0 Warnings)

1. **Duy Nhất 1 Autoload Không `class_name`:** Chỉ `GameEngine` nằm trong `[autoload]` của `project.godot`. Tệp `game_engine.gd` tuyệt đối không khai báo `class_name GameEngine` (tránh lỗi *Class hides a global script class*).
2. **100% Pure Offline Singleplayer Mobile:** Cấm `ENetMultiplayerPeer`, `WebRTCMultiplayerPeer`, RPC hoặc cấu hình export PC/Console.
3. **Zero-Runtime-Allocation:** Cấm gọi `load()`, `ResourceLoader.load()`, `.instantiate()`, `.queue_free()` bên trong `_process()`, `_physics_process()`, hệ thống chiến đấu, AI, nhặt đồ.
4. **100% Static Typing:** Mọi biến, tham số, hàm trả về và Collection (`Array[T]`, `Dictionary[K, V]`) phải khai báo kiểu tường minh.
5. **`StringName` Cho Mọi ID Tra Cứu:** Toàn bộ ID kỹ năng, vật phẩm, loài, VFX, SFX dùng `StringName` (`&"atk_01"`) để so sánh con trỏ `O(1)`.
6. **Chống Lỗi Chia Nguyên (`INTEGER_DIVISION`):** Luôn ép kiểu `float(a) / float(b)` trước mọi phép chia tỷ lệ.
7. **Crypto & Hashing Chuẩn Godot 4.8 C++:** Dùng `AESContext`, `HMACContext`, `HashingContext`, `Crypto` của C++; cấm tự viết mã hóa bằng GDScript hoặc gọi `.md5_text()` trực tiếp lên `PackedByteArray`.
8. **An Toàn `Vector3` & `Basis.looking_at()`:** Kiểm tra `dir.length_squared() > 0.001` và `absf(dir.normalized().dot(Vector3.UP)) < 0.98` trước khi gọi `Basis.looking_at()`.
9. **Chống Trùng Tên Thuộc Tính Node:** Cấm đặt biến cục bộ tên `name`, `position`, `rotation`, `scale`, `visible`, `owner`, `process`, `ready` trong lớp kế thừa `Node`.
10. **Scaling 3D Chuẩn GLES3:** Thanh trượt Render Scale chỉ dùng `Viewport.SCALING_3D_MODE_BILINEAR` (`mode = 0`); cấm cấu hình `FSR2` / `MetalFX` (không hỗ trợ trên `gl_compatibility`).
