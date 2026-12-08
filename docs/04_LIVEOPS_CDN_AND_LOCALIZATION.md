# 04. LIVE-OPS CDN HOT-UPDATE & LOCALIZATION PIPELINE
**DOCUMENT ID:** `DOC-04` | **MODULE PATHS:** `res://source/engine/live_ops/`, `source/gameplay/data/` | **DEPENDENCIES:** `DOC-01`, `DOC-02`

> **MỤC TIÊU KIẾN TRÚC:** Xây dựng hạ tầng cập nhật nóng (Hot-Update) và cổng thông tin Web tĩnh bằng **Cloudflare Pages + GitHub Pages** với chi phí bằng 0, đảm bảo nguyên tắc **Fail-Safe (không bao giờ treo/dừng game khi mất mạng hoặc thiếu gói vá)**, **Zero-Coupling (thay đổi URL/Storage chỉ cần sửa 1 file JSON)**, **Chống phình dung lượng (luôn giữ duy nhất 1 file `.pck`)**, đồng thời chuẩn hóa quy trình dữ liệu từ Excel sang JSON và hệ thống đa ngôn ngữ 2 tầng (`.po` + `.bbcode`).

---

## 1. HẠ TẦNG WEB TĨNH & HOT-UPDATE (`res://source/engine/live_ops/`)

### 1.1. Tách Biệt Cấu Hình Tuyệt Đối (`res://content/schemas/live_ops_config.json`)
Toàn bộ công tắc điều khiển và đường dẫn mạng của trò chơi được cô lập hoàn toàn vào một tệp JSON duy nhất. Khi nhà phát triển muốn tắt tính năng cập nhật nóng, đổi tên miền Cloudflare Pages, chuyển sang GitHub Pages, hoặc đổi nơi lưu trữ gói `.pck` (Cloudflare R2, AWS S3, GitHub Releases...), **chỉ cần chỉnh sửa tệp JSON này**, tuyệt đối không đụng chạm bất kỳ dòng code nào:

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
Tệp này được đặt trên GitHub Repository và tự động deploy lên Cloudflare Pages / GitHub Pages:

```json
{
  "has_active_patch": true,
  "patch_version": 1,
  "patch_url": "https://pages.dev",
  "patch_sha256": "8f434346648f6b96df89dda901c5176b10a6d83961dd3c1ac88b59b2dc327aa4",
  "patch_size_bytes": 3845120
}
```

### 1.3. Quy Trình `PatchDownloader` (`source/engine/live_ops/patch_downloader.gd`)
1. **Kiểm Tra Công Tắc Dev (`hot_update_enabled`):**
   * Nếu `hot_update_enabled == false` hoặc cả 2 URL manifest đều rỗng: Bỏ qua hoàn toàn bước kết nối mạng, chỉ kiểm tra và mount gói `user://patches/active_patch.pck` (nếu đã có từ trước và hợp lệ), sau đó chuyển thẳng sang bước nạp RAM tiếp theo.
2. **Bảo Mật Chống Sửa File Cục Bộ (Tamper Detection):**
   * Trước khi mount `user://patches/active_patch.pck`, tính lại mã băm **SHA-256** bằng `HashingContext` và đối chiếu với `user://patches/manifest.json`.
   * Nếu người chơi dùng công cụ ngoài tự ý chỉnh sửa dù chỉ 1 byte trong file `.pck`, mã SHA-256 sẽ sai lệch -> Hệ thống lập tức xóa file bị sửa đó và từ chối mount.
3. **Cơ Chế Fail-Safe (Không Bao Giờ Dừng Hoặc Treo Ứng Dụng):**
   * Gửi `HTTPRequest` tới `primary_manifest_url` với giới hạn `request_timeout_sec` (4 giây). Nếu lỗi hoặc quá giờ -> Tự động thử `fallback_manifest_url`.
   * **Xử lý mọi ngoại lệ:** Nếu thiết bị bật chế độ máy bay (Offline), lỗi HTTP (`404`, `500`, `503`), lỗi phân tích JSON, `has_active_patch == false`, `patch_url == ""`, hoặc file `.pck` trên server bị thiếu -> **TUYỆT ĐỐI KHÔNG chặn màn hình hay báo lỗi dừng game**. Hệ thống ghi log nhẹ và tiếp tục khởi động bằng dữ liệu gốc/cũ hiện có.
4. **Cơ Chế Rolling Single File (Chống Phình Dung Lượng Bộ Nhớ):**
   * Trên CDN luôn đóng gói **1 bản vá tích lũy mới nhất (Cumulative Patch)** chứa toàn bộ cập nhật tính từ bản cài đặt gốc.
   * Khi tải bản mới về tệp tạm `user://patches/download.tmp`: Xác thực SHA-256 khớp 100% -> Xóa sạch tệp `active_patch.pck` cũ -> Đổi tên `download.tmp` thành `active_patch.pck` -> Cập nhật `manifest.json` -> Gọi `ProjectSettings.load_resource_pack("user://patches/active_patch.pck", true)`.
   * Thư mục `user://patches/` trên điện thoại người chơi **luôn chỉ tồn tại duy nhất 1 tệp `.pck`**, dung lượng không bao giờ phình to theo thời gian.

### 1.4. Cầu Nối Web Tĩnh (`source/engine/live_ops/portal_bridge.gd`)
* Cung cấp các hàm mở trình duyệt mặc định của thiết bị (`OS.shell_open(url)`) trỏ tới `portal_home_url`, `portal_wiki_url`, `portal_guide_url` từ `live_ops_config.json` để người chơi đọc hướng dẫn tân thủ, tra cứu chỉ số trang bị, kỹ năng mà không chiếm dung lượng bộ cài game.

---

## 2. QUY TRÌNH DỮ LIỆU EXCEL -> JSON (`res://content/schemas/`)

1. **Tách Biệt Công Cụ Thiết Kế & Dữ Liệu Runtime:**
   * **PDF:** Chỉ dùng làm tài liệu thiết kế nội bộ (GDD, Wireframe UI/UX) cho đội ngũ phát triển đọc. Cấm đưa file `.pdf` vào gói cài đặt `res://`.
   * **Excel (`.xlsx`) / Google Sheets:** Dùng để Game Designer nhập thông số cân bằng (chỉ số vũ khí, tỷ lệ rơi đồ, máu quái, sát thương kỹ năng).
   * **Build Pipeline Export:** Dữ liệu từ Excel được xuất ra định dạng **JSON chuẩn hóa** đặt trong `res://content/schemas/` (`items.json`, `skills.json`, `actors.json`, `quality_tiers.json`).
2. **Nạp O(1) Lúc Khởi Động (`DataRegistry`):**
   * Tại màn hình Boot, `DataRegistry` đọc toàn bộ tệp JSON một lần duy nhất, chuyển đổi khóa ID sang kiểu `StringName` (`&"sword_01"`) và lưu trên RAM để đạt tốc độ truy xuất tức thì `O(1)`.

---

## 3. HỆ THỐNG ĐA NGÔN NGỮ 2 TẦNG CHUẨN STUDIO (`res://content/locales/`)

Để khắc phục triệt để sự bất tiện của file CSV chung dòng và tránh nhồi nhét văn bản dài vào JSON, hệ thống bản địa hóa được chia thành **2 tầng tách biệt**:

### 3.1. Tầng 1: Chuỗi Ngắn Dùng Chuẩn GNU Gettext (`.po`)
* **Phạm vi:** Nhãn nút bấm UI/HUD, thông báo hệ thống, tên ngắn gọn của vật phẩm, kỹ năng, quái vật.
* **Định dạng:** Tệp văn bản thuần **`.po`** đặt tại `res://content/locales/<lang>/strings/` (`ui_hud.po`, `catalog.po`). Biên tập viên có thể mở bằng Notepad hoặc chỉnh sửa trực tiếp ngay trên giao diện Web của GitHub mà không cần cài phần mềm riêng:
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
* **Tối ưu RAM:** Lúc khởi động, `LocaleService` chỉ gọi `TranslationServer.add_translation()` cho đúng ngôn ngữ người chơi đang chọn (`vi` hoặc `en`), không nạp các ngôn ngữ khác vào bộ nhớ.

### 3.2. Tầng 2: Văn Bản Dài Dùng Tài Liệu Độc Lập (`.bbcode`)
* **Phạm vi:** Cốt truyện vật phẩm (Item Lore), truyền thuyết thế giới, nội dung thư từ, mô tả nhiệm vụ dài nhiều đoạn.
* **Định dạng:** Mỗi bài viết là một tệp văn bản thuần **`.bbcode`** riêng lẻ đặt tại `res://content/locales/<lang>/lore/` (ví dụ: `items/sword_origin.bbcode`). Người viết tự do xuống dòng và dùng thẻ định dạng của Godot (`[color=#FFD700]`, `[i]`, `[b]`).
* **Cơ chế On-Demand Zero-RAM:** Tuyệt đối không nạp trước các tệp `.bbcode` vào RAM lúc mở game. Chỉ khi người chơi bấm mở bảng xem chi tiết vật phẩm, `LocaleService.load_lore_document(lore_id)` mới đọc đúng tệp vài KB đó hiển thị lên `RichTextLabel`, và giải phóng khỏi bộ nhớ ngay khi đóng bảng.
