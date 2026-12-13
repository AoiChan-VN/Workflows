# Engine 15: Automated QA, Headless Compilation Gate & Mobile Profiling

**Document ID:** `ENG-15`  
**Module Path:** `res://tests/`  
**Dependencies:** `STD-01`, `ENG-07`, `ENG-08`, `ENG-09`, `GDD-01`

---

## 1. Cổng Kiểm Định Tự Động Trước Khi Merge Code (CI Verification Gate)

Mọi thay đổi mã nguồn `.gd` hoặc dữ liệu `.json` phải vượt qua 4 bước kiểm tra tự động sau ở chế độ headless:

1. **Kiểm tra Biên Dịch GDScript 2.0 (0 Errors / 0 Warnings):**
   ```bash
   godot --headless --path . --quit --check-only
   ```
2. **Kiểm định Toàn Vẹn Dữ Liệu (`CatalogValidator`):**
   * Xác minh 100% `apply_status_id`, `vfx_id`, `sfx_id`, `species` tồn tại và không có vòng lặp `next_combo_id`.
3. **Bộ Unit Test Bảo Mật & Lưu Trữ (`tests/test_security_and_storage.gd`):**
   * **Test 1 (Encrypt-then-MAC Roundtrip):** Mã hóa `PackedByteArray` qua `SecuritySubsystem.encrypt_and_sign()`, giải mã và kiểm tra khớp bit 100%.
   * **Test 2 (Tamper Rejection):** Đảo 1 bit bất kỳ trong phần ciphertext hoặc header của blob `SecureEnvelope` -> bắt buộc trả về mảng rỗng và phát `security_tamper_detected`.
   * **Test 3 (WAL Crash Replay & Backup Fallback):** Ghi 10 bản ghi vào `WalStorage`, mô phỏng hỏng file `.sst.enc` chính -> xác nhận `WalStorage.open()` khôi phục thành công từ `*_backup.sst.enc` + replay toàn bộ 10 bản ghi WAL.
   * **Test 4 (Concurrent Compaction Shutdown):** Gọi `compact_to_sstable_async()` ngay trước `close()` -> xác nhận `WorkerThreadPool.wait_for_task_completion()` hoàn tất không lỗi.
4. **Bộ Kiểm Tra Không Rò Rỉ Pool & Culling (`tests/test_culling_and_pools.gd`):**
   * Acquire và Release 25 `CombatActor` liên tục qua `ActorPool` -> xác nhận `_buckets` trong `SpatialCullingSubsystem` trở về `0` phần tử sau khi thu hồi và chuyển vùng.

---

## 2. Danh Mục Kiểm Tra Thực Tế Trên Thiết Bị Thật (Android 3GB–4GB RAM & iOS)

| Hạng Mục Kiểm Tra | Tiêu Chuẩn Đạt |
| :--- | :--- |
| **Thời gian Boot (`BootView`)** | `< 4.0s` trên máy tầm trung (kể cả timeout CDN Offline `< 5ms`) |
| **RAM Cao Điểm Khi Giao Tranh** | `<= 320 MB` tổng RSS (`MemorySubsystem.get_static_memory_mb()` ổn định) |
| **Draw Calls Trên Màn Hình Đông Quái** | `<= 120` Draw Calls trên `gl_compatibility` |
| **Chuyển Vùng (`WorldState`)** | 0 lỗi, 0 tăng trưởng RAM sau 10 lần chuyển vùng qua lại |
| **Ẩn/Mở Lại App (Pause/Resume)** | Quay lại khung hình cũ tức thì (`0ms`), âm thanh khớp Bus Config |
| **Thoát An Toàn (`ShutdownView`)** | Ghi toàn bộ SSTable mã hóa trong `< 1.0s`, mở lại đúng tiến trình |
