# 06. 3-TIER SMART CULLING, MULTIMESH & MOBILE SHADERS
**DOCUMENT ID:** `DOC-06` | **MODULE PATHS:** `res://source/engine/spatial/`, `source/engine/rendering/`, `content/shaders/` | **DEPENDENCIES:** `DOC-01`, `DOC-02`

> **CHỈ THỊ KỸ THUẬT CHO AI:** Tài liệu này quy định kiến trúc tối ưu hóa kết xuất (Rendering Optimization) cho GPU Mobile (Adreno, Mali, Apple GPU). Mọi thực thể, địa hình, thực vật và hiệu ứng phải vận hành qua **Hệ Thống Ẩn/Hiện Thông Minh 3 Tầng (3-Tier Culling)** để không bao giờ lãng phí sức mạnh GPU/CPU vẽ các vật thể nằm sau lưng Camera hoặc bị che khuất sau núi/tường, kết hợp **Quản Lý MultiMesh Tự Động (GPU Instancing)** và **Biên Dịch Trước Shader (`PSOPrewarmer`)**.

---

## 1. HỆ THỐNG ẨN/HIỆN THÔNG MINH 3 TẦNG (3-TIER SMART CULLING)

Để tối đa hóa tốc độ khung hình trên thiết bị di động, hệ thống kết hợp đồng thời 3 lớp lọc hiển thị từ thô đến tinh:

### 1.1. Tầng 1 — Lọc Bán Kính Lưới Tọa Độ (`SpatialCullingSubsystem` — Ô lưới `32.0m x 32.0m`)
* **Bản Chất Chunk:** Ô lưới `32.0m x 32.0m` chỉ là vùng tọa độ ảo lọc Bật/Tắt hiển thị quanh Player, **tuyệt đối không phải là bản đồ `.tscn` chia nhỏ**.
* **Giới Hạn Bán Kính Động (`Dynamic Max Render Distance`):**
  * Giá trị tối thiểu: **`1` Chunk (`32m`)** dành cho thiết bị cấu hình yếu.
  * Giá trị tối đa: Tự động tính theo bán kính thực tế của Vùng bản đồ hiện tại (`ceil(region_radius / 32.0)`), với **ngưỡng trần an toàn phần cứng tối đa là `16` Chunks (`512m` bán kính / hơn `1km` đường kính)** để không bao giờ gây tràn RAM (OOM) trên điện thoại.
  * **HLOD Chân Trời (`Distant Landmark Proxy`):** Đối với các ngọn núi khổng lồ hoặc tháp cao nằm xa hơn `512m` (ngoài tầm của Chunk), sử dụng các mô hình siêu nhẹ (`HLOD` dưới 300 đa giác) luôn hiển thị ở đường chân trời để tạo cảm giác thế giới rộng vô tận mà không tốn RAM hay Draw Call.
* **Đồng Bộ Sương Mù (`EnvironmentFX`):** Tự động điều chỉnh `Environment.fog_depth_end = float(active_chunks) * 32.0` để che phủ mượt mà ranh giới bật/tắt hiển thị.

### 1.2. Tầng 2 — Tự Động Ẩn Vật Thể Nằm Sau Lưng Camera (`Frustum & Back-Camera Culling`)
* Ngoài việc GPU C++ tự bỏ qua các đa giác ngoài khung nhìn, các cụm đối tượng động, Props và Quái vật đều gắn **`VisibleOnScreenNotifier3D`** (kèm hộp bao `AABB` chuẩn xác).
* **Khi vật thể trượt ra sau lưng Camera hoặc ra khỏi mép màn hình (`screen_exited`):**
  * Tắt ngay cập nhật hoạt ảnh xương (`AnimationTree.active = false`).
  * Hạ tần suất cập nhật AI từ `60Hz` xuống **`5Hz`** (chỉ tính toán vị trí di chuyển cơ bản).
  * Tắt các hiệu ứng hạt phụ trợ trên người thực thể đó.
* **Khi vật thể quay lại khung hình (`screen_entered`):** Khôi phục ngay lập tức `AnimationTree.active = true` và AI `60Hz` ở khung hình hiện tại.

### 1.3. Tầng 3 — Tự Động Ẩn Vật Thể Bị Che Khuất Phía Trước (`Occlusion Culling`)
* Kích hoạt `rendering/occlusion_culling/use_occlusion_culling = true` trong `project.godot`.
* Lồng ghép các nút **`OccluderInstance3D`** (dùng hình khối đơn giản `BoxOccluder3D` / `PolygonOccluder3D`) bên trong các vách núi, tường thành, tòa nhà lớn.
* Khi một ngôi làng, rương báu hoặc đàn quái nằm phía sau ngọn núi hoặc bức tường (dù đang ở ngay phía trước hướng nhìn của Camera), GPU tự động loại bỏ 100% lệnh vẽ (Draw Calls) của chúng.

---

## 2. HỆ THỐNG QUẢN LÝ `MULTIMESH` TỰ ĐỘNG (`GPU INSTANCING`)

### 2.1. Rải Cảnh Quan & Địa Hình Tự Động (`ProceduralMultiMeshScatter`)
* Thay vì đặt hàng ngàn nút `MeshInstance3D` riêng lẻ, toàn bộ cây cối, bụi cỏ, đá vụn, chi tiết địa hình lặp lại được gom vào các **`MultiMeshInstance3D`** phân theo từng ô lưới `32.0m x 32.0m`.
* **Cơ Chế Sinh Tự Động Theo Quy Tắc:**
  * Đọc dữ liệu bề mặt địa hình (độ cao `Y` và vector pháp tuyến `Normal`).
  * Tự động phân bổ mật độ và loại vật thể: rải cỏ ở vùng đất bằng phẳng (`normal.y > 0.85`), rải đá vụn ở vách dốc (`normal.y <= 0.85`), tự động xoay ngẫu nhiên quanh trục `Y` và biến thiên kích thước (`0.8x` – `1.25x`).
  * Cho phép hiển thị hàng ngàn vật thể chỉ với **1 Draw Call duy nhất** cho mỗi loại Mesh.

### 2.2. Quản Lý Đàn Quái Vật Số Lượng Lớn Bằng `MultiMesh` (`SwarmMultiMeshController`)
* **Phân Tầng Thực Thể Chiến Đấu:**
  * **Quái tinh anh / Boss / Quái cận chiến gần Player (tối đa 25 con):** Sử dụng `CombatActor` từ `ActorPool` với Skeleton và Hitbox đầy đủ.
  * **Bầy sinh vật / Đàn quái số lượng lớn (50 – 200 con):** Sử dụng `MultiMeshInstance3D` kết hợp kỹ thuật **Vertex Animation Texture (VAT)** trong Shader. Toàn bộ chuyển động chạy, gầm, vung vuốt của hàng trăm con quái được tính toán trực tiếp trên GPU thông qua `instance_custom` data (`frame_offset`, `anim_state`), chỉ tốn **1 Draw Call duy nhất** trên toàn màn hình.

---

## 3. BIÊN DỊCH TRƯỚC SHADER (`PSOPrewarmer`) & 3 SHADERS MOBILE

### 3.1. `PSOPrewarmer` (`res://source/engine/rendering/pso_prewarmer.gd`)
* Tại màn hình khởi động (`BootScreen`), khởi tạo tạm các `QuadMesh` ẩn ngoài tầm nhìn (`Vector3(0.0, -500.0, 0.0)`), gán toàn bộ `Material` chứa `.gdshader` lên và render qua **2 khung hình** để ép GPU Driver biên dịch sẵn 100% mã máy Shader, loại bỏ hoàn toàn hiện tượng giật khung hình khi xuất chiêu lần đầu.

### 3.2. Đặc Tả 3 Shaders Cốt Lõi (`res://content/shaders/`)
1. **`toon_mobile.gdshader`:** Cel-shading 2 nấc (`smoothstep`) + Rim Light + `instance uniform float hit_flash : hint_range(0.0, 1.0) = 0.0;` để nháy trắng từng thực thể khi trúng đòn mà không phá vỡ GPU Batching.
2. **`vegetation_wind.gdshader`:** Dịch chuyển đỉnh lá cây/cỏ ngay tại Vertex Shader bằng sóng `sin` kết hợp tham số toàn cục `global uniform float wind_strength;` và `global uniform vec2 wind_direction;`.
3. **`stylized_water.gdshader`:** Cuộn 2 lớp Normal Map chéo hướng kết hợp `DEPTH_TEXTURE` để tự động tạo dải bọt trắng tại mép bờ tiếp xúc với đá và địa hình, tuyệt đối không dùng SSR nặng máy.
