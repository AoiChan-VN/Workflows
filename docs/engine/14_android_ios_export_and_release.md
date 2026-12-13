# Engine 14: Android & iOS Production Export, Signing & Hotfix Packaging

**Document ID:** `ENG-14`  
**Module Path:** `res://export_presets.cfg`  
**Dependencies:** `STD-01`, `STD-06`, `ENG-08`, `ENG-13`

---

## 1. Cấu Hình Export Android (`Google Play .aab` & `.apk`)

* **Kiến trúc CPU:** Chỉ bật `arm64-v8a` (64-bit chuẩn Google Play; tắt `x86`/`x86_64` khi phát hành để giảm 50% dung lượng bộ cài).
* **Renderer & Texture:** `gl_compatibility`, bật `ETC2/ASTC` texture compression (`vram_compression/import_etc2_astc = true`).
* **Gradle Build & SDK:** `use_gradle_build = true`, `min_sdk = 24` (Android 7.0), `target_sdk = 35`.
* **Quyền Android Tối Thiểu (Principle of Least Privilege):**
  * Chỉ giữ `INTERNET` và `ACCESS_NETWORK_STATE` (cho `LiveOpsSubsystem` tải `.pck` từ Cloudflare/GitHub Pages).
  * Cấm xin quyền `READ_EXTERNAL_STORAGE`, `WRITE_EXTERNAL_STORAGE`, `ACCESS_FINE_LOCATION` hay `RECORD_AUDIO` — mọi dữ liệu lưu trữ nằm trong sandbox `user://` riêng tư của ứng dụng.
* **Ký Ứng Dụng (Release Signing):**
  * Tạo keystore bằng `keytool -genkeypair -v -keystore release.jks -keyalg RSA -keysize 2048 -validity 10000`.
  * Không commit `release.jks` hay mật khẩu lên Git; truyền qua biến môi trường CI (`GODOT_ANDROID_KEYSTORE_RELEASE_PATH`, `GODOT_ANDROID_KEYSTORE_RELEASE_USER`, `GODOT_ANDROID_KEYSTORE_RELEASE_PASSWORD`).

---

## 2. Cấu Hình Export iOS (`IPA / Xcode`)

* **Orientation:** Landscape Left + Landscape Right (`orientation = 6`).
* **Info.plist Privacy Keys:** Khai báo `NSMotionUsageDescription` giải thích sử dụng cảm biến con quay hồi chuyển (`Gyroscope`) cho tính năng điều khiển bay 3D.
* **Capabilities:** Không bật iCloud Drive backup trực tiếp cho thư mục `keystore/` (`device_seal.bin`), giữ khóa gắn với thiết bị hiện tại.

---

## 3. Quy Trình Đóng Gói Bản Vá Nóng (`active_patch.pck`)

1. Đặt chỉ những tài nguyên/JSON/script thay đổi vào thư mục staging đúng đường dẫn `res://...`.
2. Đóng gói bằng Godot CLI:
   ```bash
   godot --headless --export-pack "Android" patch_v1.pck
   ```
3. Tính mã SHA-256 trên máy build:
   ```bash
   sha256sum patch_v1.pck
   ```
4. Cập nhật `version.json` trên Cloudflare Pages & GitHub Pages với `patch_version`, `patch_url`, `patch_sha256` và `patch_size_bytes`.
