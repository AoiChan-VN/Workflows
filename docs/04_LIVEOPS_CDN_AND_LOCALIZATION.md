# 04. LIVE-OPS CDN HOT-UPDATE & LOCALIZATION PIPELINE
**DOCUMENT ID:** `DOC-04` | **MODULE PATHS:** `res://source/engine/live_ops/`, `source/gameplay/data/` | **DEPENDENCIES:** `DOC-01`, `DOC-02`

> **CHỈ THỊ KỸ THUẬT CHO AI:** Hệ thống cập nhật nóng (Hot-Update) và cổng thông tin Web tĩnh vận hành trên hạ tầng **Cloudflare Pages + GitHub Pages** với chi phí bằng 0, tuân thủ 3 nguyên tắc vàng: **Fail-Safe (không bao giờ treo hoặc chặn game khi mất mạng, tắt tính năng hoặc thiếu file `.pck`)**, **Zero-Coupling (thay đổi tên miền Web hoặc Storage chỉ cần sửa 1 file JSON)**, và **Rolling Single File (luôn giữ duy nhất 1 file `.pck` trên máy người chơi)**.

---

## 1. HẠ TẦNG WEB TĨNH & HOT-UPDATE (`res://source/engine/live_ops/`)

### 1.1. Tách Biệt Cấu Hình Tuyệt Đối (`res://content/schemas/live_ops_config.json`)
Toàn bộ công tắc điều khiển và đường dẫn mạng của trò chơi được cô lập hoàn toàn vào một tệp JSON duy nhất. Khi nhà phát triển muốn tắt tính năng cập nhật nóng, đổi tên miền Cloudflare Pages, chuyển sang GitHub Pages, hoặc đổi kho lưu trữ file `.pck` (Cloudflare R2, AWS S3, GitHub Releases...), **chỉ cần chỉnh sửa tệp JSON này**, không đụng chạm bất kỳ dòng code nào:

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

### 1.2. Cấu Trúc Tệp Điều Khiển Trên Web Tĩnh (`version.json`)
Tệp này đặt trên GitHub Repository và tự động deploy lên Cloudflare Pages / GitHub Pages:

```json
{
  "has_active_patch": true,
  "patch_version": 1,
  "patch_url": "https://pages.dev",
  "patch_sha256": "8f434346648f6b96df89dda901c5176b10a6d83961dd3c1ac88b59b2dc327aa4",
  "patch_size_bytes": 3845120
}
```

### 1.3. Quy Trình `LiveOpsSubsystem` (`res://source/engine/live_ops/live_ops_subsystem.gd`)
Kế thừa từ `EngineSubsystem`, thực thi quy trình 4 bước an toàn tuyệt đối lúc Boot:

1. **Kiểm Tra Công Tắc Dev (`hot_update_enabled`):**
   * Đọc `live_ops_config.json`. Nếu `hot_update_enabled == false` hoặc cả 2 URL manifest đều rỗng: Bỏ qua hoàn toàn bước kết nối mạng, chỉ xác thực và mount `user://patches/active_patch.pck` (nếu đã có từ trước), sau đó chuyển ngay sang pha Boot tiếp theo.
2. **Bảo Mật Chống Sửa File Cục Bộ (Tamper Detection):**
   * Trước khi mount `user://patches/active_patch.pck`, tính lại mã băm **SHA-256** qua `HashingContext` và đối chiếu với `user://patches/manifest.json`.
   * Nếu người chơi dùng công cụ ngoài tự ý chỉnh sửa dù chỉ 1 byte trong file `.pck`, mã SHA-256 sai lệch -> Hệ thống lập tức xóa file bị sửa đó và từ chối mount.
3. **Cơ Chế Fail-Safe (Không Bao Giờ Dừng Hoặc Treo Ứng Dụng):**
   * Gửi `HTTPRequest` tới `primary_manifest_url` với giới hạn `request_timeout_sec` (4 giây). Nếu lỗi hoặc quá giờ -> Tự động thử `fallback_manifest_url`.
   * **Xử lý mọi ngoại lệ:** Nếu thiết bị bật chế độ máy bay (Offline), lỗi HTTP (`404`, `500`, `503`), lỗi phân tích JSON, `has_active_patch == false`, `patch_url == ""`, hoặc file `.pck` trên server bị thiếu -> **TUYỆT ĐỐI KHÔNG chặn màn hình hay báo lỗi dừng game**. Hệ thống ghi log nhẹ (`"LiveOps: Offline or no patch available, proceeding with local assets"`) và tiếp tục khởi động bình thường.
4. **Cơ Chế Rolling Single File (Chống Phình Dung Lượng Bộ Nhớ):**
   * Trên CDN luôn đóng gói **1 bản vá tích lũy mới nhất (Cumulative Patch)** chứa toàn bộ cập nhật tính từ bản cài đặt gốc (biên dịch kèm khóa mã hóa AES-256).
   * Khi tải bản mới về tệp tạm `user://patches/download.tmp`: Xác thực SHA-256 khớp 100% -> Xóa sạch tệp `active_patch.pck` cũ -> Đổi tên `download.tmp` thành `active_patch.pck` -> Cập nhật `manifest.json` -> Gọi `ProjectSettings.load_resource_pack("user://patches/active_patch.pck", true)`.
   * Thư mục `user://patches/` trên máy người chơi **luôn chỉ tồn tại duy nhất 1 tệp `.pck`**, dung lượng không bao giờ tăng dần theo thời gian.

---

## 2. QUY TRÌNH DỮ LIỆU EXCEL -> JSON (`res://content/schemas/`)

1. **Tách Biệt Công Cụ Thiết Kế & Dữ Liệu Runtime:**
   * **PDF:** Chỉ dùng làm tài liệu thiết kế nội bộ (GDD, Wireframe UI/UX) cho con người đọc. Cấm đưa tệp `.pdf` vào gói cài đặt `res://`.
   * **Excel (`.xlsx`) / Google Sheets:** Dùng để Game Designer nhập thông số cân bằng (chỉ số vũ khí, chuỗi combo, tỷ lệ rơi đồ, máu quái).
   * **Build Pipeline Export:** Dữ liệu từ Excel được xuất ra định dạng **JSON chuẩn hóa** đặt trong `res://content/schemas/` (`items.json`, `skills.json`, `actors.json`, `quality_tiers.json`).
2. **Nạp O(1) Lúc Khởi Động (`CatalogSubsystem`):**
   * Tại màn hình Boot, `CatalogSubsystem` đọc toàn bộ tệp JSON một lần duy nhất, chuyển khóa ID sang kiểu `StringName` (`&"sword_01"`) và lưu trên RAM để đạt tốc độ truy xuất tức thì `O(1)`.

---

## 3. HỆ THỐNG ĐA NGÔN NGỮ 2 TẦNG CHUẨN STUDIO (`res://content/locales/`)

Để tránh sự bất tiện của file CSV chung dòng và không nhồi nhét văn bản dài vào JSON, hệ thống bản địa hóa được chia thành **2 tầng tách biệt**:

### 3.1. Tầng 1: Chuỗi Ngắn Dùng Chuẩn GNU Gettext (`.po`)
* **Phạm vi:** Nhãn nút bấm UI/HUD, thông báo hệ thống, tên ngắn gọn của vật phẩm, kỹ năng, quái vật.
* **Định dạng:** Tệp văn bản thuần **`.po`** đặt tại `res://content/locales/<lang>/strings/` (`ui_hud.po`, `catalog.po`). Biên tập viên có thể mở bằng Notepad hoặc sửa trực tiếp ngay trên giao diện Web của GitHub mà không cần cài phần mềm riêng:
  ```po
  msgid ""
  msgstr ""
  "Language: vi\n"
  "Content-Type: text/plain; charset=UTF-8\n"

  msgid "UI_BTN_ATTACK"
  msgstr "Tấn Công"

  msgid "ITEM_SWORD_ORIGIN_NAME"
  msgstr "Thanh Kiếm Khởi Nguyên"
  ```
* **Tối ưu RAM:** Lúc khởi động, `LocaleSubsystem` chỉ gọi `TranslationServer.add_translation()` cho đúng ngôn ngữ người chơi đang chọn (`vi` hoặc `en`), không nạp các ngôn ngữ khác vào bộ nhớ.

### 3.2. Tầng 2: Văn Bản Dài Dùng Tài Liệu Độc Lập (`.bbcode`)
* **Phạm vi:** Cốt truyện vật phẩm (Item Lore), truyền thuyết thế giới, nội dung thư từ, mô tả nhiệm vụ dài nhiều đoạn.
* **Định dạng:** Mỗi bài viết là một tệp văn bản thuần **`.bbcode`** riêng lẻ đặt tại `res://content/locales/<lang>/lore/` (ví dụ: `items/sword_origin.bbcode`). Người viết tự do xuống dòng và dùng thẻ định dạng của Godot (`[color=#FFD700]`, `[i]`, `[b]`).
* **Cơ chế On-Demand Zero-RAM:** Tuyệt đối không nạp trước các tệp `.bbcode` vào RAM lúc mở game. Chỉ khi người chơi bấm mở bảng xem chi tiết vật phẩm, `LocaleSubsystem.load_lore_document(lore_id)` mới đọc đúng tệp vài KB đó hiển thị lên `RichTextLabel`, và giải phóng khỏi bộ nhớ ngay khi đóng bảng.
