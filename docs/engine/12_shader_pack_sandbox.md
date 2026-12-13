# Engine 12: Sandboxed Shader Pack System (`ShaderPackSubsystem`)

**Document ID:** `ENG-12`  
**Module Path:** `res://source/engine/rendering/shader_pack_subsystem.gd`  
**Dependencies:** `STD-01`, `ENG-03`, `ENG-08`, `ENG-10`

---

## 1. Kiểm Duyệt & Cách Ly Gói Shader Cộng Đồng

1. **Thư Mục & Định Dạng:** Hỗ trợ nạp trực tiếp thư mục giải nén hoặc tệp `.zip` tại `user://shader_packs/` thông qua lớp `ZIPReader` C++. Lưu lựa chọn kích hoạt được mã hóa tại `user://shader_packs/active_pack.enc`.
2. **Whitelist 7 Slots Được Phép Ghi Đè:**
   * `character_toon.gdshader`
   * `environment_terrain.gdshader`
   * `vegetation_wind.gdshader`
   * `stylized_water.gdshader`
   * `sky_atmosphere.gdshader`
   * `vfx_particles.gdshader`
   * `post_process.gdshader`
3. **Chặn Mã Độc & Rò Rỉ `gl_compatibility`:**
   * Từ chối ngay lập tức mọi gói thiếu `pack.json` hợp lệ, hoặc chứa tệp ngoài whitelist (`.gd`, `.cs`, `.pck`, `.so`, `.dll`, `.exe`, `.sh`, `.dylib`).
   * Quét cú pháp GLSL chặn từ khóa không tương thích `gl_compatibility` (như `compute`, `imageStore`, `shared`) trước khi biên dịch thử.
   * **Áp dụng an toàn (`Apply`):** Chạm xem trước thông tin -> chỉ khi người chơi bấm **Kích Hoạt (Apply)** mới biên dịch. Nếu biên dịch lỗi, tự động rollback về gói mặc định và đánh dấu gói lỗi trên `ShaderPackModal`.
