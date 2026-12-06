================================================================================
MASTER ARCHITECTURE SPECIFICATION — AAA STUDIO & MINECRAFT INTEGRATED CORE
ENGINE: GODOT 4.7.2 STABLE (GDSCRIPT 2.0) | TARGET: MOBILE, PC, DEDICATED SERVER
================================================================================

PHẦN 1: QUY TẮC ĐẶT TÊN & CẤU TRÚC THƯ MỤC CHUẨN STUDIO (DRY & CLEAN)
--------------------------------------------------------------------------------
1. NGUYÊN TẮC ĐẶT TÊN:
   - Thư mục đóng vai trò là Namespace. Tên file 100% snake_case, ngắn gọn,
     tuyệt đối KHÔNG lặp lại tên thư mục cha hay gắn tiền tố/hậu tố thừa.
   - Cấm dùng từ nối "and" trong tên file. Mỗi file chỉ đảm nhiệm 1 trách nhiệm duy nhất.
   - Tên Scene (.tscn) trùng khớp 100% với tên Script (.gd) gắn trên Root Node.

2. CÂY THƯ MỤC CHUẨN (res://):

res://
├── shared/                      [LÕI CHUNG: 100% THUẦN LOGIC & DỮ LIỆU]
│   ├── schema/                  (Custom Resource tĩnh - Định nghĩa cấu trúc dữ liệu)
│   │   ├── realm.gd             (class_name RealmSchema)
│   │   ├── rank.gd              (class_name RankSchema)
│   │   ├── command.gd           (class_name CommandSchema)
│   │   ├── item.gd              (class_name ItemSchema)
│   │   ├── skill.gd             (class_name SkillSchema)
│   │   ├── entity.gd            (class_name EntitySchema)
│   │   └── recipe.gd            (class_name RecipeSchema)
│   ├── model/                   (Trạng thái động trên RAM - RefCounted)
│   │   ├── entity.gd            (class_name EntityModel)
│   │   ├── player.gd            (class_name PlayerModel extends EntityModel)
│   │   ├── inventory.gd         (class_name InventoryModel)
│   │   └── realm.gd             (class_name RealmModel)
│   ├── rule/                    (Hàm tính toán thuần túy - 100% static func)
│   │   ├── permission.gd        (class_name PermissionRule)
│   │   ├── movement.gd          (class_name MovementRule)
│   │   ├── combat.gd            (class_name CombatRule)
│   │   └── realm.gd             (class_name RealmRule)
│   ├── protocol/                (Gói tin chuẩn hóa Client <-> Server)
│   │   ├── intent.gd            (class_name ClientIntent)
│   │   ├── snapshot.gd          (class_name ServerSnapshot)
│   │   └── event.gd             (class_name WorldEvent)
│   └── api/                     (Giao diện chuẩn cho hệ thống Plugins mở rộng)
│       ├── plugin.gd            (class_name GamePlugin)
│       └── context.gd           (class_name PluginContext)
│
├── server/                      [INTEGRATED & DEDICATED SERVER AUTHORITY]
│   ├── engine/
│   │   ├── tick_loop.gd         (class_name ServerTickLoop - Vòng lặp cố định 20 TPS)
│   │   └── realm_host.gd        (class_name RealmHost - Quản lý đa thế giới song song)
│   ├── security/
│   │   └── permission.gd        (class_name ServerPermission - Quản lý Rank & Permission Nodes)
│   ├── console/                 (Hệ thống CLI & Lệnh quản trị tách biệt hoàn toàn UI)
│   │   ├── parser.gd            (class_name CommandParser)
│   │   └── dispatcher.gd        (class_name CommandDispatcher)
│   ├── social/
│   │   └── chat.gd              (class_name ServerChat - Kênh giao tiếp người chơi)
│   ├── gameplay/
│   │   ├── combat.gd            (class_name ServerCombat)
│   │   ├── movement.gd          (class_name ServerMovement)
│   │   ├── ai.gd                (class_name ServerAI)
│   │   └── inventory.gd         (class_name ServerInventory)
│   └── persistence/
│       └── storage.gd           (class_name WorldStorage - Lưu/Đọc .sav nén ZSTD + MD5)
│
├── client/                      [CLIENT PRESENTATION - GỠ BỎ KHI EXPORT SERVER]
│   ├── session/
│   │   └── session.gd           (class_name ClientSession - Đồng bộ Snapshot & Nội suy)
│   ├── stage/                   (Không gian 3D & Camera)
│   │   ├── world.gd             (class_name StageWorld - Nạp/Gỡ môi trường 3D theo Realm)
│   │   └── camera.gd            (class_name StageCamera - Camera góc nhìn thứ 3)
│   ├── actor/                   (Thực thể 3D hiển thị trên màn hình)
│   │   ├── base.gd              (class_name ActorBase - Sockets, NameTag, Thanh máu)
│   │   ├── player.tscn/.gd      (class_name PlayerActor)
│   │   ├── mob.tscn/.gd         (class_name MobActor)
│   │   └── projectile.tscn/.gd  (class_name ProjectileActor)
│   ├── input/
│   │   └── collector.gd         (class_name InputCollector - Touch Mobile & Keyboard/Mouse)
│   ├── console/                 (Bảng điều khiển lệnh Dev/Admin tách biệt khỏi Chat)
│   │   └── overlay.tscn/.gd     (class_name ConsoleOverlay)
│   └── hud/                     (Giao diện chơi game)
│       ├── hud.tscn/.gd         (class_name GameHUD)
│       ├── chat_box.tscn/.gd    (class_name ChatBox)
│       └── screens/             (inventory.tscn/.gd, realm_select.tscn/.gd, menu.tscn/.gd)
│
├── platform/                    [HẠ TẦNG NỀN TẢNG, MẠNG & MỞ RỘNG]
│   ├── boot.gd                  (Autoload PlatformBoot - Khởi động theo Target Export)
│   ├── registry.gd              (Autoload PlatformRegistry - Kho dữ liệu O(1))
│   ├── transport.gd             (Autoload PlatformTransport - LocalPipe <-> ENet)
│   ├── audio.gd                 (Autoload PlatformAudio - Tự tắt khi Headless)
│   ├── content/
│   │   └── pack_mount.gd        (class_name PackMount - Nạp gói .pck từ Launcher)
│   └── extensibility/
│       └── plugin_host.gd       (class_name PluginHost - Nạp & chạy GamePlugin)
│
├── plugins/                     [CÁC PLUGIN MỞ RỘNG CHO SERVER / BẢN ĐẶC BIỆT]
│   └── essentials/              (Plugin chuẩn: /tp, /give, /gamemode, /fly, /realm, /rank)
│
├── entry/                       [3 ĐIỂM KHỞI CHẠY CHO TỪNG BẢN EXPORT]
│   ├── integrated.tscn/.gd      (Mobile & PC: Chạy Server nội bộ + Client)
│   ├── dedicated.tscn/.gd       (Server .exe: Chỉ chạy shared + server + plugins)
│   └── client.tscn/.gd          (Thin Client: Chỉ chạy shared + client kết nối IP)
│
└── data/                        [DỮ LIỆU GỐC & ĐA NGÔN NGỮ]
    ├── tables/                  (realms.json, ranks.json, commands.json, items.json, skills.json, entities.json)
    └── i18n/                    (translations.csv)

PHẦN 2: LUẬT BIÊN DỊCH GODOT 4.7.2 & QUY TẮC ĐỒNG BỘ ĐA AI
--------------------------------------------------------------------------------
1. 100% Static Typing: Mọi biến, tham số và kiểu trả về phải khai báo rõ ràng
   (Array[Type], Dictionary[KeyType, ValueType]). Dùng StringName (&"id").
2. Tách biệt Server/Client tuyệt đối:
   - Code trong shared/, server/ và plugins/ CẤM gọi Input, Camera3D, Control,
     AudioStreamPlayer hay DisplayServer.
   - Tương tác giữa các thực thể trên Server chỉ dùng entity_id: int và Vector3.
3. 5 Chốt chặn lỗi Godot 4.7.2:
   - Ép kiểu float() trước khi chia số nguyên (tránh lỗi INTEGER_DIVISION).
   - Dùng HashingContext (HASH_MD5) + .hex_encode(), cấm gọi .md5_text() trên PackedByteArray.
   - Cấm đặt biến cục bộ trùng tên thuộc tính lớp cha (ready, process, name, position).
   - Kiểm tra absf(dir.dot(Vector3.UP)) > 0.98 trước khi gọi Basis.looking_at().
   - Mobile Renderer: Chỉ dùng Viewport.SCALING_3D_MODE_BILINEAR.
4. Quy tắc xuất file .tscn & đóng gói .zip cho AI:
   - Đặt file đúng đường dẫn res://.
   - Khi sinh text .tscn: Chỉ dùng path="res://...", cấm bịa uid://... giả.
   - Khớp 100% số lượng [ext_resource] với ExtResource("..."). Xuất full code, cấm # TODO.

PHẦN 3: SỔ CÁI HỢP ĐỒNG API (KHÓA CỨNG TÊN BIẾN, HÀM & GÓI TIN)
--------------------------------------------------------------------------------
A. SCHEMA (shared/schema/*.gd - Kế thừa Resource):
1. RealmSchema (shared/schema/realm.gd):
   @export var id: StringName
   @export var display_name_key: StringName
   @export var scene_path: String
   @export var max_height: float
   @export var min_void_height: float
   @export var allow_flight: bool
   @export var allow_pvp: bool
   @export var enabled_plugins: Array[StringName]

2. RankSchema (shared/schema/rank.gd):
   @export var id: StringName
   @export var prefix: String
   @export var name_color_hex: String
   @export var weight: int
   @export var parent_rank_id: StringName
   @export var permissions: Array[StringName]

3. CommandSchema (shared/schema/command.gd):
   @export var id: StringName
   @export var name: StringName
   @export var aliases: Array[StringName]
   @export var permission_node: StringName
   @export var usage_key: StringName
   @export var desc_key: StringName

4. ItemSchema (shared/schema/item.gd):
   @export var id: StringName
   @export var name_key: StringName
   @export var category: StringName (&"weapon", &"armor", &"consumable", &"material")
   @export var max_stack: int
   @export var power_value: float

5. SkillSchema (shared/schema/skill.gd):
   @export var id: StringName
   @export var name_key: StringName
   @export var energy_cost: float
   @export var cooldown_sec: float
   @export var damage_multiplier: float
   @export var range_meters: float
   @export var is_projectile: bool
   @export var projectile_speed: float

6. EntitySchema (shared/schema/entity.gd):
   @export var id: StringName
   @export var name_key: StringName
   @export var is_boss: bool
   @export var max_hp: float
   @export var base_atk: float
   @export var base_def: float
   @export var move_speed: float
   @export var can_fly: bool
   @export var loot_table: Dictionary[StringName, int]
   @export var actor_scene_path: String

B. MODEL (shared/model/*.gd - Kế thừa RefCounted):
1. EntityModel (shared/model/entity.gd):
   - Biến: entity_id: int, entity_type: StringName, schema_id: StringName, realm_id: StringName,
     position: Vector3, rotation_y: float, velocity: Vector3, current_hp: float, max_hp: float,
     is_flying: bool
   - Hàm: serialize() -> Dictionary[StringName, Variant], deserialize(data: Dictionary[StringName, Variant]) -> void

2. PlayerModel (shared/model/player.gd - Kế thừa EntityModel):
• Biến: peer_id: int, uuid: String, display_name: String, rank_id: StringName,
extra_permissions: Array[StringName], game_mode: StringName (&"survival", &"creative", &"spectator"),
current_energy: float, max_energy: float, equipped_weapon_id: StringName,
cooldowns: Dictionary[StringName, float]

3. InventoryModel (shared/model/inventory.gd):
	• Biến: slots: Dictionary[StringName, int]
	• Hàm: add_item(item_id: StringName, count: int) -> void, remove_item(item_id: StringName, count: int) -> bool,
has_item(item_id: StringName, count: int = 1) -> bool, serialize() -> Dictionary[StringName, Variant],
deserialize(data: Dictionary[StringName, Variant]) -> void

4. RealmModel (shared/model/realm.gd):
	• Biến: realm_id: StringName, entities: Dictionary[int, EntityModel]
	• Hàm: next_entity_id() -> int, add_entity(e: EntityModel) -> void, remove_entity(id: int) -> void,
get_entity(id: int) -> EntityModel

C. RULE (shared/rule/*.gd - 100% static func):
1. PermissionRule (shared/rule/permission.gd):
	• static func has_permission(player: PlayerModel, node: StringName, ranks: Dictionary[StringName, RankSchema]) -> bool
	• static func format_chat(rank: RankSchema, player_name: String, message: String) -> String

2. MovementRule (shared/rule/movement.gd):
	• static func can_fly(player: PlayerModel, realm: RealmSchema, ranks: Dictionary[StringName, RankSchema]) -> bool
	• static func clamp_altitude(y: float, realm: RealmSchema) -> float

3. CombatRule (shared/rule/combat.gd):
	• static func can_use_skill(player: PlayerModel, skill: SkillSchema, now_sec: float) -> bool
	• static func calculate_damage(atk: float, skill: SkillSchema, target_def: float) -> float

D. PLUGIN API (shared/api/*.gd):
1. GamePlugin (shared/api/plugin.gd - Kế thừa RefCounted):
	• var id: StringName
	• var version: String
	• func on_enable(ctx: PluginContext) -> void
	• func on_disable() -> void
	• func on_tick(delta: float) -> void

2. PluginContext (shared/api/context.gd - Kế thừa RefCounted):
	• var realm_host: RealmHost
	• var permission: ServerPermission
	• var dispatcher: CommandDispatcher
	• var chat: ServerChat
	• func register_command(schema: CommandSchema, handler: Callable) -> void

E. PROTOCOL & PLATFORM (shared/protocol/.gd & platform/.gd):
1. ClientIntent (shared/protocol/intent.gd):
	• Biến: tick: int, move_dir: Vector3, look_yaw: float, jump_pressed: bool,
toggle_fly_pressed: bool, use_skill_id: StringName, use_item_id: StringName,
chat_message: String, command_line: String
	• Hàm: to_packet() -> Dictionary[StringName, Variant], static func from_packet(pkt: Dictionary) -> ClientIntent

2. ServerSnapshot (shared/protocol/snapshot.gd):
	• Biến: tick: int, realm_id: StringName, entities: Array[Dictionary],
removed_ids: Array[int], inventory: Dictionary[StringName, Variant]
	• Hàm: to_packet() -> Dictionary[StringName, Variant], static func from_packet(pkt: Dictionary) -> ServerSnapshot

3. WorldEvent (shared/protocol/event.gd):
	• Biến: type: StringName (&"damage", &"chat", &"console_reply", &"realm_changed", &"item_picked"),
source_id: int, target_id: int, pos: Vector3, value: float, text: String
	• Hàm: to_packet() -> Dictionary[StringName, Variant], static func from_packet(pkt: Dictionary) -> WorldEvent

4. PlatformTransport (platform/transport.gd - Autoload Node):
	• signal intent_received(peer_id: int, intent_pkt: Dictionary)
	• signal snapshot_received(snapshot_pkt: Dictionary)
	• signal event_received(event_pkt: Dictionary)
	• func start_integrated() -> void
	• func start_dedicated(port: int, max_players: int) -> Error
	• func connect_remote(host: String, port: int) -> Error
	• func send_intent(intent: ClientIntent) -> void
	• func send_snapshot(peer_id: int, snapshot: ServerSnapshot) -> void
	• func send_event_to_peer(peer_id: int, event: WorldEvent) -> void
	• func broadcast_event(event: WorldEvent) -> void

5. PlatformRegistry (platform/registry.gd - Autoload Node):
	• func reload() -> void
	• func get_realm(id: StringName) -> RealmSchema
	• func get_rank(id: StringName) -> RankSchema
	• func get_command(name: StringName) -> CommandSchema
	• func get_item(id: StringName) -> ItemSchema
	• func get_skill(id: StringName) -> SkillSchema
	• func get_entity(id: StringName) -> EntitySchema
	• func get_all_ranks() -> Dictionary[StringName, RankSchema]

PHẦN 4: BỘ PHIẾU GIAO VIỆC ĐỘC LẬP (TASK CARDS CHO TỪNG AI)
• TASK 01 [SHARED CORE]:
Viết toàn bộ class trong shared/schema/, shared/model/, shared/rule/,
shared/protocol/ và shared/api/. Kèm dữ liệu mẫu JSON trong data/tables/.

• TASK 02 [PLATFORM & CONTENT]:
Viết platform/boot.gd, registry.gd, transport.gd, audio.gd, content/pack_mount.gd,
extensibility/plugin_host.gd và file cấu hình project.godot.

• TASK 03 [SERVER CORE & SYSTEMS]:
Viết server/engine/ (tick_loop, realm_host), server/security/permission.gd,
server/console/ (parser, dispatcher), server/social/chat.gd, server/gameplay/
và server/persistence/storage.gd.

• TASK 04 [PLUGIN ESSENTIALS]:
Viết plugin plugins/essentials/ cài đặt đầy đủ lệnh: /help, /tp, /give,
/gamemode, /fly, /realm , /rank  , /perm  <add|remove> .

• TASK 05 [CLIENT STAGE & ACTORS]:
Viết client/session/session.gd, client/stage/ (world, camera) và client/actor/
(base, player, mob, projectile).

• TASK 06 [CLIENT INPUT, CONSOLE, HUD & ENTRY]:
Viết client/input/collector.gd, client/console/overlay.tscn/.gd (tách biệt hoàn toàn
với client/hud/chat_box.tscn/.gd), client/hud/ và 3 scene trong entry/
(integrated, dedicated, client).
================================================================================
