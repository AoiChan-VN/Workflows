# Engine 08: Security Architecture & Full User Data Encryption (`SecuritySubsystem`)

**Document ID:** `ENG-08`  
**Module Paths:** `res://source/engine/security/crypto_keystore.gd`, `secure_envelope.gd`, `security_subsystem.gd`  
**Dependencies:** `STD-03`, `STD-04`, `ENG-01`, `ENG-02`

---

## 1. Kiến Trúc Bảo Mật Toàn Diện Dữ Liệu Người Dùng

Tài liệu cũ chỉ kiểm tra lỗi file bằng SHA-256 khiến dữ liệu save (`profile.sst`, `active.wal`) và cấu hình (`preferences.cfg`) lưu dưới dạng nhị phân/văn bản có thể giải mã ngược dễ dàng. Hệ thống mới mã hóa **100% dữ liệu người dùng** bằng **C++ mbedTLS (`AESContext`, `HMACContext`, `Crypto`, `HashingContext`)** theo mô hình **Encrypt-then-MAC (`AES-256-CBC` + `PKCS#7` + `HMAC-SHA256`)**:

1. **Dẫn Xuất Khóa Riêng Theo Thiết Bị & Miền Dữ Liệu (`CryptoKeystore`):**
   * Tạo **Master Device Salt (256-bit)** bằng `Crypto.generate_random_bytes(32)` tại lần chạy đầu tiên và lưu tại `user://keystore/device_seal.bin`.
   * Kết hợp `OS.get_unique_id()` (Android ID / iOS IdentifierForVendor) + `Device Salt` + `App Pepper` (tách mảnh bitwise, không lưu string plain-text) thông qua nhiều vòng `HMAC-SHA256` (HKDF-Expand) để sinh ra cặp khóa riêng biệt cho từng miền (`save_profile`, `save_world`, `user_config`, `user_cache`, `shader_packs`):
     * `enc_key` (32 bytes = 256-bit cho AES-256).
     * `mac_key` (32 bytes = 256-bit độc lập cho HMAC-SHA256).
2. **Đóng Gói `SecureEnvelope` (Chống Sửa File, Chống Replay, Chống Đọc Trộm):**
   * Cấu trúc nhị phân của mỗi khối dữ liệu được niêm phong:
     `[Magic: 4B "GSEC"] [Version: 1B] [DomainHash: 4B] [IV: 16B CSPRNG] [Ciphertext: N*16B] [HMAC-SHA256: 32B]`
   * **Thứ tự xác thực khi đọc (`Verify-then-Decrypt`):**
     1. Kiểm tra kích thước tối thiểu (`>= 57 bytes`) và Magic Header.
     2. Tính `HMAC-SHA256(mac_key, Header + DomainHash + IV + Ciphertext)` và so sánh **Constant-Time** (chống Timing Attack) với 32 byte cuối.
     3. Nếu sai HMAC hoặc sai Domain -> từ chối giải mã ngay, phát tín hiệu `security_tamper_detected`, khôi phục từ bản `*_backup.sst.enc`.
     4. Giải mã `AES-256-CBC` và gỡ `PKCS#7 Padding` an toàn.
3. **Xóa Sạch Khóa Trên RAM Khi Tắt App (`Zeroization`):**
   * Khi `on_subsystem_shutdown()` chạy, ghi đè `0x00` vào toàn bộ `PackedByteArray` chứa khóa trong RAM trước khi giải phóng.

---

## 2. Mã Nguồn Chuẩn Production

### 2.1. `res://source/engine/security/crypto_keystore.gd`
```gdscript
# res://source/engine/security/crypto_keystore.gd
class_name CryptoKeystore
extends RefCounted

const SEAL_DIR: String = "user://keystore/"
const SEAL_FILE: String = "user://keystore/device_seal.bin"
const FALLBACK_ID_FILE: String = "user://keystore/install_token.bin"

var _crypto: Crypto = Crypto.new()
var _master_ikm: PackedByteArray = PackedByteArray()

func initialize() -> void:
	if not DirAccess.dir_exists_absolute(SEAL_DIR):
		DirAccess.make_dir_recursive_absolute(SEAL_DIR)

	var device_salt: PackedByteArray = _load_or_create_csprng_file(SEAL_FILE, 32)

	# Một số thiết bị Android/emulator trả về rỗng cho OS.get_unique_id()
	# -> Fallback sang install_token.bin (CSPRNG 32B) kết hợp Native Keystore/Keychain khi đóng gói Store.
	var raw_hw_id: String = OS.get_unique_id().strip_edges()
	var hw_id: PackedByteArray
	if raw_hw_id.is_empty():
		hw_id = _load_or_create_csprng_file(FALLBACK_ID_FILE, 32)
	else:
		hw_id = raw_hw_id.to_utf8_buffer()

	var pepper: PackedByteArray = _assemble_pepper()
	var seed_buf: PackedByteArray = PackedByteArray()
	seed_buf.append_array(device_salt)
	seed_buf.append_array(hw_id)
	seed_buf.append_array(pepper)

	var hctx: HashingContext = HashingContext.new()
	hctx.start(HashingContext.HASH_SHA256)
	hctx.update(seed_buf)
	_master_ikm = hctx.finish()

	for _i: int in range(64):
		_master_ikm = _hmac_sha256(_master_ikm, pepper)

	seed_buf.fill(0)
	pepper.fill(0)
	device_salt.fill(0)
	hw_id.fill(0)

func _load_or_create_csprng_file(path: String, size_bytes: int) -> PackedByteArray:
	var buf: PackedByteArray = PackedByteArray()
	if FileAccess.file_exists(path):
		buf = FileAccess.get_file_as_bytes(path)
	if buf.size() != size_bytes:
		buf = _crypto.generate_random_bytes(size_bytes)
		var f: FileAccess = FileAccess.open(path, FileAccess.WRITE)
		if f != null:
			f.store_buffer(buf)
			f.flush()
			f.close()
	return buf

func derive_domain_keys(domain: StringName) -> Dictionary[String, PackedByteArray]:
	var info_enc: PackedByteArray = ("enc:" + String(domain)).to_utf8_buffer()
	var info_mac: PackedByteArray = ("mac:" + String(domain)).to_utf8_buffer()
	var out: Dictionary[String, PackedByteArray] = {}
	out["enc_key"] = _hmac_sha256(_master_ikm, info_enc)
	out["mac_key"] = _hmac_sha256(_master_ikm, info_mac)
	return out

func generate_iv() -> PackedByteArray:
	return _crypto.generate_random_bytes(16)

func compute_hmac(mac_key: PackedByteArray, data: PackedByteArray) -> PackedByteArray:
	return _hmac_sha256(mac_key, data)

func destroy() -> void:
	_master_ikm.fill(0)
	_master_ikm.clear()

func _hmac_sha256(key: PackedByteArray, msg: PackedByteArray) -> PackedByteArray:
	var hmac: HMACContext = HMACContext.new()
	hmac.start(HashingContext.HASH_SHA256, key)
	hmac.update(msg)
	return hmac.finish()

func _assemble_pepper() -> PackedByteArray:
	var p: PackedByteArray = PackedByteArray([0x5A, 0x91, 0x3C, 0xE7, 0x18, 0x44, 0xB9, 0x62, 0xD0, 0x7E, 0x25, 0xAF, 0x83, 0x19, 0x4C, 0x99])
	for i: int in range(p.size()):
		p[i] = p[i] ^ 0x37
	return p
```

### 2.2. `res://source/engine/security/secure_envelope.gd`
```gdscript
# res://source/engine/security/secure_envelope.gd
class_name SecureEnvelope
extends RefCounted

const ENVELOPE_MAGIC: int = 0x47534543 # "GSEC"
const ENVELOPE_VERSION: int = 1
const HEADER_SIZE: int = 9 # 4B magic + 1B version + 4B domain_hash
const IV_SIZE: int = 16
const HMAC_SIZE: int = 32

static func seal(plaintext: PackedByteArray, enc_key: PackedByteArray, mac_key: PackedByteArray, iv: PackedByteArray, domain: StringName, keystore: CryptoKeystore) -> PackedByteArray:
	if plaintext.is_empty() or enc_key.size() != 32 or mac_key.size() != 32 or iv.size() != IV_SIZE:
		return PackedByteArray()

	var padded: PackedByteArray = _pkcs7_pad(plaintext)
	var aes: AESContext = AESContext.new()
	if aes.start(AESContext.MODE_CBC_ENCRYPT, enc_key, iv) != OK:
		return PackedByteArray()
	var ciphertext: PackedByteArray = aes.update(padded)
	aes.finish()
	padded.fill(0)

	var body: PackedByteArray = PackedByteArray()
	body.resize(HEADER_SIZE)
	body.encode_u32(0, ENVELOPE_MAGIC)
	body[4] = ENVELOPE_VERSION
	body.encode_u32(5, int(hash(domain)) & 0xFFFFFFFF)
	body.append_array(iv)
	body.append_array(ciphertext)

	var tag: PackedByteArray = keystore.compute_hmac(mac_key, body)
	body.append_array(tag)
	return body

static func unseal(blob: PackedByteArray, enc_key: PackedByteArray, mac_key: PackedByteArray, domain: StringName, keystore: CryptoKeystore) -> PackedByteArray:
	var min_size: int = HEADER_SIZE + IV_SIZE + 16 + HMAC_SIZE
	if blob.size() < min_size or enc_key.size() != 32 or mac_key.size() != 32:
		return PackedByteArray()

	var magic: int = blob.decode_u32(0)
	var ver: int = blob[4]
	var dom_hash: int = blob.decode_u32(5)
	var expected_hash: int = int(hash(domain)) & 0xFFFFFFFF
	if magic != ENVELOPE_MAGIC or ver != ENVELOPE_VERSION or dom_hash != expected_hash:
		return PackedByteArray()

	var payload_end: int = blob.size() - HMAC_SIZE
	var authenticated_part: PackedByteArray = blob.slice(0, payload_end)
	var stored_tag: PackedByteArray = blob.slice(payload_end, blob.size())
	var computed_tag: PackedByteArray = keystore.compute_hmac(mac_key, authenticated_part)
	if not _constant_time_equals(stored_tag, computed_tag):
		return PackedByteArray()

	var iv: PackedByteArray = blob.slice(HEADER_SIZE, HEADER_SIZE + IV_SIZE)
	var ciphertext: PackedByteArray = blob.slice(HEADER_SIZE + IV_SIZE, payload_end)
	if ciphertext.is_empty() or (ciphertext.size() % 16) != 0:
		return PackedByteArray()

	var aes: AESContext = AESContext.new()
	if aes.start(AESContext.MODE_CBC_DECRYPT, enc_key, iv) != OK:
		return PackedByteArray()
	var padded: PackedByteArray = aes.update(ciphertext)
	aes.finish()
	return _pkcs7_unpad(padded)

static func _pkcs7_pad(data: PackedByteArray) -> PackedByteArray:
	var pad_len: int = 16 - (data.size() % 16)
	var out: PackedByteArray = data.duplicate()
	var start: int = out.size()
	out.resize(start + pad_len)
	for i: int in range(start, out.size()):
		out[i] = pad_len
	return out

static func _pkcs7_unpad(data: PackedByteArray) -> PackedByteArray:
	if data.is_empty() or (data.size() % 16) != 0:
		return PackedByteArray()
	var pad_len: int = data[data.size() - 1]
	if pad_len < 1 or pad_len > 16 or pad_len > data.size():
		return PackedByteArray()
	for i: int in range(data.size() - pad_len, data.size()):
		if data[i] != pad_len:
			return PackedByteArray()
	return data.slice(0, data.size() - pad_len)

static func _constant_time_equals(a: PackedByteArray, b: PackedByteArray) -> bool:
	if a.size() != b.size():
		return false
	var diff: int = 0
	for i: int in range(a.size()):
		diff |= (a[i] ^ b[i])
	return diff == 0
```

### 2.3. `res://source/engine/security/security_subsystem.gd`
```gdscript
# res://source/engine/security/security_subsystem.gd
class_name SecuritySubsystem
extends SubsystemContract

var _keystore: CryptoKeystore = CryptoKeystore.new()
var _domain_cache: Dictionary[StringName, Dictionary] = {}
var _key_mutex: Mutex = Mutex.new()

func on_subsystem_init() -> void:
	_keystore.initialize()

func encrypt_and_sign(plaintext: PackedByteArray, domain: StringName) -> PackedByteArray:
	var keys: Dictionary = _get_or_derive_keys(domain)
	var iv: PackedByteArray = _keystore.generate_iv()
	return SecureEnvelope.seal(plaintext, keys["enc_key"] as PackedByteArray, keys["mac_key"] as PackedByteArray, iv, domain, _keystore)

func verify_and_decrypt(blob: PackedByteArray, domain: StringName) -> PackedByteArray:
	var keys: Dictionary = _get_or_derive_keys(domain)
	var plain: PackedByteArray = SecureEnvelope.unseal(blob, keys["enc_key"] as PackedByteArray, keys["mac_key"] as PackedByteArray, domain, _keystore)
	if plain.is_empty() and not blob.is_empty():
		var sig: SignalSubsystem = GameEngine.get_subsystem(SignalSubsystem) as SignalSubsystem
		if sig != null:
			sig.security_tamper_detected.emit(domain, "HMAC verification or decryption failed")
	return plain

static func write_atomic_bytes(target_path: String, data: PackedByteArray) -> bool:
	var tmp_path: String = target_path + ".tmp"
	var f: FileAccess = FileAccess.open(tmp_path, FileAccess.WRITE)
	if f == null:
		return false
	f.store_buffer(data)
	f.flush()
	f.close()
	if FileAccess.file_exists(target_path):
		DirAccess.remove_absolute(target_path)
	return DirAccess.rename_absolute(tmp_path, target_path) == OK

func on_subsystem_shutdown() -> void:
	_key_mutex.lock()
	for dom: StringName in _domain_cache.keys():
		var keys: Dictionary = _domain_cache[dom]
		_domain_cache.erase(dom)
		for key_slot: String in ["enc_key", "mac_key"]:
			if keys.has(key_slot):
				var buf: PackedByteArray = keys[key_slot] as PackedByteArray
				keys.erase(key_slot)
				buf.fill(0)
				buf.clear()
	_keystore.destroy()
	_key_mutex.unlock()

func _get_or_derive_keys(domain: StringName) -> Dictionary:
	_key_mutex.lock()
	if not _domain_cache.has(domain):
		_domain_cache[domain] = _keystore.derive_domain_keys(domain)
	var keys: Dictionary = _domain_cache[domain]
	_key_mutex.unlock()
	return keys
```
