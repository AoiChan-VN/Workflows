# Standards 06: Asset Pipeline, GLES3 Import Budgets & Skeleton Socket Contracts

**Document ID:** `STD-06`  
**Module Path:** `res://assets/`  
**Dependencies:** `STD-01`, `STD-02`, `ENG-05`, `ENG-10`

---

## 1. Ngân Sách Đa Giác & Xương Cho `gl_compatibility` (Mobile 3GB–4GB RAM)

Để đảm bảo Draw Calls < `120` và tổng RAM dưới `320MB`, toàn bộ mô hình 3D (`.glb`) khi đưa vào `res://assets/` bắt buộc tuân thủ bảng giới hạn sau:

| Loại Tài Nguyên | Tam Giác Tối Đa (LOD0) | Tam Giác LOD1 (`> 35m`) | Số Xương Tối Đa (`Skeleton3D`) |
| :--- | :--- | :--- | :--- |
| **Player Character** | `14,000` tris | `—` (luôn gần Camera) | `<= 48` bones (tối ưu skinning GLES3) |
| **Boss** | `16,000` tris | `6,000` tris | `<= 48` bones |
| **Quái Thường (`CombatActor`)** | `4,500` tris | `1,800` tris | `<= 28` bones |
| **Thú Cưng / Linh Sủng** | `3,500` tris | `1,200` tris | `<= 24` bones |
| **VAT Swarm Unit (`SwarmMultiMesh`)** | `350` tris | `120` tris | `0` bones (dùng Vertex Animation Texture) |
| **Cây / Đá / Đạo Cụ Tĩnh** | `1,200` tris | `300` tris | `0` bones (`visibility_range_end` bật sẵn) |

---

## 2. Quy Tắc Texture Packing (ORM), Nén ETC2/ASTC & Audio

1. **Nén VRAM Bắt Buộc:** Bật `compress/mode = 2` (**VRAM Compressed — ETC2/ASTC**) cho 100% Texture 3D; tuyệt đối không để Uncompressed (`compress/mode = 0`) hoặc Lossless trên mô hình 3D.
2. **Gộp Kênh ORM:** Gom `Ambient Occlusion (R)` + `Roughness (G)` + `Metallic (B)` vào duy nhất 1 ảnh để giảm 66% dung lượng VRAM và giữ mỗi vật liệu tối đa `<= 3` Texture Samplers trên `gl_compatibility`.
3. **Độ Phân Giải Tối Đa:**
   * Player / Boss Albedo: `1024 x 1024` (tối đa `2048 x 2048` chỉ cho Boss chính).
   * Quái thường / Trang bị / Cỏ cây: `512 x 512` (cỏ bụi `256 x 256` atlas).
   * Bỏ Mipmaps cho UI Texture (`2D`), giữ Mipmaps cho toàn bộ Texture 3D.
4. **Audio Compression (`res://assets/audio/`):**
   * Nhạc nền (`BGM`, dài > 10s): `.ogg` Vorbis, `96–128 kbps`, bật `loop = true`.
   * Hiệu ứng (`SFX` ngắn < 3s): `.wav` PCM 16-bit `22050 Hz` hoặc `.ogg` cho Voice dài, Mono cho âm thanh 3D (`AudioStreamPlayer3D` chỉ hỗ trợ chuẩn không gian hóa tốt nhất trên kênh Mono).

---

## 3. Hợp Đồng Tên Socket Trên Skeleton3D (`BoneAttachment3D`)

Mọi tệp `.glb` nhân vật, thú cưỡi và quái vật phải đặt chính xác các điểm neo sau để Gameplay gắn vũ khí, VFX và cưỡi thú mà không cần chỉnh code:

| Tên Socket (`Node3D` / `Marker3D`) | Mục Đích Sử Dụng |
| :--- | :--- |
| `WeaponHandSocket` | Tay phải cầm vũ khí chính |
| `OffHandSocket` | Tay trái cầm vũ khí phụ / khiên |
| `BackSocket` | Đeo kiếm/vũ khí sau lưng khi cất |
| `FootMountSocket` | Neo phi kiếm / pháp khí dưới chân khi bay |
| `SaddleMountSocket` | Điểm ngồi trên lưng Linh sủng / Phi thuyền |
| `CompanionFollowAnchor` | Điểm neo sau vai trái Player cho `CompanionActor` |
| `HeadTopSocket` | Gắn VFX choáng (`STUN`) & thanh máu nổi |
| `ChestSocket` | Gắn VFX thiêu đốt (`BURN`), trúng độc (`POISON`) |
