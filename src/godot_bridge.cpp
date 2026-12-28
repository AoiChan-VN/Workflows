#include "gdextension_interface.h"

#include "engine/accel.h"
#include "engine/api.h"
#include "engine/io.h"
#include "engine/modeling.h"
#include "engine/scene.h"
#include "engine/sculpt.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace {

constexpr const char* k_class_name = "EngineCore";
constexpr const char* k_parent_name = "RefCounted";

struct StringNameBuf { alignas(8) uint8_t data[16] = {}; };
struct StringBuf     { alignas(8) uint8_t data[16] = {}; };
struct VariantBuf    { alignas(8) uint8_t data[40] = {}; };
struct PackedBuf     { alignas(8) uint8_t data[32] = {}; };

struct Api {
	GDExtensionClassLibraryPtr library = nullptr;
	GDExtensionInterfaceClassdbRegisterExtensionClass6 register_class6 = nullptr;
	GDExtensionInterfaceClassdbUnregisterExtensionClass unregister_class = nullptr;
	GDExtensionInterfaceClassdbRegisterExtensionClassMethod register_method = nullptr;
	GDExtensionInterfaceClassdbConstructObject3 construct_object3 = nullptr;
	GDExtensionInterfaceObjectSetInstance object_set_instance = nullptr;
	GDExtensionInterfaceObjectSetInstanceBinding object_set_instance_binding = nullptr;

	GDExtensionInterfaceVariantGetPtrConstructor variant_get_ptr_ctor = nullptr;
	GDExtensionInterfaceVariantGetPtrDestructor variant_get_ptr_dtor = nullptr;
	GDExtensionInterfaceGetVariantFromTypeConstructor get_variant_from_type = nullptr;
	GDExtensionInterfaceGetVariantToTypeConstructor get_type_from_variant = nullptr;
	GDExtensionInterfaceVariantGetType variant_get_type = nullptr;
	GDExtensionInterfaceVariantNewCopy variant_new_copy = nullptr;
	GDExtensionInterfaceVariantDestroy variant_destroy = nullptr;
	GDExtensionInterfaceVariantCall variant_call = nullptr;

	GDExtensionInterfaceStringNameNewWithLatin1Chars sn_new_latin1 = nullptr;
	GDExtensionInterfaceStringNewWithUtf8CharsAndLen str_new_utf8_len = nullptr;
	GDExtensionInterfaceStringToUtf8Chars str_to_utf8 = nullptr;

	GDExtensionInterfacePackedByteArrayOperatorIndex pb_idx = nullptr;
	GDExtensionInterfacePackedByteArrayOperatorIndexConst pb_idx_const = nullptr;
	GDExtensionInterfacePackedVector3ArrayOperatorIndex pv3_idx = nullptr;
	GDExtensionInterfacePackedVector3ArrayOperatorIndexConst pv3_idx_const = nullptr;
	GDExtensionInterfacePackedVector2ArrayOperatorIndex pv2_idx = nullptr;
	GDExtensionInterfacePackedVector2ArrayOperatorIndexConst pv2_idx_const = nullptr;
	GDExtensionInterfacePackedInt32ArrayOperatorIndex pi32_idx = nullptr;
	GDExtensionInterfacePackedInt32ArrayOperatorIndexConst pi32_idx_const = nullptr;
	GDExtensionInterfacePackedFloat32ArrayOperatorIndex pf32_idx = nullptr;

	GDExtensionPtrDestructor sn_dtor = nullptr;
	GDExtensionPtrDestructor str_dtor = nullptr;
};

Api g_api;

const GDExtensionInstanceBindingCallbacks k_empty_binding_callbacks = {
	nullptr, nullptr, nullptr
};

using MethodHandler = void (*)(
	GDExtensionClassInstancePtr instance,
	const GDExtensionConstVariantPtr* args,
	GDExtensionInt arg_count,
	GDExtensionVariantPtr r_ret
);

struct ParamSpec {
	const char* name;
	GDExtensionVariantType type;
};

struct MeshEntry {
	engine::Mesh mesh;
	std::unique_ptr<engine::Accel> accel;
	std::vector<uint32_t> tri_to_face;
	engine::sculpt::HistoryStack history;
	bool bvh_dirty = true;
};

struct BridgeInstance {
	engine::Scene scene;
	std::unordered_map<int32_t, MeshEntry> handles;
	int32_t next_handle = 1;
};

void make_sn(StringNameBuf& out, const char* s) { g_api.sn_new_latin1(&out, s, 0); }
void free_sn(StringNameBuf& sn) { if (g_api.sn_dtor) g_api.sn_dtor(&sn); }
void make_empty_str(StringBuf& out) { g_api.str_new_utf8_len(&out, "", 0); }
void free_str(StringBuf& s) { if (g_api.str_dtor) g_api.str_dtor(&s); }

bool check_type(GDExtensionConstVariantPtr v, GDExtensionVariantType expected) {
	return v != nullptr && g_api.variant_get_type(v) == expected;
}

int64_t read_int(GDExtensionConstVariantPtr v) {
	if (!check_type(v, GDEXTENSION_VARIANT_TYPE_INT)) return 0;
	int64_t val = 0;
	g_api.get_type_from_variant(GDEXTENSION_VARIANT_TYPE_INT)(&val, const_cast<GDExtensionVariantPtr>(v));
	return val;
}

bool read_bool(GDExtensionConstVariantPtr v) {
	if (!check_type(v, GDEXTENSION_VARIANT_TYPE_BOOL)) return false;
	uint8_t b = 0;
	g_api.get_type_from_variant(GDEXTENSION_VARIANT_TYPE_BOOL)(&b, const_cast<GDExtensionVariantPtr>(v));
	return b != 0;
}

float read_float(GDExtensionConstVariantPtr v) {
	if (check_type(v, GDEXTENSION_VARIANT_TYPE_FLOAT)) {
		double d = 0.0;
		g_api.get_type_from_variant(GDEXTENSION_VARIANT_TYPE_FLOAT)(&d, const_cast<GDExtensionVariantPtr>(v));
		return static_cast<float>(d);
	}
	if (check_type(v, GDEXTENSION_VARIANT_TYPE_INT)) return static_cast<float>(read_int(v));
	return 0.0f;
}

engine::Vec3 read_vec3(GDExtensionConstVariantPtr v) {
	engine::Vec3 out;
	if (!check_type(v, GDEXTENSION_VARIANT_TYPE_VECTOR3)) return out;
	g_api.get_type_from_variant(GDEXTENSION_VARIANT_TYPE_VECTOR3)(&out, const_cast<GDExtensionVariantPtr>(v));
	return out;
}

std::string read_string(GDExtensionConstVariantPtr v) {
	if (!check_type(v, GDEXTENSION_VARIANT_TYPE_STRING)) return {};
	StringBuf sb;
	g_api.get_type_from_variant(GDEXTENSION_VARIANT_TYPE_STRING)(&sb, const_cast<GDExtensionVariantPtr>(v));
	const GDExtensionInt len = g_api.str_to_utf8(&sb, nullptr, 0);
	std::string out;
	if (len > 0) {
		out.resize(static_cast<size_t>(len));
		g_api.str_to_utf8(&sb, out.data(), len);
	}
	free_str(sb);
	return out;
}

int64_t variant_array_size(GDExtensionConstVariantPtr v) {
	VariantBuf copy_var;
	g_api.variant_new_copy(&copy_var, v);
	StringNameBuf size_sn;
	make_sn(size_sn, "size");
	VariantBuf ret_var;
	GDExtensionCallError err{};
	g_api.variant_call(&copy_var, &size_sn, nullptr, 0, &ret_var, &err);
	const int64_t n = read_int(&ret_var);
	g_api.variant_destroy(&ret_var);
	free_sn(size_sn);
	g_api.variant_destroy(&copy_var);
	return n;
}

std::vector<uint8_t> read_packed_bytes(GDExtensionConstVariantPtr v) {
	std::vector<uint8_t> out;
	if (!check_type(v, GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY)) return out;
	const int64_t n = variant_array_size(v);
	if (n <= 0) return out;
	PackedBuf pb;
	auto dtor = g_api.variant_get_ptr_dtor(GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY);
	g_api.get_type_from_variant(GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY)(&pb, const_cast<GDExtensionVariantPtr>(v));
	out.resize(static_cast<size_t>(n));
	std::memcpy(out.data(), g_api.pb_idx_const(&pb, 0), static_cast<size_t>(n));
	if (dtor) dtor(&pb);
	return out;
}

std::vector<engine::Vec3> read_packed_vec3(GDExtensionConstVariantPtr v) {
	std::vector<engine::Vec3> out;
	if (!check_type(v, GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY)) return out;
	const int64_t n = variant_array_size(v);
	if (n <= 0) return out;
	PackedBuf pb;
	auto dtor = g_api.variant_get_ptr_dtor(GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY);
	g_api.get_type_from_variant(GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY)(&pb, const_cast<GDExtensionVariantPtr>(v));
	out.resize(static_cast<size_t>(n));
	for (int64_t i = 0; i < n; ++i) std::memcpy(&out[static_cast<size_t>(i)], g_api.pv3_idx_const(&pb, i), sizeof(engine::Vec3));
	if (dtor) dtor(&pb);
	return out;
}

std::vector<engine::Vec2> read_packed_vec2(GDExtensionConstVariantPtr v) {
	std::vector<engine::Vec2> out;
	if (!check_type(v, GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR2_ARRAY)) return out;
	const int64_t n = variant_array_size(v);
	if (n <= 0) return out;
	PackedBuf pb;
	auto dtor = g_api.variant_get_ptr_dtor(GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR2_ARRAY);
	g_api.get_type_from_variant(GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR2_ARRAY)(&pb, const_cast<GDExtensionVariantPtr>(v));
	out.resize(static_cast<size_t>(n));
	for (int64_t i = 0; i < n; ++i) std::memcpy(&out[static_cast<size_t>(i)], g_api.pv2_idx_const(&pb, i), sizeof(engine::Vec2));
	if (dtor) dtor(&pb);
	return out;
}

std::vector<int32_t> read_packed_i32(GDExtensionConstVariantPtr v) {
	std::vector<int32_t> out;
	if (!check_type(v, GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY)) return out;
	const int64_t n = variant_array_size(v);
	if (n <= 0) return out;
	PackedBuf pb;
	auto dtor = g_api.variant_get_ptr_dtor(GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY);
	g_api.get_type_from_variant(GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY)(&pb, const_cast<GDExtensionVariantPtr>(v));
	out.resize(static_cast<size_t>(n));
	for (int64_t i = 0; i < n; ++i) out[static_cast<size_t>(i)] = *g_api.pi32_idx_const(&pb, i);
	if (dtor) dtor(&pb);
	return out;
}

std::vector<uint32_t> read_packed_u32(GDExtensionConstVariantPtr v) {
	const std::vector<int32_t> raw = read_packed_i32(v);
	std::vector<uint32_t> out;
	out.reserve(raw.size());
	for (int32_t x : raw) out.push_back(x >= 0 ? static_cast<uint32_t>(x) : 0u);
	return out;
}

bool prepare_packed_out(GDExtensionVariantType vtype, PackedBuf& out_buf, int64_t count) {
	auto ctor = g_api.variant_get_ptr_ctor(vtype, 0);
	auto dtor = g_api.variant_get_ptr_dtor(vtype);
	auto to_var = g_api.get_variant_from_type(vtype);
	auto from_var = g_api.get_type_from_variant(vtype);
	if (!ctor || !dtor || !to_var || !from_var) return false;

	ctor(&out_buf, nullptr);
	if (count <= 0) return true;

	VariantBuf tmp_var;
	to_var(&tmp_var, &out_buf);
	dtor(&out_buf);

	VariantBuf size_arg;
	g_api.get_variant_from_type(GDEXTENSION_VARIANT_TYPE_INT)(&size_arg, &count);
	const GDExtensionConstVariantPtr args[1] = {&size_arg};

	StringNameBuf resize_sn;
	make_sn(resize_sn, "resize");
	VariantBuf dummy_ret;
	GDExtensionCallError err{};
	g_api.variant_call(&tmp_var, &resize_sn, args, 1, &dummy_ret, &err);
	free_sn(resize_sn);
	g_api.variant_destroy(&dummy_ret);
	g_api.variant_destroy(&size_arg);

	from_var(&out_buf, &tmp_var);
	g_api.variant_destroy(&tmp_var);
	return true;
}

void finish_packed_out(GDExtensionVariantType vtype, GDExtensionVariantPtr r_ret, PackedBuf& buf) {
	auto to_var = g_api.get_variant_from_type(vtype);
	auto dtor = g_api.variant_get_ptr_dtor(vtype);
	if (r_ret && to_var) to_var(r_ret, &buf);
	if (dtor) dtor(&buf);
}

void write_bool(GDExtensionVariantPtr r_ret, bool val) {
	uint8_t b = val ? 1u : 0u;
	if (r_ret) g_api.get_variant_from_type(GDEXTENSION_VARIANT_TYPE_BOOL)(r_ret, &b);
}
void write_int(GDExtensionVariantPtr r_ret, int64_t val) {
	if (r_ret) g_api.get_variant_from_type(GDEXTENSION_VARIANT_TYPE_INT)(r_ret, &val);
}
void write_float(GDExtensionVariantPtr r_ret, float val) {
	double d = static_cast<double>(val);
	if (r_ret) g_api.get_variant_from_type(GDEXTENSION_VARIANT_TYPE_FLOAT)(r_ret, &d);
}
void write_string(GDExtensionVariantPtr r_ret, const std::string& val) {
	StringBuf sb;
	g_api.str_new_utf8_len(&sb, val.c_str(), static_cast<GDExtensionInt>(val.size()));
	if (r_ret) g_api.get_variant_from_type(GDEXTENSION_VARIANT_TYPE_STRING)(r_ret, &sb);
	free_str(sb);
}
void write_packed_bytes(GDExtensionVariantPtr r_ret, const std::vector<uint8_t>& val) {
	PackedBuf pb;
	const int64_t n = static_cast<int64_t>(val.size());
	if (!prepare_packed_out(GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY, pb, n)) return;
	if (n > 0) std::memcpy(g_api.pb_idx(&pb, 0), val.data(), static_cast<size_t>(n));
	finish_packed_out(GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY, r_ret, pb);
}
void write_packed_vec3(GDExtensionVariantPtr r_ret, const std::vector<engine::Vec3>& val) {
	PackedBuf pb;
	const int64_t n = static_cast<int64_t>(val.size());
	if (!prepare_packed_out(GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY, pb, n)) return;
	for (int64_t i = 0; i < n; ++i) std::memcpy(g_api.pv3_idx(&pb, i), &val[static_cast<size_t>(i)], sizeof(engine::Vec3));
	finish_packed_out(GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY, r_ret, pb);
}
void write_packed_vec2(GDExtensionVariantPtr r_ret, const std::vector<engine::Vec2>& val) {
	PackedBuf pb;
	const int64_t n = static_cast<int64_t>(val.size());
	if (!prepare_packed_out(GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR2_ARRAY, pb, n)) return;
	for (int64_t i = 0; i < n; ++i) std::memcpy(g_api.pv2_idx(&pb, i), &val[static_cast<size_t>(i)], sizeof(engine::Vec2));
	finish_packed_out(GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR2_ARRAY, r_ret, pb);
}
void write_packed_u32(GDExtensionVariantPtr r_ret, const std::vector<uint32_t>& val) {
	PackedBuf pb;
	const int64_t n = static_cast<int64_t>(val.size());
	if (!prepare_packed_out(GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY, pb, n)) return;
	for (int64_t i = 0; i < n; ++i) *g_api.pi32_idx(&pb, i) = static_cast<int32_t>(val[static_cast<size_t>(i)]);
	finish_packed_out(GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY, r_ret, pb);
}
void write_packed_i32(GDExtensionVariantPtr r_ret, const std::vector<int32_t>& val) {
	PackedBuf pb;
	const int64_t n = static_cast<int64_t>(val.size());
	if (!prepare_packed_out(GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY, pb, n)) return;
	for (int64_t i = 0; i < n; ++i) *g_api.pi32_idx(&pb, i) = val[static_cast<size_t>(i)];
	finish_packed_out(GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY, r_ret, pb);
}
void write_packed_f32(GDExtensionVariantPtr r_ret, const std::vector<float>& val) {
	PackedBuf pb;
	const int64_t n = static_cast<int64_t>(val.size());
	if (!prepare_packed_out(GDEXTENSION_VARIANT_TYPE_PACKED_FLOAT32_ARRAY, pb, n)) return;
	for (int64_t i = 0; i < n; ++i) *g_api.pf32_idx(&pb, i) = val[static_cast<size_t>(i)];
	finish_packed_out(GDEXTENSION_VARIANT_TYPE_PACKED_FLOAT32_ARRAY, r_ret, pb);
}

void method_trampoline(
	void* method_userdata, GDExtensionClassInstancePtr instance,
	const GDExtensionConstVariantPtr* args, GDExtensionInt arg_count,
	GDExtensionVariantPtr r_ret, GDExtensionCallError* r_error
) {
	if (r_error) r_error->error = GDEXTENSION_CALL_OK;
	auto fn = reinterpret_cast<MethodHandler>(method_userdata);
	if (fn && instance) {
		try {
			fn(instance, args, arg_count, r_ret);
		} catch (...) {
			if (r_error) r_error->error = GDEXTENSION_CALL_ERROR_INSTANCE_IS_NULL;
		}
	}
}

void bind_method(const char* name, MethodHandler handler, GDExtensionVariantType ret_type, const ParamSpec* params, uint32_t param_count) {
	StringNameBuf cls_sn, method_sn, empty_sn, ret_sn;
	make_sn(cls_sn, k_class_name);
	make_sn(method_sn, name);
	make_sn(empty_sn, "");
	make_sn(ret_sn, "");
	StringBuf empty_str;
	make_empty_str(empty_str);

	GDExtensionPropertyInfo ret_info{};
	ret_info.type = ret_type;
	ret_info.name = &ret_sn;
	ret_info.class_name = &empty_sn;
	ret_info.hint_string = &empty_str;

	std::vector<StringNameBuf> arg_sns(param_count);
	std::vector<GDExtensionPropertyInfo> arg_infos(param_count);
	std::vector<GDExtensionClassMethodArgumentMetadata> arg_meta(param_count, GDEXTENSION_METHOD_ARGUMENT_METADATA_NONE);
	for (uint32_t i = 0; i < param_count; ++i) {
		make_sn(arg_sns[i], params[i].name);
		arg_infos[i].type = params[i].type;
		arg_infos[i].name = &arg_sns[i];
		arg_infos[i].class_name = &empty_sn;
		arg_infos[i].hint_string = &empty_str;
	}

	GDExtensionClassMethodInfo mi{};
	mi.name = &method_sn;
	mi.method_userdata = reinterpret_cast<void*>(handler);
	mi.call_func = method_trampoline;
	mi.method_flags = GDEXTENSION_METHOD_FLAGS_DEFAULT;
	mi.has_return_value = (ret_type != GDEXTENSION_VARIANT_TYPE_NIL) ? 1u : 0u;
	mi.return_value_info = mi.has_return_value ? &ret_info : nullptr;
	mi.return_value_metadata = GDEXTENSION_METHOD_ARGUMENT_METADATA_NONE;
	mi.argument_count = param_count;
	mi.arguments_info = param_count > 0u ? arg_infos.data() : nullptr;
	mi.arguments_metadata = param_count > 0u ? arg_meta.data() : nullptr;

	g_api.register_method(g_api.library, &cls_sn, &mi);

	for (uint32_t i = 0; i < param_count; ++i) free_sn(arg_sns[i]);
	free_str(empty_str);
	free_sn(ret_sn);
	free_sn(empty_sn);
	free_sn(method_sn);
	free_sn(cls_sn);
}

engine::Format to_fmt(int64_t f) {
	switch (f) { case 1: return engine::Format::Obj; case 2: return engine::Format::Gltf; case 3: return engine::Format::Glb; case 4: return engine::Format::Fbx; default: return engine::Format::Auto; }
}
engine::SkinMode to_skin(int64_t m) {
	switch (m) { case 1: return engine::SkinMode::DualQuaternion; case 2: return engine::SkinMode::Blended; default: return engine::SkinMode::LinearBlend; }
}
engine::IKMode to_ik(int64_t m) {
	switch (m) { case 1: return engine::IKMode::Fabrik; case 2: return engine::IKMode::Ccd; case 3: return engine::IKMode::Aim; default: return engine::IKMode::TwoBone; }
}
engine::Interpolation to_interp(int64_t i) {
	switch (i) { case 0: return engine::Interpolation::Step; case 2: return engine::Interpolation::Cubic; default: return engine::Interpolation::Linear; }
}
engine::sculpt::BrushMode to_brush(int64_t b) {
	switch (b) {
		case 0: return engine::sculpt::BrushMode::Grab;
		case 2: return engine::sculpt::BrushMode::Clay;
		case 3: return engine::sculpt::BrushMode::Inflate;
		case 4: return engine::sculpt::BrushMode::Smooth;
		case 5: return engine::sculpt::BrushMode::Flatten;
		case 6: return engine::sculpt::BrushMode::Pinch;
		case 7: return engine::sculpt::BrushMode::Mask;
		default: return engine::sculpt::BrushMode::Draw;
	}
}

bool valid_mesh(const BridgeInstance* b, int64_t idx) { return b && idx >= 0 && static_cast<size_t>(idx) < b->scene.meshes.size(); }
bool valid_arm(const BridgeInstance* b, int64_t idx) { return b && idx >= 0 && static_cast<size_t>(idx) < b->scene.armatures.size(); }
bool valid_clip(const BridgeInstance* b, int64_t idx) { return b && idx >= 0 && static_cast<size_t>(idx) < b->scene.clips.size(); }
MeshEntry* get_entry(BridgeInstance* b, int64_t h) {
	auto it = b->handles.find(static_cast<int32_t>(h));
	return (it != b->handles.end()) ? &it->second : nullptr;
}

engine::Channel& get_or_add_channel(engine::Clip& clip, const std::string& target, engine::ChannelPath path, engine::Interpolation interp) {
	for (engine::Channel& ch : clip.channels) {
		if (ch.target == target && ch.path == path) { ch.interp = interp; return ch; }
	}
	engine::Channel ch; ch.target = target; ch.path = path; ch.interp = interp;
	clip.channels.push_back(std::move(ch));
	return clip.channels.back();
}

template <typename Fn>
bool run_topo_op(MeshEntry* e, Fn&& op) {
	if (!e) return false;
	engine::Mesh before = e->mesh;
	if (!op(e->mesh)) return false;
	e->history.push_topology(before, e->mesh);
	e->bvh_dirty = true;
	return true;
}

// --- Scene / IO / ShapeKey / Rig / Animation Methods ---
void m_version(GDExtensionClassInstancePtr, const GDExtensionConstVariantPtr*, GDExtensionInt, GDExtensionVariantPtr r) { write_string(r, engine_version()); }
void m_clear(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr*, GDExtensionInt, GDExtensionVariantPtr) {
	auto* b = static_cast<BridgeInstance*>(inst); b->scene.clear(); b->handles.clear();
}
void m_update(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr*, GDExtensionInt, GDExtensionVariantPtr) {
	static_cast<BridgeInstance*>(inst)->scene.update_transforms();
}
void m_add_plane(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	if (!a || n < 2) { write_int(r, -1); return; }
	auto* b = static_cast<BridgeInstance*>(inst);
	engine::Mesh m = engine::Mesh::make_plane(read_float(a[1]));
	const std::string nm = read_string(a[0]); if (!nm.empty()) m.name = nm;
	engine::Object o; o.name = m.name; o.mesh_index = b->scene.add_mesh(std::move(m));
	b->scene.add_object(std::move(o)); write_int(r, o.mesh_index);
}
void m_add_cube(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	if (!a || n < 2) { write_int(r, -1); return; }
	auto* b = static_cast<BridgeInstance*>(inst);
	engine::Mesh m = engine::Mesh::make_cube(read_float(a[1]));
	const std::string nm = read_string(a[0]); if (!nm.empty()) m.name = nm;
	engine::Object o; o.name = m.name; o.mesh_index = b->scene.add_mesh(std::move(m));
	b->scene.add_object(std::move(o)); write_int(r, o.mesh_index);
}
void m_add_sphere(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	if (!a || n < 4) { write_int(r, -1); return; }
	auto* b = static_cast<BridgeInstance*>(inst);
	engine::Mesh m = engine::Mesh::make_sphere(read_float(a[1]), static_cast<uint32_t>(std::max<int64_t>(4, read_int(a[2]))), static_cast<uint32_t>(std::max<int64_t>(3, read_int(a[3]))));
	const std::string nm = read_string(a[0]); if (!nm.empty()) m.name = nm;
	engine::Object o; o.name = m.name; o.mesh_index = b->scene.add_mesh(std::move(m));
	b->scene.add_object(std::move(o)); write_int(r, o.mesh_index);
}
void m_import_file(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	write_bool(r, a && n >= 2 && engine::import_file(read_string(a[0]), static_cast<BridgeInstance*>(inst)->scene, to_fmt(read_int(a[1]))).ok);
}
void m_export_file(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	write_bool(r, a && n >= 2 && engine::export_file(read_string(a[0]), static_cast<BridgeInstance*>(inst)->scene, to_fmt(read_int(a[1]))).ok);
}
void m_import_bytes(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	if (!a || n < 2) { write_bool(r, false); return; }
	const std::vector<uint8_t> bytes = read_packed_bytes(a[0]);
	write_bool(r, engine::import_memory(bytes.data(), bytes.size(), to_fmt(read_int(a[1])), static_cast<BridgeInstance*>(inst)->scene).ok);
}
void m_export_bytes(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	std::vector<uint8_t> bytes;
	if (a && n >= 1) engine::export_memory(static_cast<BridgeInstance*>(inst)->scene, to_fmt(read_int(a[0])), bytes);
	write_packed_bytes(r, bytes);
}
void m_mesh_count(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr*, GDExtensionInt, GDExtensionVariantPtr r) { write_int(r, static_cast<int64_t>(static_cast<BridgeInstance*>(inst)->scene.meshes.size())); }
void m_armature_count(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr*, GDExtensionInt, GDExtensionVariantPtr r) { write_int(r, static_cast<int64_t>(static_cast<BridgeInstance*>(inst)->scene.armatures.size())); }
void m_clip_count(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr*, GDExtensionInt, GDExtensionVariantPtr r) { write_int(r, static_cast<int64_t>(static_cast<BridgeInstance*>(inst)->scene.clips.size())); }
void m_object_count(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr*, GDExtensionInt, GDExtensionVariantPtr r) { write_int(r, static_cast<int64_t>(static_cast<BridgeInstance*>(inst)->scene.objects.size())); }
void m_clip_duration(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	const int64_t idx = (a && n >= 1) ? read_int(a[0]) : -1;
	write_float(r, valid_clip(b, idx) ? b->scene.clips[idx].duration : 0.0f);
}
void m_get_mesh_positions(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	std::vector<engine::Vec3> out;
	if (a && n >= 1 && valid_mesh(b, read_int(a[0]))) out = b->scene.meshes[read_int(a[0])].triangulate().positions;
	write_packed_vec3(r, out);
}
void m_get_mesh_normals(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	std::vector<engine::Vec3> out;
	if (a && n >= 1 && valid_mesh(b, read_int(a[0]))) out = b->scene.meshes[read_int(a[0])].triangulate().normals;
	write_packed_vec3(r, out);
}
void m_get_mesh_uvs(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	std::vector<engine::Vec2> out;
	if (a && n >= 1 && valid_mesh(b, read_int(a[0]))) out = b->scene.meshes[read_int(a[0])].triangulate().uvs;
	write_packed_vec2(r, out);
}
void m_get_mesh_indices(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	std::vector<uint32_t> out;
	if (a && n >= 1 && valid_mesh(b, read_int(a[0]))) out = b->scene.meshes[read_int(a[0])].triangulate().indices;
	write_packed_u32(r, out);
}
void m_optimize_mesh(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	write_bool(r, a && n >= 1 && valid_mesh(b, read_int(a[0])) && b->scene.meshes[read_int(a[0])].optimize());
}
void m_simplify_mesh(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	write_bool(r, a && n >= 3 && valid_mesh(b, read_int(a[0])) && b->scene.meshes[read_int(a[0])].simplify(read_float(a[1]), read_float(a[2])));
}
void m_spatial_sort_mesh(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	write_bool(r, a && n >= 1 && valid_mesh(b, read_int(a[0])) && b->scene.meshes[read_int(a[0])].spatial_sort());
}
void m_raycast_mesh(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	std::vector<float> out;
	if (a && n >= 3 && valid_mesh(b, read_int(a[0]))) {
		const engine::TriMesh tri = b->scene.meshes[read_int(a[0])].triangulate();
		engine::Accel accel; accel.build(tri);
		const engine::RayHit hit = accel.raycast(read_vec3(a[1]), read_vec3(a[2]));
		if (hit.hit) out = {hit.distance, hit.point.x, hit.point.y, hit.point.z, hit.normal.x, hit.normal.y, hit.normal.z, static_cast<float>(hit.tri_index)};
	}
	write_packed_f32(r, out);
}

void m_create_armature(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	engine::Armature arm;
	const std::string nm = (a && n >= 1) ? read_string(a[0]) : "";
	arm.name = nm.empty() ? ("Armature_" + std::to_string(b->scene.armatures.size())) : nm;
	write_int(r, b->scene.add_armature(std::move(arm)));
}
void m_add_bone(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	if (!a || n < 6 || !valid_arm(b, read_int(a[0]))) { write_bool(r, false); return; }
	engine::Armature& arm = b->scene.armatures[read_int(a[0])];
	const int64_t parent = read_int(a[2]);
	if (parent >= static_cast<int64_t>(arm.bones.size())) { write_bool(r, false); return; }
	engine::Bone bone;
	const std::string nm = read_string(a[1]);
	bone.name = nm.empty() ? ("Bone_" + std::to_string(arm.bones.size())) : nm;
	bone.parent = (parent >= 0) ? static_cast<int32_t>(parent) : -1;
	bone.rest_local.position = read_vec3(a[3]);
	bone.rest_local.rotation = engine::quat_from_euler_xyz(read_vec3(a[4]) * (engine::k_pi / 180.0f));
	bone.length = std::max(read_float(a[5]), 1e-4f);
	arm.bones.push_back(std::move(bone));
	write_bool(r, true);
}
void m_finalize_armature(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	if (!a || n < 1 || !valid_arm(b, read_int(a[0]))) { write_bool(r, false); return; }
	b->scene.armatures[read_int(a[0])].compute_inverse_bind_matrices();
	write_bool(r, true);
}
void m_create_clip(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	engine::Clip clip;
	const std::string nm = (a && n >= 1) ? read_string(a[0]) : "";
	clip.name = nm.empty() ? ("Clip_" + std::to_string(b->scene.clips.size())) : nm;
	clip.loop = (a && n >= 2) ? read_bool(a[1]) : true;
	write_int(r, b->scene.add_clip(std::move(clip)));
}
void m_add_key_pos(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	if (!a || n < 5 || !valid_clip(b, read_int(a[0]))) { write_bool(r, false); return; }
	engine::Clip& clip = b->scene.clips[read_int(a[0])];
	engine::Channel& ch = get_or_add_channel(clip, read_string(a[1]), engine::ChannelPath::Translation, to_interp(read_int(a[4])));
	ch.vec3_keys.push_back({read_float(a[2]), read_vec3(a[3]), engine::Vec3(), engine::Vec3()});
	clip.sort_and_update_duration();
	write_bool(r, true);
}
void m_add_key_rot(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	if (!a || n < 5 || !valid_clip(b, read_int(a[0]))) { write_bool(r, false); return; }
	engine::Clip& clip = b->scene.clips[read_int(a[0])];
	engine::Channel& ch = get_or_add_channel(clip, read_string(a[1]), engine::ChannelPath::Rotation, to_interp(read_int(a[4])));
	ch.quat_keys.push_back({read_float(a[2]), engine::quat_from_euler_xyz(read_vec3(a[3]) * (engine::k_pi / 180.0f)), engine::Quat(0,0,0,0), engine::Quat(0,0,0,0)});
	clip.sort_and_update_duration();
	write_bool(r, true);
}
void m_add_key_scale(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	if (!a || n < 5 || !valid_clip(b, read_int(a[0]))) { write_bool(r, false); return; }
	engine::Clip& clip = b->scene.clips[read_int(a[0])];
	engine::Channel& ch = get_or_add_channel(clip, read_string(a[1]), engine::ChannelPath::Scale, to_interp(read_int(a[4])));
	ch.vec3_keys.push_back({read_float(a[2]), read_vec3(a[3]), engine::Vec3(), engine::Vec3()});
	clip.sort_and_update_duration();
	write_bool(r, true);
}
void m_shape_key_count(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	write_int(r, (a && n >= 1 && valid_mesh(b, read_int(a[0]))) ? static_cast<int64_t>(b->scene.meshes[read_int(a[0])].shape_keys.size()) : 0);
}
void m_set_shape_key_weight(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	if (!a || n < 3 || !valid_mesh(b, read_int(a[0]))) { write_bool(r, false); return; }
	engine::Mesh& m = b->scene.meshes[read_int(a[0])];
	const int64_t ki = read_int(a[1]);
	if (ki < 0 || static_cast<size_t>(ki) >= m.shape_keys.size()) { write_bool(r, false); return; }
	m.shape_keys[ki].weight = read_float(a[2]);
	write_bool(r, true);
}
void m_eval_shape_key_positions(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	std::vector<engine::Vec3> out;
	if (a && n >= 1 && valid_mesh(b, read_int(a[0]))) b->scene.apply_shape_keys(b->scene.meshes[read_int(a[0])], out);
	write_packed_vec3(r, out);
}

void m_auto_rig_mesh(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	if (!a || n < 3 || !valid_mesh(b, read_int(a[0])) || !valid_arm(b, read_int(a[1]))) { write_bool(r, false); return; }
	engine::skin::bind_automatic_weights(b->scene.meshes[read_int(a[0])], b->scene.armatures[read_int(a[1])], read_float(a[2]));
	write_bool(r, true);
}
void m_bone_count(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	write_int(r, (a && n >= 1 && valid_arm(b, read_int(a[0]))) ? static_cast<int64_t>(b->scene.armatures[read_int(a[0])].bones.size()) : 0);
}
void m_bone_names_csv(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	std::string out;
	if (a && n >= 1 && valid_arm(b, read_int(a[0]))) {
		const auto& bones = b->scene.armatures[read_int(a[0])].bones;
		for (size_t i = 0; i < bones.size(); ++i) { if (i > 0u) out.push_back('\n'); out += bones[i].name; }
	}
	write_string(r, out);
}
void m_set_ik(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	if (!a || n < 8 || !valid_arm(b, read_int(a[0]))) { write_bool(r, false); return; }
	engine::IKConstraint ik;
	ik.mode = to_ik(read_int(a[1]));
	ik.chain = read_packed_i32(a[2]);
	ik.target_world = read_vec3(a[3]);
	ik.pole_world = read_vec3(a[4]);
	ik.has_pole = read_bool(a[5]);
	ik.iterations = static_cast<uint32_t>(std::max<int64_t>(1, read_int(a[6])));
	ik.weight = read_float(a[7]);
	if (ik.chain.empty()) { write_bool(r, false); return; }
	b->scene.armatures[read_int(a[0])].constraints.push_back(std::move(ik));
	write_bool(r, true);
}
void m_clear_ik(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr) {
	auto* b = static_cast<BridgeInstance*>(inst);
	if (a && n >= 1 && valid_arm(b, read_int(a[0]))) b->scene.armatures[read_int(a[0])].constraints.clear();
}
void m_eval_deform(const BridgeInstance* b, const GDExtensionConstVariantPtr* a, GDExtensionInt n, std::vector<engine::Vec3>& out_p, std::vector<engine::Vec3>& out_n) {
	if (!a || n < 6 || !valid_mesh(b, read_int(a[0])) || !valid_arm(b, read_int(a[1]))) return;
	const engine::Mesh& mesh = b->scene.meshes[read_int(a[0])];
	const engine::Armature& arm = b->scene.armatures[read_int(a[1])];
	const int64_t clip_idx = read_int(a[2]);
	engine::Pose pose = arm.create_rest_pose();
	if (valid_clip(b, clip_idx)) arm.apply_clip(pose, b->scene.clips[clip_idx], read_float(a[3]), 1.0f, false);
	arm.evaluate_fk(pose); arm.solve_ik(pose); arm.update_skin_matrices(pose);
	engine::skin::deform(mesh, pose, to_skin(read_int(a[4])), read_float(a[5]), out_p, out_n);
}
void m_deform_positions(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	std::vector<engine::Vec3> p, nm; m_eval_deform(static_cast<BridgeInstance*>(inst), a, n, p, nm); write_packed_vec3(r, p);
}
void m_deform_normals(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	std::vector<engine::Vec3> p, nm; m_eval_deform(static_cast<BridgeInstance*>(inst), a, n, p, nm); write_packed_vec3(r, nm);
}
void m_bone_world_origins(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	std::vector<engine::Vec3> out;
	if (a && n >= 3 && valid_arm(b, read_int(a[0]))) {
		const engine::Armature& arm = b->scene.armatures[read_int(a[0])];
		const int64_t clip_idx = read_int(a[1]);
		engine::Pose pose = arm.create_rest_pose();
		if (valid_clip(b, clip_idx)) arm.apply_clip(pose, b->scene.clips[clip_idx], read_float(a[2]), 1.0f, false);
		arm.evaluate_fk(pose); arm.solve_ik(pose);
		for (const engine::Mat4& wm : pose.world) out.push_back(engine::mat4_get_translation(wm));
	}
	write_packed_vec3(r, out);
}

// --- Handle Modeling / Sculpt / Remesh / Unwrap UV / Undo-Redo ---
void m_create_mesh(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	if (!a || n < 4) { write_int(r, 0); return; }
	auto* b = static_cast<BridgeInstance*>(inst);
	MeshEntry entry;
	entry.mesh = engine::modeling::from_indexed_polygons(
		read_packed_vec3(a[0]), read_packed_vec2(a[1]), read_packed_u32(a[2]), read_packed_u32(a[3])
	);
	if (!entry.mesh.is_valid()) { write_int(r, 0); return; }
	const int32_t handle = b->next_handle++;
	b->handles.emplace(handle, std::move(entry));
	write_int(r, handle);
}
void m_destroy_mesh(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr) {
	if (a && n >= 1) static_cast<BridgeInstance*>(inst)->handles.erase(static_cast<int32_t>(read_int(a[0])));
}
void m_open_scene_mesh(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	if (!a || n < 1 || !valid_mesh(b, read_int(a[0]))) { write_int(r, 0); return; }
	MeshEntry entry; entry.mesh = b->scene.meshes[read_int(a[0])];
	const int32_t handle = b->next_handle++;
	b->handles.emplace(handle, std::move(entry));
	write_int(r, handle);
}
void m_commit_handle(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	auto* b = static_cast<BridgeInstance*>(inst);
	if (!a || n < 2) { write_int(r, -1); return; }
	MeshEntry* e = get_entry(b, read_int(a[0]));
	if (!e || !e->mesh.is_valid()) { write_int(r, -1); return; }
	const int64_t target = read_int(a[1]);
	if (valid_mesh(b, target)) { b->scene.meshes[target] = e->mesh; write_int(r, target); return; }
	engine::Object o;
	o.name = e->mesh.name.empty() ? ("Model_" + std::to_string(b->scene.meshes.size())) : e->mesh.name;
	o.mesh_index = b->scene.add_mesh(e->mesh);
	b->scene.add_object(std::move(o));
	write_int(r, o.mesh_index);
}
void m_build_solid_vertices(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	std::vector<engine::Vec3> out;
	if (a && n >= 3) if (MeshEntry* e = get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0]))) out = engine::modeling::build_solid_buffers(e->mesh, read_bool(a[1]), read_float(a[2])).positions;
	write_packed_vec3(r, out);
}
void m_build_solid_normals(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	std::vector<engine::Vec3> out;
	if (a && n >= 3) if (MeshEntry* e = get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0]))) out = engine::modeling::build_solid_buffers(e->mesh, read_bool(a[1]), read_float(a[2])).normals;
	write_packed_vec3(r, out);
}
void m_build_solid_uvs(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	std::vector<engine::Vec2> out;
	if (a && n >= 3) if (MeshEntry* e = get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0]))) out = engine::modeling::build_solid_buffers(e->mesh, read_bool(a[1]), read_float(a[2])).uvs;
	write_packed_vec2(r, out);
}
void m_build_solid_indices(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	std::vector<uint32_t> out;
	if (a && n >= 3) if (MeshEntry* e = get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0]))) out = engine::modeling::build_solid_buffers(e->mesh, read_bool(a[1]), read_float(a[2])).indices;
	write_packed_u32(r, out);
}
void m_build_wire_segments(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	std::vector<engine::Vec3> out;
	if (a && n >= 1) if (MeshEntry* e = get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0]))) out = engine::modeling::build_wire_segments(e->mesh);
	write_packed_vec3(r, out);
}
void m_build_outline_normals(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	std::vector<engine::Vec3> out;
	if (a && n >= 1) if (MeshEntry* e = get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0]))) out = engine::modeling::build_outline_normals(e->mesh);
	write_packed_vec3(r, out);
}
void m_get_handle_masks(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	std::vector<float> out;
	if (a && n >= 1) if (MeshEntry* e = get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0]))) out = e->mesh.masks;
	write_packed_f32(r, out);
}
void m_clear_handle_masks(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr) {
	if (a && n >= 1) if (MeshEntry* e = get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0]))) engine::sculpt::clear_masks(e->mesh);
}
void m_raycast_handle(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	std::vector<float> out;
	if (a && n >= 3) {
		if (MeshEntry* e = get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0]))) {
			if (e->bvh_dirty || !e->accel) {
				const engine::RaycastMesh rm = engine::modeling::build_raycast_mesh(e->mesh);
				if (!e->accel) e->accel = std::make_unique<engine::Accel>();
				e->accel->build(rm.tri);
				e->tri_to_face = rm.tri_to_face;
				e->bvh_dirty = false;
			}
			const engine::RayHit hit = e->accel->raycast(read_vec3(a[1]), read_vec3(a[2]));
			if (hit.hit && hit.tri_index < e->tri_to_face.size()) {
				out = {hit.distance, hit.point.x, hit.point.y, hit.point.z, hit.normal.x, hit.normal.y, hit.normal.z, static_cast<float>(e->tri_to_face[hit.tri_index])};
			}
		}
	}
	write_packed_f32(r, out);
}
void m_extrude_faces(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	if (!a || n < 3) { write_bool(r, false); return; }
	MeshEntry* e = get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0]));
	const auto faces = read_packed_i32(a[1]); const float d = read_float(a[2]);
	write_bool(r, run_topo_op(e, [&](engine::Mesh& m) { return engine::modeling::extrude_faces(m, faces, d); }));
}
void m_inset_faces(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	if (!a || n < 4) { write_bool(r, false); return; }
	MeshEntry* e = get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0]));
	const auto faces = read_packed_i32(a[1]); const float t = read_float(a[2]), d = read_float(a[3]);
	write_bool(r, run_topo_op(e, [&](engine::Mesh& m) { return engine::modeling::inset_faces(m, faces, t, d); }));
}
void m_bevel_faces(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	if (!a || n < 4) { write_bool(r, false); return; }
	MeshEntry* e = get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0]));
	const auto faces = read_packed_i32(a[1]); const float w = read_float(a[2]); const uint32_t seg = static_cast<uint32_t>(std::max<int64_t>(1, read_int(a[3])));
	write_bool(r, run_topo_op(e, [&](engine::Mesh& m) { return engine::modeling::bevel_faces(m, faces, w, seg); }));
}
void m_loop_cut(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	if (!a || n < 4) { write_bool(r, false); return; }
	MeshEntry* e = get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0]));
	const uint32_t v0 = static_cast<uint32_t>(std::max<int64_t>(0, read_int(a[1])));
	const uint32_t v1 = static_cast<uint32_t>(std::max<int64_t>(0, read_int(a[2])));
	const uint32_t cuts = static_cast<uint32_t>(std::max<int64_t>(1, read_int(a[3])));
	write_bool(r, run_topo_op(e, [&](engine::Mesh& m) { return engine::modeling::loop_cut(m, v0, v1, cuts); }));
}
void m_bridge_loops(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	if (!a || n < 4) { write_bool(r, false); return; }
	MeshEntry* e = get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0]));
	const auto la = read_packed_u32(a[1]); const auto lb = read_packed_u32(a[2]); const int32_t tw = static_cast<int32_t>(read_int(a[3]));
	write_bool(r, run_topo_op(e, [&](engine::Mesh& m) { return engine::modeling::bridge_edge_loops(m, la, lb, tw); }));
}
void m_subdivide_cc(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	if (!a || n < 2) { write_bool(r, false); return; }
	MeshEntry* e = get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0]));
	const uint32_t lv = static_cast<uint32_t>(std::max<int64_t>(0, read_int(a[1])));
	write_bool(r, run_topo_op(e, [&](engine::Mesh& m) { return engine::modeling::subdivide_catmull_clark(m, lv); }));
}
void m_weld_vertices(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	if (!a || n < 2) { write_int(r, 0); return; }
	MeshEntry* e = get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0]));
	if (!e) { write_int(r, 0); return; }
	engine::Mesh before = e->mesh;
	const uint32_t merged = engine::modeling::weld_vertices(e->mesh, read_float(a[1]));
	if (merged > 0u) { e->history.push_topology(before, e->mesh); e->bvh_dirty = true; }
	write_int(r, static_cast<int64_t>(merged));
}
void m_mirror_handle(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	if (!a || n < 3) { write_bool(r, false); return; }
	MeshEntry* e = get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0]));
	const uint32_t mask = static_cast<uint32_t>(std::max<int64_t>(0, read_int(a[1]))); const float thr = read_float(a[2]);
	write_bool(r, run_topo_op(e, [&](engine::Mesh& m) { return engine::modeling::mirror_mesh(m, mask, thr); }));
}
void m_smooth_handle(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	if (!a || n < 3) { write_bool(r, false); return; }
	MeshEntry* e = get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0]));
	const float fac = read_float(a[1]); const uint32_t it = static_cast<uint32_t>(std::max<int64_t>(1, read_int(a[2])));
	write_bool(r, run_topo_op(e, [&](engine::Mesh& m) { return engine::modeling::smooth_laplacian(m, fac, it); }));
}
void m_recalc_normals(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	MeshEntry* e = (a && n >= 1) ? get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0])) : nullptr;
	write_bool(r, run_topo_op(e, [](engine::Mesh& m) { return engine::modeling::recalculate_normals_outside(m); }));
}
void m_flip_normals(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	MeshEntry* e = (a && n >= 1) ? get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0])) : nullptr;
	write_bool(r, run_topo_op(e, [](engine::Mesh& m) { return engine::modeling::flip_normals(m); }));
}
void m_remesh_voxel(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	if (!a || n < 2) { write_bool(r, false); return; }
	MeshEntry* e = get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0]));
	const float vs = read_float(a[1]);
	write_bool(r, run_topo_op(e, [&](engine::Mesh& m) { return engine::modeling::remesh_voxel(m, vs); }));
}
void m_unwrap_uv(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	MeshEntry* e = (a && n >= 1) ? get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0])) : nullptr;
	write_bool(r, run_topo_op(e, [](engine::Mesh& m) { return engine::modeling::unwrap_uv(m); }));
}
void m_optimize_handle(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	MeshEntry* e = (a && n >= 1) ? get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0])) : nullptr;
	write_bool(r, run_topo_op(e, [](engine::Mesh& m) { return m.optimize(); }));
}
void m_simplify_handle(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	if (!a || n < 3) { write_bool(r, false); return; }
	MeshEntry* e = get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0]));
	const float ratio = read_float(a[1]), err = read_float(a[2]);
	write_bool(r, run_topo_op(e, [&](engine::Mesh& m) { return m.simplify(ratio, err); }));
}
void m_apply_sculpt(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	if (!a || n < 7) { write_bool(r, false); return; }
	MeshEntry* e = get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0]));
	if (!e) { write_bool(r, false); return; }
	engine::sculpt::BrushParams bp;
	bp.mode = to_brush(read_int(a[1]));
	bp.radius = read_float(a[5]); bp.strength = read_float(a[6]);
	const bool ok = engine::sculpt::apply_brush(e->mesh, &e->history, bp, read_vec3(a[2]), read_vec3(a[3]), read_vec3(a[4]));
	if (ok) e->bvh_dirty = true;
	write_bool(r, ok);
}
void m_sculpt_stroke(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	if (!a || n < 11) { write_bool(r, false); return; }
	MeshEntry* e = get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0]));
	if (!e) { write_bool(r, false); return; }
	engine::sculpt::BrushParams bp;
	bp.mode = to_brush(read_int(a[1]));
	bp.radius = read_float(a[5]); bp.strength = read_float(a[6]);
	bp.sym_x = read_bool(a[7]); bp.sym_y = read_bool(a[8]); bp.sym_z = read_bool(a[9]); bp.invert = read_bool(a[10]);
	const bool ok = engine::sculpt::apply_brush(e->mesh, &e->history, bp, read_vec3(a[2]), read_vec3(a[3]), read_vec3(a[4]));
	if (ok) e->bvh_dirty = true;
	write_bool(r, ok);
}
void m_undo_handle(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	MeshEntry* e = (a && n >= 1) ? get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0])) : nullptr;
	const bool ok = e && e->history.undo(e->mesh);
	if (ok) e->bvh_dirty = true;
	write_bool(r, ok);
}
void m_redo_handle(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	MeshEntry* e = (a && n >= 1) ? get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0])) : nullptr;
	const bool ok = e && e->history.redo(e->mesh);
	if (ok) e->bvh_dirty = true;
	write_bool(r, ok);
}
void m_can_undo_handle(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	MeshEntry* e = (a && n >= 1) ? get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0])) : nullptr;
	write_bool(r, e && e->history.can_undo());
}
void m_can_redo_handle(GDExtensionClassInstancePtr inst, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	MeshEntry* e = (a && n >= 1) ? get_entry(static_cast<BridgeInstance*>(inst), read_int(a[0])) : nullptr;
	write_bool(r, e && e->history.can_redo());
}

// --- Image Decode / Encode (stb_image) ---
void m_get_image_info(GDExtensionClassInstancePtr, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	std::vector<int32_t> out;
	if (a && n >= 1) {
		const auto bytes = read_packed_bytes(a[0]);
		engine::ImageData img;
		if (engine::decode_image(bytes.data(), bytes.size(), img).ok) {
			out = {static_cast<int32_t>(img.width), static_cast<int32_t>(img.height)};
		}
	}
	write_packed_i32(r, out);
}
void m_decode_image_rgba(GDExtensionClassInstancePtr, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	std::vector<uint8_t> out;
	if (a && n >= 1) {
		const auto bytes = read_packed_bytes(a[0]);
		engine::ImageData img;
		if (engine::decode_image(bytes.data(), bytes.size(), img).ok) out = std::move(img.rgba);
	}
	write_packed_bytes(r, out);
}
void m_encode_png_rgba(GDExtensionClassInstancePtr, const GDExtensionConstVariantPtr* a, GDExtensionInt n, GDExtensionVariantPtr r) {
	std::vector<uint8_t> out;
	if (a && n >= 3) {
		engine::ImageData img;
		img.width = static_cast<uint32_t>(std::max<int64_t>(0, read_int(a[0])));
		img.height = static_cast<uint32_t>(std::max<int64_t>(0, read_int(a[1])));
		img.rgba = read_packed_bytes(a[2]);
		engine::encode_png(img, out);
	}
	write_packed_bytes(r, out);
}

GDExtensionObjectPtr create_bridge(void*, GDExtensionBool) {
	StringNameBuf par_sn, cls_sn;
	make_sn(par_sn, k_parent_name); make_sn(cls_sn, k_class_name);
	GDExtensionObjectPtr obj = g_api.construct_object3(&par_sn);
	if (obj) {
		auto* inst = new BridgeInstance();
		g_api.object_set_instance(obj, &cls_sn, inst);
		g_api.object_set_instance_binding(obj, g_api.library, inst, &k_empty_binding_callbacks);
	}
	free_sn(par_sn); free_sn(cls_sn);
	return obj;
}

void free_bridge(void*, GDExtensionClassInstancePtr instance) { delete static_cast<BridgeInstance*>(instance); }

void register_engine_class() {
	StringNameBuf cls_sn, par_sn;
	make_sn(cls_sn, k_class_name); make_sn(par_sn, k_parent_name);
	GDExtensionClassCreationInfo6 info{};
	info.is_exposed = 1u;
	info.create_instance_func = create_bridge;
	info.free_instance_func = free_bridge;
	g_api.register_class6(g_api.library, &cls_sn, &par_sn, &info);
	free_sn(cls_sn); free_sn(par_sn);

	const ParamSpec p_str[] = {{"name", GDEXTENSION_VARIANT_TYPE_STRING}};
	const ParamSpec p_bytes[] = {{"data", GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY}};
	const ParamSpec p_name_size[] = {{"name", GDEXTENSION_VARIANT_TYPE_STRING}, {"size", GDEXTENSION_VARIANT_TYPE_FLOAT}};
	const ParamSpec p_sphere[] = {{"name", GDEXTENSION_VARIANT_TYPE_STRING}, {"radius", GDEXTENSION_VARIANT_TYPE_FLOAT}, {"segments", GDEXTENSION_VARIANT_TYPE_INT}, {"rings", GDEXTENSION_VARIANT_TYPE_INT}};
	const ParamSpec p_file[] = {{"path", GDEXTENSION_VARIANT_TYPE_STRING}, {"format", GDEXTENSION_VARIANT_TYPE_INT}};
	const ParamSpec p_imp_b[] = {{"data", GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY}, {"format", GDEXTENSION_VARIANT_TYPE_INT}};
	const ParamSpec p_fmt[] = {{"format", GDEXTENSION_VARIANT_TYPE_INT}};
	const ParamSpec p_idx[] = {{"index", GDEXTENSION_VARIANT_TYPE_INT}};
	const ParamSpec p_simp[] = {{"index", GDEXTENSION_VARIANT_TYPE_INT}, {"ratio", GDEXTENSION_VARIANT_TYPE_FLOAT}, {"error", GDEXTENSION_VARIANT_TYPE_FLOAT}};
	const ParamSpec p_ray[] = {{"index_or_handle", GDEXTENSION_VARIANT_TYPE_INT}, {"origin", GDEXTENSION_VARIANT_TYPE_VECTOR3}, {"dir", GDEXTENSION_VARIANT_TYPE_VECTOR3}};
	const ParamSpec p_rig[] = {{"mesh_index", GDEXTENSION_VARIANT_TYPE_INT}, {"armature_index", GDEXTENSION_VARIANT_TYPE_INT}, {"falloff", GDEXTENSION_VARIANT_TYPE_FLOAT}};
	const ParamSpec p_ik[] = {{"armature_index", GDEXTENSION_VARIANT_TYPE_INT}, {"mode", GDEXTENSION_VARIANT_TYPE_INT}, {"chain", GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY}, {"target", GDEXTENSION_VARIANT_TYPE_VECTOR3}, {"pole", GDEXTENSION_VARIANT_TYPE_VECTOR3}, {"has_pole", GDEXTENSION_VARIANT_TYPE_BOOL}, {"iterations", GDEXTENSION_VARIANT_TYPE_INT}, {"weight", GDEXTENSION_VARIANT_TYPE_FLOAT}};
	const ParamSpec p_deform[] = {{"mesh_index", GDEXTENSION_VARIANT_TYPE_INT}, {"armature_index", GDEXTENSION_VARIANT_TYPE_INT}, {"clip_index", GDEXTENSION_VARIANT_TYPE_INT}, {"time", GDEXTENSION_VARIANT_TYPE_FLOAT}, {"skin_mode", GDEXTENSION_VARIANT_TYPE_INT}, {"dq_blend", GDEXTENSION_VARIANT_TYPE_FLOAT}};
	const ParamSpec p_bones_pose[] = {{"armature_index", GDEXTENSION_VARIANT_TYPE_INT}, {"clip_index", GDEXTENSION_VARIANT_TYPE_INT}, {"time", GDEXTENSION_VARIANT_TYPE_FLOAT}};
	const ParamSpec p_add_bone[] = {{"armature_index", GDEXTENSION_VARIANT_TYPE_INT}, {"name", GDEXTENSION_VARIANT_TYPE_STRING}, {"parent_bone", GDEXTENSION_VARIANT_TYPE_INT}, {"pos", GDEXTENSION_VARIANT_TYPE_VECTOR3}, {"euler_deg", GDEXTENSION_VARIANT_TYPE_VECTOR3}, {"length", GDEXTENSION_VARIANT_TYPE_FLOAT}};
	const ParamSpec p_create_clip[] = {{"name", GDEXTENSION_VARIANT_TYPE_STRING}, {"loop", GDEXTENSION_VARIANT_TYPE_BOOL}};
	const ParamSpec p_key_v3[] = {{"clip_index", GDEXTENSION_VARIANT_TYPE_INT}, {"bone_name", GDEXTENSION_VARIANT_TYPE_STRING}, {"time", GDEXTENSION_VARIANT_TYPE_FLOAT}, {"value", GDEXTENSION_VARIANT_TYPE_VECTOR3}, {"interp", GDEXTENSION_VARIANT_TYPE_INT}};
	const ParamSpec p_sk_w[] = {{"mesh_index", GDEXTENSION_VARIANT_TYPE_INT}, {"key_index", GDEXTENSION_VARIANT_TYPE_INT}, {"weight", GDEXTENSION_VARIANT_TYPE_FLOAT}};
	const ParamSpec p_create_m[] = {{"positions", GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY}, {"uvs", GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR2_ARRAY}, {"quad_indices", GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY}, {"tri_indices", GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY}};
	const ParamSpec p_commit[] = {{"handle", GDEXTENSION_VARIANT_TYPE_INT}, {"mesh_index", GDEXTENSION_VARIANT_TYPE_INT}};
	const ParamSpec p_solid[] = {{"handle", GDEXTENSION_VARIANT_TYPE_INT}, {"smooth", GDEXTENSION_VARIANT_TYPE_BOOL}, {"crease_deg", GDEXTENSION_VARIANT_TYPE_FLOAT}};
	const ParamSpec p_extrude[] = {{"handle", GDEXTENSION_VARIANT_TYPE_INT}, {"face_indices", GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY}, {"distance", GDEXTENSION_VARIANT_TYPE_FLOAT}};
	const ParamSpec p_inset[] = {{"handle", GDEXTENSION_VARIANT_TYPE_INT}, {"face_indices", GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY}, {"thickness", GDEXTENSION_VARIANT_TYPE_FLOAT}, {"depth", GDEXTENSION_VARIANT_TYPE_FLOAT}};
	const ParamSpec p_bevel[] = {{"handle", GDEXTENSION_VARIANT_TYPE_INT}, {"face_indices", GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY}, {"width", GDEXTENSION_VARIANT_TYPE_FLOAT}, {"segments", GDEXTENSION_VARIANT_TYPE_INT}};
	const ParamSpec p_loop[] = {{"handle", GDEXTENSION_VARIANT_TYPE_INT}, {"edge_v0", GDEXTENSION_VARIANT_TYPE_INT}, {"edge_v1", GDEXTENSION_VARIANT_TYPE_INT}, {"cuts", GDEXTENSION_VARIANT_TYPE_INT}};
	const ParamSpec p_bridge[] = {{"handle", GDEXTENSION_VARIANT_TYPE_INT}, {"loop_a", GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY}, {"loop_b", GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY}, {"twist", GDEXTENSION_VARIANT_TYPE_INT}};
	const ParamSpec p_subdiv[] = {{"handle", GDEXTENSION_VARIANT_TYPE_INT}, {"levels", GDEXTENSION_VARIANT_TYPE_INT}};
	const ParamSpec p_weld[] = {{"handle", GDEXTENSION_VARIANT_TYPE_INT}, {"threshold", GDEXTENSION_VARIANT_TYPE_FLOAT}};
	const ParamSpec p_mirror[] = {{"handle", GDEXTENSION_VARIANT_TYPE_INT}, {"axis_mask", GDEXTENSION_VARIANT_TYPE_INT}, {"merge_threshold", GDEXTENSION_VARIANT_TYPE_FLOAT}};
	const ParamSpec p_smooth_h[] = {{"handle", GDEXTENSION_VARIANT_TYPE_INT}, {"factor", GDEXTENSION_VARIANT_TYPE_FLOAT}, {"iterations", GDEXTENSION_VARIANT_TYPE_INT}};
	const ParamSpec p_remesh[] = {{"handle", GDEXTENSION_VARIANT_TYPE_INT}, {"voxel_size", GDEXTENSION_VARIANT_TYPE_FLOAT}};
	const ParamSpec p_sculpt[] = {{"handle", GDEXTENSION_VARIANT_TYPE_INT}, {"brush_mode", GDEXTENSION_VARIANT_TYPE_INT}, {"local_hit", GDEXTENSION_VARIANT_TYPE_VECTOR3}, {"local_normal", GDEXTENSION_VARIANT_TYPE_VECTOR3}, {"local_delta", GDEXTENSION_VARIANT_TYPE_VECTOR3}, {"radius", GDEXTENSION_VARIANT_TYPE_FLOAT}, {"strength", GDEXTENSION_VARIANT_TYPE_FLOAT}};
	const ParamSpec p_sculpt_sym[] = {{"handle", GDEXTENSION_VARIANT_TYPE_INT}, {"brush_mode", GDEXTENSION_VARIANT_TYPE_INT}, {"local_hit", GDEXTENSION_VARIANT_TYPE_VECTOR3}, {"local_normal", GDEXTENSION_VARIANT_TYPE_VECTOR3}, {"local_delta", GDEXTENSION_VARIANT_TYPE_VECTOR3}, {"radius", GDEXTENSION_VARIANT_TYPE_FLOAT}, {"strength", GDEXTENSION_VARIANT_TYPE_FLOAT}, {"sym_x", GDEXTENSION_VARIANT_TYPE_BOOL}, {"sym_y", GDEXTENSION_VARIANT_TYPE_BOOL}, {"sym_z", GDEXTENSION_VARIANT_TYPE_BOOL}, {"invert", GDEXTENSION_VARIANT_TYPE_BOOL}};
	const ParamSpec p_png[] = {{"width", GDEXTENSION_VARIANT_TYPE_INT}, {"height", GDEXTENSION_VARIANT_TYPE_INT}, {"rgba", GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY}};

	bind_method("version", m_version, GDEXTENSION_VARIANT_TYPE_STRING, nullptr, 0);
	bind_method("clear", m_clear, GDEXTENSION_VARIANT_TYPE_NIL, nullptr, 0);
	bind_method("update", m_update, GDEXTENSION_VARIANT_TYPE_NIL, nullptr, 0);
	bind_method("add_plane", m_add_plane, GDEXTENSION_VARIANT_TYPE_INT, p_name_size, 2);
	bind_method("add_cube", m_add_cube, GDEXTENSION_VARIANT_TYPE_INT, p_name_size, 2);
	bind_method("add_sphere", m_add_sphere, GDEXTENSION_VARIANT_TYPE_INT, p_sphere, 4);
	bind_method("import_file", m_import_file, GDEXTENSION_VARIANT_TYPE_BOOL, p_file, 2);
	bind_method("export_file", m_export_file, GDEXTENSION_VARIANT_TYPE_BOOL, p_file, 2);
	bind_method("import_bytes", m_import_bytes, GDEXTENSION_VARIANT_TYPE_BOOL, p_imp_b, 2);
	bind_method("export_bytes", m_export_bytes, GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY, p_fmt, 1);
	bind_method("get_mesh_count", m_mesh_count, GDEXTENSION_VARIANT_TYPE_INT, nullptr, 0);
	bind_method("get_armature_count", m_armature_count, GDEXTENSION_VARIANT_TYPE_INT, nullptr, 0);
	bind_method("get_clip_count", m_clip_count, GDEXTENSION_VARIANT_TYPE_INT, nullptr, 0);
	bind_method("get_object_count", m_object_count, GDEXTENSION_VARIANT_TYPE_INT, nullptr, 0);
	bind_method("get_clip_duration", m_clip_duration, GDEXTENSION_VARIANT_TYPE_FLOAT, p_idx, 1);
	bind_method("get_mesh_positions", m_get_mesh_positions, GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY, p_idx, 1);
	bind_method("get_mesh_normals", m_get_mesh_normals, GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY, p_idx, 1);
	bind_method("get_mesh_uvs", m_get_mesh_uvs, GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR2_ARRAY, p_idx, 1);
	bind_method("get_mesh_indices", m_get_mesh_indices, GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY, p_idx, 1);
	bind_method("optimize_mesh", m_optimize_mesh, GDEXTENSION_VARIANT_TYPE_BOOL, p_idx, 1);
	bind_method("simplify_mesh", m_simplify_mesh, GDEXTENSION_VARIANT_TYPE_BOOL, p_simp, 3);
	bind_method("spatial_sort_mesh", m_spatial_sort_mesh, GDEXTENSION_VARIANT_TYPE_BOOL, p_idx, 1);
	bind_method("raycast_mesh", m_raycast_mesh, GDEXTENSION_VARIANT_TYPE_PACKED_FLOAT32_ARRAY, p_ray, 3);

	bind_method("create_armature", m_create_armature, GDEXTENSION_VARIANT_TYPE_INT, p_str, 1);
	bind_method("add_bone", m_add_bone, GDEXTENSION_VARIANT_TYPE_BOOL, p_add_bone, 6);
	bind_method("finalize_armature", m_finalize_armature, GDEXTENSION_VARIANT_TYPE_BOOL, p_idx, 1);
	bind_method("create_clip", m_create_clip, GDEXTENSION_VARIANT_TYPE_INT, p_create_clip, 2);
	bind_method("add_key_pos", m_add_key_pos, GDEXTENSION_VARIANT_TYPE_BOOL, p_key_v3, 5);
	bind_method("add_key_rot", m_add_key_rot, GDEXTENSION_VARIANT_TYPE_BOOL, p_key_v3, 5);
	bind_method("add_key_scale", m_add_key_scale, GDEXTENSION_VARIANT_TYPE_BOOL, p_key_v3, 5);
	bind_method("get_shape_key_count", m_shape_key_count, GDEXTENSION_VARIANT_TYPE_INT, p_idx, 1);
	bind_method("set_shape_key_weight", m_set_shape_key_weight, GDEXTENSION_VARIANT_TYPE_BOOL, p_sk_w, 3);
	bind_method("eval_shape_key_positions", m_eval_shape_key_positions, GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY, p_idx, 1);

	bind_method("auto_rig_mesh", m_auto_rig_mesh, GDEXTENSION_VARIANT_TYPE_BOOL, p_rig, 3);
	bind_method("get_bone_count", m_bone_count, GDEXTENSION_VARIANT_TYPE_INT, p_idx, 1);
	bind_method("get_bone_names_csv", m_bone_names_csv, GDEXTENSION_VARIANT_TYPE_STRING, p_idx, 1);
	bind_method("set_ik_constraint", m_set_ik, GDEXTENSION_VARIANT_TYPE_BOOL, p_ik, 8);
	bind_method("clear_ik_constraints", m_clear_ik, GDEXTENSION_VARIANT_TYPE_NIL, p_idx, 1);
	bind_method("deform_positions", m_deform_positions, GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY, p_deform, 6);
	bind_method("deform_normals", m_deform_normals, GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY, p_deform, 6);
	bind_method("get_bone_world_origins", m_bone_world_origins, GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY, p_bones_pose, 3);

	bind_method("create_mesh", m_create_mesh, GDEXTENSION_VARIANT_TYPE_INT, p_create_m, 4);
	bind_method("destroy_mesh", m_destroy_mesh, GDEXTENSION_VARIANT_TYPE_NIL, p_idx, 1);
	bind_method("open_scene_mesh", m_open_scene_mesh, GDEXTENSION_VARIANT_TYPE_INT, p_idx, 1);
	bind_method("commit_handle", m_commit_handle, GDEXTENSION_VARIANT_TYPE_INT, p_commit, 2);
	bind_method("build_solid_vertices", m_build_solid_vertices, GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY, p_solid, 3);
	bind_method("build_solid_normals", m_build_solid_normals, GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY, p_solid, 3);
	bind_method("build_solid_uvs", m_build_solid_uvs, GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR2_ARRAY, p_solid, 3);
	bind_method("build_solid_indices", m_build_solid_indices, GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY, p_solid, 3);
	bind_method("build_wire_segments", m_build_wire_segments, GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY, p_idx, 1);
	bind_method("build_outline_normals", m_build_outline_normals, GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY, p_idx, 1);
	bind_method("get_handle_masks", m_get_handle_masks, GDEXTENSION_VARIANT_TYPE_PACKED_FLOAT32_ARRAY, p_idx, 1);
	bind_method("clear_handle_masks", m_clear_handle_masks, GDEXTENSION_VARIANT_TYPE_NIL, p_idx, 1);
	bind_method("raycast_handle", m_raycast_handle, GDEXTENSION_VARIANT_TYPE_PACKED_FLOAT32_ARRAY, p_ray, 3);

	bind_method("extrude_faces", m_extrude_faces, GDEXTENSION_VARIANT_TYPE_BOOL, p_extrude, 3);
	bind_method("inset_faces", m_inset_faces, GDEXTENSION_VARIANT_TYPE_BOOL, p_inset, 4);
	bind_method("bevel_faces", m_bevel_faces, GDEXTENSION_VARIANT_TYPE_BOOL, p_bevel, 4);
	bind_method("loop_cut", m_loop_cut, GDEXTENSION_VARIANT_TYPE_BOOL, p_loop, 4);
	bind_method("bridge_edge_loops", m_bridge_loops, GDEXTENSION_VARIANT_TYPE_BOOL, p_bridge, 4);
	bind_method("subdivide_catmull_clark", m_subdivide_cc, GDEXTENSION_VARIANT_TYPE_BOOL, p_subdiv, 2);
	bind_method("weld_vertices", m_weld_vertices, GDEXTENSION_VARIANT_TYPE_INT, p_weld, 2);
	bind_method("mirror_handle", m_mirror_handle, GDEXTENSION_VARIANT_TYPE_BOOL, p_mirror, 3);
	bind_method("smooth_handle", m_smooth_handle, GDEXTENSION_VARIANT_TYPE_BOOL, p_smooth_h, 3);
	bind_method("recalculate_normals", m_recalc_normals, GDEXTENSION_VARIANT_TYPE_BOOL, p_idx, 1);
	bind_method("flip_normals", m_flip_normals, GDEXTENSION_VARIANT_TYPE_BOOL, p_idx, 1);
	bind_method("remesh_voxel", m_remesh_voxel, GDEXTENSION_VARIANT_TYPE_BOOL, p_remesh, 2);
	bind_method("unwrap_uv", m_unwrap_uv, GDEXTENSION_VARIANT_TYPE_BOOL, p_idx, 1);
	bind_method("optimize_handle", m_optimize_handle, GDEXTENSION_VARIANT_TYPE_BOOL, p_idx, 1);
	bind_method("simplify_handle", m_simplify_handle, GDEXTENSION_VARIANT_TYPE_BOOL, p_simp, 3);

	bind_method("apply_sculpt_brush", m_apply_sculpt, GDEXTENSION_VARIANT_TYPE_BOOL, p_sculpt, 7);
	bind_method("sculpt_stroke", m_sculpt_stroke, GDEXTENSION_VARIANT_TYPE_BOOL, p_sculpt_sym, 11);
	bind_method("undo_handle", m_undo_handle, GDEXTENSION_VARIANT_TYPE_BOOL, p_idx, 1);
	bind_method("redo_handle", m_redo_handle, GDEXTENSION_VARIANT_TYPE_BOOL, p_idx, 1);
	bind_method("can_undo_handle", m_can_undo_handle, GDEXTENSION_VARIANT_TYPE_BOOL, p_idx, 1);
	bind_method("can_redo_handle", m_can_redo_handle, GDEXTENSION_VARIANT_TYPE_BOOL, p_idx, 1);

	bind_method("get_image_info", m_get_image_info, GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY, p_bytes, 1);
	bind_method("decode_image_rgba", m_decode_image_rgba, GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY, p_bytes, 1);
	bind_method("encode_png_rgba", m_encode_png_rgba, GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY, p_png, 3);
}

void initialize_level(void*, GDExtensionInitializationLevel level) {
	if (level == GDEXTENSION_INITIALIZATION_SCENE) register_engine_class();
}

void deinitialize_level(void*, GDExtensionInitializationLevel level) {
	if (level == GDEXTENSION_INITIALIZATION_SCENE && g_api.unregister_class) {
		StringNameBuf cls_sn; make_sn(cls_sn, k_class_name);
		g_api.unregister_class(g_api.library, &cls_sn);
		free_sn(cls_sn);
	}
}

} // namespace

extern "C" ENGINE_API GDExtensionBool engine_gdext_init(
	GDExtensionInterfaceGetProcAddress get_proc_address,
	GDExtensionClassLibraryPtr library,
	GDExtensionInitialization* r_initialization
) {
	if (!get_proc_address || !library || !r_initialization) return 0u;
	g_api.library = library;
	auto load = [get_proc_address](const char* name) { return get_proc_address(name); };

	g_api.register_class6 = reinterpret_cast<GDExtensionInterfaceClassdbRegisterExtensionClass6>(load("classdb_register_extension_class6"));
	g_api.unregister_class = reinterpret_cast<GDExtensionInterfaceClassdbUnregisterExtensionClass>(load("classdb_unregister_extension_class"));
	g_api.register_method = reinterpret_cast<GDExtensionInterfaceClassdbRegisterExtensionClassMethod>(load("classdb_register_extension_class_method"));
	g_api.construct_object3 = reinterpret_cast<GDExtensionInterfaceClassdbConstructObject3>(load("classdb_construct_object3"));
	g_api.object_set_instance = reinterpret_cast<GDExtensionInterfaceObjectSetInstance>(load("object_set_instance"));
	g_api.object_set_instance_binding = reinterpret_cast<GDExtensionInterfaceObjectSetInstanceBinding>(load("object_set_instance_binding"));

	g_api.variant_get_ptr_ctor = reinterpret_cast<GDExtensionInterfaceVariantGetPtrConstructor>(load("variant_get_ptr_constructor"));
	g_api.variant_get_ptr_dtor = reinterpret_cast<GDExtensionInterfaceVariantGetPtrDestructor>(load("variant_get_ptr_destructor"));
	g_api.get_variant_from_type = reinterpret_cast<GDExtensionInterfaceGetVariantFromTypeConstructor>(load("get_variant_from_type_constructor"));
	g_api.get_type_from_variant = reinterpret_cast<GDExtensionInterfaceGetVariantToTypeConstructor>(load("get_variant_to_type_constructor"));
	g_api.variant_get_type = reinterpret_cast<GDExtensionInterfaceVariantGetType>(load("variant_get_type"));
	g_api.variant_new_copy = reinterpret_cast<GDExtensionInterfaceVariantNewCopy>(load("variant_new_copy"));
	g_api.variant_destroy = reinterpret_cast<GDExtensionInterfaceVariantDestroy>(load("variant_destroy"));
	g_api.variant_call = reinterpret_cast<GDExtensionInterfaceVariantCall>(load("variant_call"));

	g_api.sn_new_latin1 = reinterpret_cast<GDExtensionInterfaceStringNameNewWithLatin1Chars>(load("string_name_new_with_latin1_chars"));
	g_api.str_new_utf8_len = reinterpret_cast<GDExtensionInterfaceStringNewWithUtf8CharsAndLen>(load("string_new_with_utf8_chars_and_len"));
	g_api.str_to_utf8 = reinterpret_cast<GDExtensionInterfaceStringToUtf8Chars>(load("string_to_utf8_chars"));

	g_api.pb_idx = reinterpret_cast<GDExtensionInterfacePackedByteArrayOperatorIndex>(load("packed_byte_array_operator_index"));
	g_api.pb_idx_const = reinterpret_cast<GDExtensionInterfacePackedByteArrayOperatorIndexConst>(load("packed_byte_array_operator_index_const"));
	g_api.pv3_idx = reinterpret_cast<GDExtensionInterfacePackedVector3ArrayOperatorIndex>(load("packed_vector3_array_operator_index"));
	g_api.pv3_idx_const = reinterpret_cast<GDExtensionInterfacePackedVector3ArrayOperatorIndexConst>(load("packed_vector3_array_operator_index_const"));
	g_api.pv2_idx = reinterpret_cast<GDExtensionInterfacePackedVector2ArrayOperatorIndex>(load("packed_vector2_array_operator_index"));
	g_api.pv2_idx_const = reinterpret_cast<GDExtensionInterfacePackedVector2ArrayOperatorIndexConst>(load("packed_vector2_array_operator_index_const"));
	g_api.pi32_idx = reinterpret_cast<GDExtensionInterfacePackedInt32ArrayOperatorIndex>(load("packed_int32_array_operator_index"));
	g_api.pi32_idx_const = reinterpret_cast<GDExtensionInterfacePackedInt32ArrayOperatorIndexConst>(load("packed_int32_array_operator_index_const"));
	g_api.pf32_idx = reinterpret_cast<GDExtensionInterfacePackedFloat32ArrayOperatorIndex>(load("packed_float32_array_operator_index"));

	if (!g_api.register_class6 || !g_api.register_method || !g_api.construct_object3
		|| !g_api.object_set_instance || !g_api.object_set_instance_binding
		|| !g_api.variant_get_ptr_dtor || !g_api.variant_get_type || !g_api.variant_call) {
		return 0u;
	}

	g_api.sn_dtor = g_api.variant_get_ptr_dtor(GDEXTENSION_VARIANT_TYPE_STRING_NAME);
	g_api.str_dtor = g_api.variant_get_ptr_dtor(GDEXTENSION_VARIANT_TYPE_STRING);

	r_initialization->minimum_initialization_level = GDEXTENSION_INITIALIZATION_SCENE;
	r_initialization->userdata = nullptr;
	r_initialization->initialize = initialize_level;
	r_initialization->deinitialize = deinitialize_level;
	return 1u;
}
