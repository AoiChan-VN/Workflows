# 03. LOCAL LEVELDB PERSISTENCE & USER STORAGE ARCHITECTURE
**DOCUMENT ID:** `DOC-03` | **MODULE PATH:** `res://source/engine/storage/` | **DEPENDENCIES:** `DOC-01`, `DOC-02`

> **CHỈ THỊ KỸ THUẬT CHO AI:** Hệ thống lưu trữ dữ liệu người chơi vận hành 100% cục bộ trên thiết bị di động (Zero-VPS / Zero-MySQL Cost), mô phỏng kiến trúc **LSM-Tree / LevelDB** (MemTable trên RAM + Write-Ahead Log ghi nối tiếp kèm mã kiểm tra toàn vẹn + Compacted ZSTD SSTable ghi nguyên tử). Nghiêm cấm lưu tiến trình bằng một tệp JSON khổng lồ duy nhất vì gây sụt khung hình (frame-drop) khi ghi và dễ hỏng toàn bộ file save nếu người chơi tắt ngang ứng dụng.

---

## 1. QUY HOẠCH THƯ MỤC BỘ NHỚ THIẾT BỊ (`user://`)

Mọi tệp tin sinh ra trên bộ nhớ nội bộ của Android/iOS phải được phân loại vào đúng 5 thư mục chuyên biệt dưới đây. Tuyệt đối cấm ghi tệp rác ra thư mục gốc `user://`:

```text
user://
├── saves/                                       [Dữ liệu tiến trình người chơi - Bảo vệ 3 lớp]
│   ├── slots_index.bin                          (Tóm tắt các Slot: Cấp độ, Vùng hiện tại, Thời gian chơi)
│   └── slot_0/
│       ├── profile.sst                          (Chỉ số nhân vật, trang bị, túi đồ, kỹ năng nén ZSTD)
│       ├── profile_backup.sst                   (Bản sao lưu an toàn của lần nén thành công liền trước)
│       ├── world_delta.sst                      (Biến động thế giới: rương đã mở, Boss đã hạ nén ZSTD)
│       ├── world_delta_backup.sst               (Bản sao lưu an toàn của thế giới)
│       └── active.wal                           (Nhật ký ghi nối tiếp thời gian thực + Checksum 32-bit)
│
├── patches/                                     [Cập nhật nóng từ CDN - Rolling Single File]
│   ├── manifest.json                            (Lưu patch_version hiện tại & mã SHA-256 chuẩn)
│   └── active_patch.pck                         (Duy nhất 1 gói vá tích lũy đã mã hóa AES-256)
│
├── config/                                      [Cài đặt cá nhân của người chơi]
│   └── preferences.cfg                          (Đồ họa, Culling Radius, Render Scale, Âm thanh, HUD)
│
├── cache/                                       [Bộ nhớ đệm tạm - An toàn để xóa khi dọn rác]
│   └── web_banners/                             (Hình ảnh sự kiện tải từ trang Web tĩnh)
│
└── logs/                                        [Nhật ký vận hành]
    └── session_latest.log                       (Ghi nhận cảnh báo/lỗi runtime để chẩn đoán)
```

---

## 2. KIẾN TRÚC LÕI `BinaryWalStorage` (`res://source/engine/storage/binary_wal_storage.gd`)

### 2.1. Cấu Trúc 3 Tầng Chống Mất Dữ Liệu
1. **Tầng 1 — `MemTable` (RAM `O(1)`):**
   * Lưu trữ cặp khóa-giá trị `_memtable: Dictionary[String, Variant]`. Mọi thao tác đọc dữ liệu trong lúc chơi diễn ra trực tiếp trên RAM với độ trễ `0ms`.
2. **Tầng 2 — `Write-Ahead Log` (`active.wal` — Ghi nối tiếp `< 0.15ms`):**
   * Ngay khi người chơi nhặt trang bị hiếm, cường hóa vũ khí, tiêu tiền hoặc hoàn thành nhiệm vụ, hệ thống gọi `put(key, value, true)`.
   * Bản ghi được đóng gói nhị phân và ghi nối tiếp (append) vào cuối `active.wal` theo định dạng khung (Frame Format):
     * `MAGIC_HEADER` (`4 bytes`: `0x47444C44`)
     * `PAYLOAD_SIZE` (`4 bytes`: độ dài mảng byte dữ liệu)
     * `CHECKSUM` (`4 bytes`: 32-bit đầu của băm SHA-256 tính qua `HashingContext`)
     * `PAYLOAD_BYTES` (`N bytes`: kết quả của `var_to_bytes({"k": key, "v": value})`)
   * **Lợi ích:** Nếu điện thoại hết pin sập nguồn đột ngột, mọi hành động cho đến mili-giây cuối cùng đều đã nằm an toàn trên chip nhớ Flash.
3. **Tầng 3 — `Compacted SSTable` (`*.sst` — Nén ZSTD & Atomic Rename):**
   * Được kích hoạt tại 3 thời điểm: **(1)** Khi nhận `NOTIFICATION_APPLICATION_PAUSED` (bấm Home/chuyển app), **(2)** Khi chuyển sang Vùng bản đồ mới, và **(3)** Khi nhấn nút Thoát Game (`Graceful Shutdown`).
   * **Quy trình ghi nguyên tử (Atomic Write):**
     1. Nén toàn bộ `_memtable` bằng `FileAccess.COMPRESSION_ZSTD` (giảm 70–85% dung lượng).
     2. Ghi dữ liệu nén ra tệp tạm `*.sst.tmp`, gọi `.flush()` ép ổ cứng ghi vật lý rồi gọi `.close()`.
     3. Đổi tên tệp `.sst` hiện tại thành `*_backup.sst`.
     4. Gọi `DirAccess.rename_absolute()` đổi tên `*.sst.tmp` thành `*.sst`. (Nếu sập nguồn giữa chừng, tệp gốc hoặc tệp backup vẫn nguyên vẹn 100%).
     5. Làm sạch tệp `active.wal`.

### 2.2. Quy Trình Phục Hồi Tự Động Khi Khởi Động (`open()`)
1. Kiểm tra và đọc tệp `*.sst` chính. Nếu tệp bị thiếu hoặc sai Checksum -> Tự động lùi về nạp `*_backup.sst`.
2. Mở `active.wal` và đọc tuần tự từng khung bản ghi. Với mỗi bản ghi khớp `MAGIC_HEADER` và `CHECKSUM`, cập nhật đè vào `_memtable`. Nếu gặp bản ghi cuối cùng bị cắt cụt do tắt ngang app, tự động bỏ qua bản ghi dở dang đó mà giữ nguyên toàn bộ dữ liệu hợp lệ phía trước.

---

## 3. LỚP DỊCH VỤ `SaveSubsystem` (`res://source/engine/storage/save_subsystem.gd`)

* Kế thừa từ `EngineSubsystem` (đăng ký trong `GameEngine`), quản lý 2 thực thể `BinaryWalStorage`:
  * **`_profile_store`:** Lưu trạng thái nhân vật (`level`, `exp`, `stats`, `equipped_items`, `inventory_slots`, `unlocked_skills`, `hud_custom_layout`).
  * **`_world_delta_store`:** Lưu các thay đổi vĩnh viễn của thế giới (`opened_chests`, `defeated_bosses`, `quest_flags`, `last_region_id`, `last_player_pos`).
* Cung cấp giao diện `ISaveable` cho các hệ thống Gameplay đăng ký lắng nghe tín hiệu đồng bộ trước khi nén dữ liệu (`checkpoint_flush()` và `finalize_and_close()`).
