# 03. MEMORY POOLS & LOCAL PERSISTENCE (BỂ ĐỐI TƯỢNG CHUYÊN BIỆT & LƯU TRỮ CHUẨN LEVELDB)
**DOCUMENT ID:** `DOC-03` | **MODULE PATHS:** `res://source/engine/storage/`, `rendering/`, `gameplay/combat/` | **DEPENDENCIES:** `DOC-01`, `DOC-02`

> **MỤC TIÊU KIẾN TRÚC:** Thiết lập hệ thống quản lý bộ nhớ tĩnh theo chuẩn AAA bằng cách tách biệt hoàn toàn 4 bể đối tượng chuyên biệt (Segregated Typed Pools) để giữ ổn định 60 FPS trên phần cứng Mobile, đồng thời xây dựng bộ máy lưu trữ dữ liệu cục bộ mô phỏng kiến trúc **LevelDB (LSM-Tree: MemTable + WAL CRC32 + ZSTD SSTable)** giúp chống hỏng file save tuyệt đối và không tốn bất kỳ chi phí thuê VPS/MySQL nào.

---

## 1. PHÂN LOẠI 4 BỂ ĐỐI TƯỢNG CHUYÊN BIỆT (SEGREGATED TYPED POOLS)

Trong phát triển game AAA trên di động, việc dùng chung một mảng `Array[Node3D]` cho mọi loại đối tượng là sai lầm nghiêm trọng vì gây phân mảnh CPU Cache, ép kiểu liên tục và không thể kiểm soát ngân sách phần cứng. Hệ thống bắt buộc tách làm **4 bể độc lập**:

### 1.1. `ActorPool` (`res://source/gameplay/combat/actor_pool.gd`)
* **Phạm vi quản lý:** Chỉ quản lý thực thể gameplay động gồm Quái vật (`CombatActor`) và Vật phẩm rơi (`LootDrop`).
* **Ngân sách cấp phát lúc Boot:**
  * `MAX_ENEMIES: int = 25`
  * `MAX_LOOT_DROPS: int = 35`
* **Cơ chế vận hành:**
  * Khi cấp phát lúc Boot: Khởi tạo Node, thêm vào SceneTree, tắt va chạm vật lý (`CollisionShape3D.disabled = true`), đặt `visible = false`, `process_mode = PROCESS_MODE_DISABLED`.
  * Khi lấy ra dùng (`acquire_enemy(archetype_id, world_pos)`): Tìm Node đang rảnh (`not actor.visible`), nạp chỉ số từ `DataRegistry`, bật va chạm, đặt vị trí, kích hoạt AI và đặt `visible = true`.
  * Khi thu hồi (`release_actor(actor)`): Xóa sạch trạng thái hiệu ứng (Buff/Debuff), tắt va chạm, đặt `visible = false` và trả về bể. Tuyệt đối không gọi `queue_free()`.

### 1.2. `VFXPool` (`res://source/engine/rendering/vfx_pool.gd`)
* **Phạm vi quản lý:** Chỉ quản lý các hiệu ứng hình ảnh ngắn hạn (`GPUParticles3D`, vệt chém vũ khí, vòng sóng va chạm).
* **Ngân sách cấp phát lúc Boot:** `MAX_VFX_INSTANCES: int = 40`.
* **Chính sách tái chế Ring-Buffer (Chống sập FPS khi giao tranh hỗn loạn):**
  * Sử dụng con trỏ vòng `_ring_cursor: int = 0` (`_ring_cursor = (_ring_cursor + 1) % MAX_VFX_INSTANCES`).
  * Nếu người chơi tung kỹ năng diện rộng khiến toàn bộ 40 VFX đều đang hoạt động cùng lúc, bể sẽ **tự động ngắt và tái sử dụng hiệu ứng cũ nhất** thay vì tạo thêm Draw Call vượt ngưỡng chịu đựng của GPU điện thoại.

### 1.3. `AudioPool` (`res://source/engine/core/audio_pool.gd`)
* **Phạm vi quản lý:** Chỉ quản lý các kênh phát âm thanh không gian 3D (`AudioStreamPlayer3D`) cho tiếng chém, tiếng bước chân, tiếng quái gầm.
* **Ngân sách cấp phát lúc Boot:** `MAX_AUDIO_CHANNELS: int = 20`.
* **Cơ chế vận hành:** Áp dụng chính sách **Priority Stealing** — âm thanh chiến đấu của Player luôn được ưu tiên; nếu 20 kênh đều đang phát, chỉ ghi đè lên kênh âm thanh ở khoảng cách xa Player nhất.

### 1.4. `FloatingUIPool` (`res://source/gameplay/interface/floating_ui_pool.gd`)
* **Phạm vi quản lý:** Chỉ quản lý các nhãn 2D (`Label`) hiển thị số sát thương, hồi máu và chữ "Chí mạng" bay lên trên màn hình HUD.
* **Ngân sách cấp phát lúc Boot:** `MAX_DAMAGE_LABELS: int = 35`.
* **Cơ chế vận hành:** Dùng con trỏ vòng Ring-Buffer, tính toán tọa độ chiếu từ không gian 3D sang màn hình 2D thông qua `Camera3D.unproject_position()`, tự động ẩn sau `0.75s`.

---

## 2. KIẾN TRÚC LƯU TRỮ CỤC BỘ CHUẨN LEVELDB (`res://source/engine/storage/`)

Để đạt tốc độ ghi siêu nhanh không gây khựng khung hình (0 frame-drop) và chống mất dữ liệu kể cả khi điện thoại hết pin sập nguồn đột ngột, hệ thống lưu trữ được thiết kế theo mô hình **LSM-Tree / LevelDB** gồm 2 lớp:

### 2.1. `BinaryWalStorage` (`res://source/engine/storage/binary_wal_storage.gd`)
1. **MemTable (Bộ nhớ đệm tốc độ cao trên RAM):**
   * Lưu toàn bộ dữ liệu dạng cặp khóa-giá trị `_memtable: Dictionary[String, Variant]`. Mọi thao tác đọc (`get_value`) diễn ra trên RAM với độ phức tạp `O(1)`.
2. **Write-Ahead Log (`active.wal` — Nhật ký ghi nối tiếp chống mất dữ liệu):**
   * Khi có sự kiện quan trọng phát sinh (nhặt trang bị hiếm, tiêu tiền, lên cấp, hoàn thành nhiệm vụ), hệ thống gọi `put(key, value, true)`.
   * Dữ liệu được tuần tự hóa bằng `var_to_bytes()`, tính mã kiểm tra toàn vẹn **Checksum 32-bit** bằng `HashingContext` (`HASH_SHA256`), và ghi nối tiếp (append) vào cuối tệp `active.wal` theo cấu trúc nhị phân:
     * `MAGIC_HEADER` (4 bytes: `0x47444C44`)
     * `PAYLOAD_SIZE` (4 bytes)
     * `CHECKSUM` (4 bytes)
     * `PAYLOAD_BYTES` (`N` bytes)
   * Vì chỉ ghi nối tiếp một đoạn vài chục byte xuống cuối file, thời gian thực thi mất **dưới 0.15 mili-giây**, hoàn toàn không ảnh hưởng đến vòng lặp 60Hz.
3. **Compacted SSTable (`*.sst` — Nén ZSTD & Ghi Nguyên Tử Atomic Rename):**
   * Khi người chơi tạm ẩn app (`PlatformLifecycle` Suspend), chuyển khu vực, hoặc nhấn Thoát Game, hệ thống gọi `compact_to_sstable()`:
     * Nén toàn bộ `_memtable` bằng thuật toán **`FileAccess.COMPRESSION_ZSTD`** (giảm 70–85% dung lượng đĩa).
     * Sao lưu bản lưu cũ thành công liền trước sang `backup_prev.sst`.
     * Ghi dữ liệu nén mới ra tệp tạm `*.sst.tmp`, gọi `.flush()` ép hệ điều hành đẩy dữ liệu từ bộ đệm xuống chip nhớ Flash, sau đó đóng tệp.
     * Gọi `DirAccess.rename_absolute()` đổi tên tệp `.tmp` đè lên tệp chính (thao tác nguyên tử cấp hệ điều hành: nếu sập nguồn giữa chừng, tệp chính cũ vẫn nguyên vẹn 100%).
     * Làm sạch tệp `active.wal`.
4. **Cơ Chế Phục Hồi Tự Động Khi Khởi Động (`open()`):**
   * Đọc tệp `*.sst` chính; nếu phát hiện sai Checksum, tự động lùi về nạp `backup_prev.sst`.
   * Đọc tuần tự từng bản ghi trong `active.wal` và cập nhật đè lên `_memtable` để khôi phục toàn bộ tiến trình cho đến mili-giây cuối cùng. Nếu bản ghi cuối cùng của `active.wal` bị cắt cụt do sập nguồn, hệ thống tự động loại bỏ bản ghi dở dang đó mà không làm lỗi toàn bộ file save.

### 2.2. `SaveRepository` (`res://source/engine/storage/save_repository.gd`)
* Quản lý 2 phân vùng lưu trữ độc lập cho mỗi Slot chơi (`user://saves/slot_0/`) để tối ưu tốc độ nén:
  * **Phân vùng 1 (`profile.sst`):** Chỉ số nhân vật, cấp độ, kinh nghiệm, trang bị đang mặc, túi đồ, danh sách kỹ năng đã mở khóa.
  * **Phân vùng 2 (`world_delta.sst`):** Các thay đổi vĩnh viễn của thế giới (tọa độ rương báu đã mở, các Boss khu vực đã bị tiêu diệt, trạng thái nhiệm vụ). Không lưu trạng thái của quái thường (vì quái thường tự hồi sinh theo quy luật thế giới).

---

## 3. QUY HOẠCH CẤU TRÚC THƯ MỤC `user://` (BỘ NHỚ THIẾT BỊ)

Mọi tệp tin tạo ra trên thiết bị của người chơi phải nằm gọn trong 5 thư mục chuyên biệt dưới đây, cấm tuyệt đối việc lưu file rác ở thư mục gốc `user://`:

```text
user://
├── saves/                                       [Tiến trình người chơi - Bảo vệ 3 lớp SST + Backup + WAL]
│   ├── meta.bin                                 (Thông tin tóm tắt các slot để hiện ở màn hình chọn nhân vật)
│   └── slot_0/
│       ├── profile.sst                          (Dữ liệu nhân vật & túi đồ nén ZSTD)
│       ├── profile_backup.sst                   (Bản dự phòng an toàn của nhân vật)
│       ├── world_delta.sst                      (Biến động thế giới nén ZSTD)
│       ├── world_delta_backup.sst               (Bản dự phòng an toàn của thế giới)
│       └── active.wal                           (Nhật ký ghi nối tiếp thời gian thực + Checksum)
│
├── patches/                                     [Cập nhật nóng từ CDN - Rolling Single File]
│   ├── manifest.json                            (Lưu patch_version hiện tại & mã SHA-256 chuẩn)
│   └── active_patch.pck                         (Duy nhất 1 gói vá tích lũy đã mã hóa AES-256)
│
├── config/                                      [Cấu hình người dùng]
│   └── preferences.cfg                          (Đồ họa, Bán kính Culling 2-8, Render Scale, Âm thanh)
│
├── cache/                                       [Bộ nhớ đệm tạm - An toàn để xóa khi dọn rác]
│   └── web_banners/                             (Hình ảnh sự kiện tải từ trang Web tĩnh)
│
└── logs/                                        [Nhật ký vận hành]
    └── session_latest.log                       (Ghi nhận cảnh báo/lỗi runtime để chẩn đoán)
```
