#include "abi/gdext.h"

#include <cstring>

namespace gdext {

namespace {

struct StringNameBuf { alignas(8) uint8_t data[16] = {}; };
struct StringBuf     { alignas(8) uint8_t data[16] = {}; };
struct VariantBuf    { alignas(8) uint8_t data[40] = {}; };
struct PackedBuf     { alignas(8) uint8_t data[32] = {}; };

struct ApiTable {
	GDExtensionClassLibraryPtr library = nullptr;
	GDExtensionInterfaceClassdbRegisterExtensionClass4 register_class4 = nullptr;
	GDExtensionInterfaceClassdbRegisterExtensionClassMethod register_method = nullptr;
	GDExtensionInterfaceClassdbConstructObject2 construct_object2 = nullptr;
	GDExtensionInterfaceClassdbConstructObject construct_object = nullptr;
	GDExtensionInterfaceObjectSetInstance object_set_instance = nullptr;
	GDExtensionInterfaceObjectSetInstanceBinding object_set_instance_binding = nullptr;

	GDExtensionInterfaceVariantGetPtrConstructor variant_get_ptr_ctor = nullptr;
	GDExtensionInterfaceVariantGetPtrDestructor variant_get_ptr_dtor = nullptr;
	GDExtensionInterfaceGetVariantFromTypeConstructor get_variant_from_type = nullptr;
	GDExtensionInterfaceGetVariantToTypeConstructor get_type_from_variant = nullptr;
	GDExtensionInterfaceVariantConstruct variant_construct = nullptr;
	GDExtensionInterfaceVariantNewCopy variant_new_copy = nullptr;
	GDExtensionInterfaceVariantDestroy variant_destroy = nullptr;
	GDExtensionInterfaceVariantCall variant_call = nullptr;

	GDExtensionInterfaceStringNameNewWithLatin1Chars sn_new_latin1 = nullptr;
	GDExtensionInterfaceStringNewWithUtf8CharsAndLen str_new_utf8_len = nullptr;
	GDExtensionInterfaceStringToUtf8Chars str_to_utf8 = nullptr;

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

ApiTable g_api;

const GDExtensionInstanceBindingCallbacks k_empty_binding_callbacks = {
	nullptr, nullptr, nullptr
};

void make_sn(StringNameBuf& out, const char* s) {
	g_api.sn_new_latin1(&out, s, false);
}

void free_sn(StringNameBuf& sn) {
	if (g_api.sn_dtor) g_api.sn_dtor(&sn);
}

void make_empty_str(StringBuf& out) {
	g_api.str_new_utf8_len(&out, "", 0);
}

void free_str(StringBuf& s) {
	if (g_api.str_dtor) g_api.str_dtor(&s);
}

void method_call_trampoline(
	void* method_userdata,
	GDExtensionClassInstancePtr p_instance,
	const GDExtensionConstVariantPtr* p_args,
	GDExtensionInt p_argument_count,
	GDExtensionVariantPtr r_return,
	GDExtensionCallError* r_error
) {
	if (r_error != nullptr) {
		r_error->error = GDEXTENSION_CALL_OK;
	}
	auto fn = reinterpret_cast<MethodHandler>(method_userdata);
	if (fn != nullptr && p_instance != nullptr) {
		fn(p_instance, p_args, p_argument_count, r_return);
	}
}

int64_t get_variant_array_size(GDExtensionConstVariantPtr v) {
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

bool prepare_packed_out(GDExtensionVariantType vtype, PackedBuf& out_buf, int64_t count) {
	GDExtensionPtrConstructor ctor = g_api.variant_get_ptr_ctor(vtype, 0);
	GDExtensionPtrDestructor dtor = g_api.variant_get_ptr_dtor(vtype);
	GDExtensionVariantFromTypeConstructorFunc to_var = g_api.get_variant_from_type(vtype);
	GDExtensionTypeFromVariantConstructorFunc from_var = g_api.get_type_from_variant(vtype);
	if (!ctor || !dtor || !to_var || !from_var) return false;

	ctor(&out_buf, nullptr);
	if (count <= 0) return true;

	VariantBuf tmp_var;
	to_var(&tmp_var, &out_buf);
	dtor(&out_buf);

	VariantBuf size_arg;
	auto int_to_var = g_api.get_variant_from_type(GDEXTENSION_VARIANT_TYPE_INT);
	int_to_var(&size_arg, &count);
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
	if (r_ret != nullptr && to_var != nullptr) {
		to_var(r_ret, &buf);
	}
	if (dtor != nullptr) dtor(&buf);
}

} // namespace

bool init(GDExtensionInterfaceGetProcAddress get_proc_address, GDExtensionClassLibraryPtr library) {
	if (!get_proc_address || !library) return false;
	g_api.library = library;

	auto load = [get_proc_address](const char* name) {
		return get_proc_address(name);
	};

	g_api.register_class4 = reinterpret_cast<GDExtensionInterfaceClassdbRegisterExtensionClass4>(load("classdb_register_extension_class4"));
	g_api.register_method = reinterpret_cast<GDExtensionInterfaceClassdbRegisterExtensionClassMethod>(load("classdb_register_extension_class_method"));
	g_api.construct_object2 = reinterpret_cast<GDExtensionInterfaceClassdbConstructObject2>(load("classdb_construct_object2"));
	g_api.construct_object = reinterpret_cast<GDExtensionInterfaceClassdbConstructObject>(load("classdb_construct_object"));
	g_api.object_set_instance = reinterpret_cast<GDExtensionInterfaceObjectSetInstance>(load("object_set_instance"));
	g_api.object_set_instance_binding = reinterpret_cast<GDExtensionInterfaceObjectSetInstanceBinding>(load("object_set_instance_binding"));

	g_api.variant_get_ptr_ctor = reinterpret_cast<GDExtensionInterfaceVariantGetPtrConstructor>(load("variant_get_ptr_constructor"));
	g_api.variant_get_ptr_dtor = reinterpret_cast<GDExtensionInterfaceVariantGetPtrDestructor>(load("variant_get_ptr_destructor"));
	g_api.get_variant_from_type = reinterpret_cast<GDExtensionInterfaceGetVariantFromTypeConstructor>(load("get_variant_from_type_constructor"));
	g_api.get_type_from_variant = reinterpret_cast<GDExtensionInterfaceGetVariantToTypeConstructor>(load("get_variant_to_type_constructor"));
	g_api.variant_construct = reinterpret_cast<GDExtensionInterfaceVariantConstruct>(load("variant_construct"));
	g_api.variant_new_copy = reinterpret_cast<GDExtensionInterfaceVariantNewCopy>(load("variant_new_copy"));
	g_api.variant_destroy = reinterpret_cast<GDExtensionInterfaceVariantDestroy>(load("variant_destroy"));
	g_api.variant_call = reinterpret_cast<GDExtensionInterfaceVariantCall>(load("variant_call"));

	g_api.sn_new_latin1 = reinterpret_cast<GDExtensionInterfaceStringNameNewWithLatin1Chars>(load("string_name_new_with_latin1_chars"));
	g_api.str_new_utf8_len = reinterpret_cast<GDExtensionInterfaceStringNewWithUtf8CharsAndLen>(load("string_new_with_utf8_chars_and_len"));
	g_api.str_to_utf8 = reinterpret_cast<GDExtensionInterfaceStringToUtf8Chars>(load("string_to_utf8_chars"));

	g_api.pv3_idx = reinterpret_cast<GDExtensionInterfacePackedVector3ArrayOperatorIndex>(load("packed_vector3_array_operator_index"));
	g_api.pv3_idx_const = reinterpret_cast<GDExtensionInterfacePackedVector3ArrayOperatorIndexConst>(load("packed_vector3_array_operator_index_const"));
	g_api.pv2_idx = reinterpret_cast<GDExtensionInterfacePackedVector2ArrayOperatorIndex>(load("packed_vector2_array_operator_index"));
	g_api.pv2_idx_const = reinterpret_cast<GDExtensionInterfacePackedVector2ArrayOperatorIndexConst>(load("packed_vector2_array_operator_index_const"));
	g_api.pi32_idx = reinterpret_cast<GDExtensionInterfacePackedInt32ArrayOperatorIndex>(load("packed_int32_array_operator_index"));
	g_api.pi32_idx_const = reinterpret_cast<GDExtensionInterfacePackedInt32ArrayOperatorIndexConst>(load("packed_int32_array_operator_index_const"));
	g_api.pf32_idx = reinterpret_cast<GDExtensionInterfacePackedFloat32ArrayOperatorIndex>(load("packed_float32_array_operator_index"));

	g_api.sn_dtor = g_api.variant_get_ptr_dtor(GDEXTENSION_VARIANT_TYPE_STRING_NAME);
	g_api.str_dtor = g_api.variant_get_ptr_dtor(GDEXTENSION_VARIANT_TYPE_STRING);

	return g_api.register_class4 && g_api.register_method && g_api.object_set_instance && g_api.variant_call;
}

void register_class(
	const char* class_name,
	const char* parent_name,
	GDExtensionClassCreateInstance2 create_fn,
	GDExtensionClassFreeInstance free_fn
) {
	StringNameBuf cls_sn, par_sn;
	make_sn(cls_sn, class_name);
	make_sn(par_sn, parent_name);

	GDExtensionClassCreationInfo4 info{};
	info.is_exposed = 1;
	info.create_instance_func = create_fn;
	info.free_instance_func = free_fn;
	g_api.register_class4(g_api.library, &cls_sn, &par_sn, &info);

	free_sn(cls_sn);
	free_sn(par_sn);
}

GDExtensionObjectPtr create_object(const char* parent_name, const char* class_name, void* cpp_instance) {
	StringNameBuf par_sn, cls_sn;
	make_sn(par_sn, parent_name);
	make_sn(cls_sn, class_name);

	GDExtensionObjectPtr obj = g_api.construct_object2 ? g_api.construct_object2(&par_sn) : g_api.construct_object(&par_sn);
	if (obj != nullptr) {
		g_api.object_set_instance(obj, &cls_sn, cpp_instance);
		g_api.object_set_instance_binding(obj, g_api.library, cpp_instance, &k_empty_binding_callbacks);
	}
	free_sn(par_sn);
	free_sn(cls_sn);
	return obj;
}

void bind_method(
	const char* class_name,
	const char* method_name,
	MethodHandler handler,
	GDExtensionVariantType return_type,
	const ParamSpec* params,
	uint32_t param_count
) {
	StringNameBuf cls_sn, method_sn, empty_sn;
	make_sn(cls_sn, class_name);
	make_sn(method_sn, method_name);
	make_sn(empty_sn, "");

	StringBuf empty_str;
	make_empty_str(empty_str);

	StringNameBuf ret_name_sn;
	make_sn(ret_name_sn, "");
	GDExtensionPropertyInfo ret_info{};
	ret_info.type = return_type;
	ret_info.name = &ret_name_sn;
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

	GDExtensionClassMethodInfo minfo{};
	minfo.name = &method_sn;
	minfo.method_userdata = reinterpret_cast<void*>(handler);
	minfo.call_func = method_call_trampoline;
	minfo.ptrcall_func = nullptr;
	minfo.method_flags = GDEXTENSION_METHOD_FLAGS_DEFAULT;
	minfo.has_return_value = (return_type != GDEXTENSION_VARIANT_TYPE_NIL) ? 1 : 0;
	minfo.return_value_info = minfo.has_return_value ? &ret_info : nullptr;
	minfo.return_value_metadata = GDEXTENSION_METHOD_ARGUMENT_METADATA_NONE;
	minfo.argument_count = param_count;
	minfo.arguments_info = param_count > 0 ? arg_infos.data() : nullptr;
	minfo.arguments_metadata = param_count > 0 ? arg_meta.data() : nullptr;

	g_api.register_method(g_api.library, &cls_sn, &minfo);

	for (uint32_t i = 0; i < param_count; ++i) free_sn(arg_sns[i]);
	free_sn(ret_name_sn);
	free_str(empty_str);
	free_sn(empty_sn);
	free_sn(method_sn);
	free_sn(cls_sn);
}

bool read_bool(GDExtensionConstVariantPtr v) {
	uint8_t b = 0;
	auto fn = g_api.get_type_from_variant(GDEXTENSION_VARIANT_TYPE_BOOL);
	if (fn && v) fn(&b, const_cast<GDExtensionVariantPtr>(v));
	return b != 0;
}

int64_t read_int(GDExtensionConstVariantPtr v) {
	int64_t val = 0;
	auto fn = g_api.get_type_from_variant(GDEXTENSION_VARIANT_TYPE_INT);
	if (fn && v) fn(&val, const_cast<GDExtensionVariantPtr>(v));
	return val;
}

float read_float(GDExtensionConstVariantPtr v) {
	double val = 0.0;
	auto fn = g_api.get_type_from_variant(GDEXTENSION_VARIANT_TYPE_FLOAT);
	if (fn && v) fn(&val, const_cast<GDExtensionVariantPtr>(v));
	return static_cast<float>(val);
}

studio::Vec3 read_vec3(GDExtensionConstVariantPtr v) {
	studio::Vec3 val;
	auto fn = g_api.get_type_from_variant(GDEXTENSION_VARIANT_TYPE_VECTOR3);
	if (fn && v) fn(&val, const_cast<GDExtensionVariantPtr>(v));
	return val;
}

std::string read_string(GDExtensionConstVariantPtr v) {
	StringBuf sb;
	auto fn = g_api.get_type_from_variant(GDEXTENSION_VARIANT_TYPE_STRING);
	auto dtor = g_api.variant_get_ptr_dtor(GDEXTENSION_VARIANT_TYPE_STRING);
	if (!fn || !v) return {};
	fn(&sb, const_cast<GDExtensionVariantPtr>(v));
	const GDExtensionInt len = g_api.str_to_utf8(&sb, nullptr, 0);
	std::string out;
	if (len > 0) {
		out.resize(static_cast<size_t>(len));
		g_api.str_to_utf8(&sb, out.data(), len);
	}
	if (dtor) dtor(&sb);
	return out;
}

std::vector<studio::Vec3> read_packed_vec3(GDExtensionConstVariantPtr v) {
	std::vector<studio::Vec3> out;
	if (!v) return out;
	const int64_t n = get_variant_array_size(v);
	if (n <= 0) return out;
	PackedBuf pb;
	auto fn = g_api.get_type_from_variant(GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY);
	auto dtor = g_api.variant_get_ptr_dtor(GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY);
	fn(&pb, const_cast<GDExtensionVariantPtr>(v));
	out.resize(static_cast<size_t>(n));
	for (int64_t i = 0; i < n; ++i) {
		const void* elem = g_api.pv3_idx_const(&pb, i);
		std::memcpy(&out[static_cast<size_t>(i)], elem, sizeof(studio::Vec3));
	}
	if (dtor) dtor(&pb);
	return out;
}

std::vector<studio::Vec2> read_packed_vec2(GDExtensionConstVariantPtr v) {
	std::vector<studio::Vec2> out;
	if (!v) return out;
	const int64_t n = get_variant_array_size(v);
	if (n <= 0) return out;
	PackedBuf pb;
	auto fn = g_api.get_type_from_variant(GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR2_ARRAY);
	auto dtor = g_api.variant_get_ptr_dtor(GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR2_ARRAY);
	fn(&pb, const_cast<GDExtensionVariantPtr>(v));
	out.resize(static_cast<size_t>(n));
	for (int64_t i = 0; i < n; ++i) {
		const void* elem = g_api.pv2_idx_const(&pb, i);
		std::memcpy(&out[static_cast<size_t>(i)], elem, sizeof(studio::Vec2));
	}
	if (dtor) dtor(&pb);
	return out;
}

std::vector<int32_t> read_packed_i32(GDExtensionConstVariantPtr v) {
	std::vector<int32_t> out;
	if (!v) return out;
	const int64_t n = get_variant_array_size(v);
	if (n <= 0) return out;
	PackedBuf pb;
	auto fn = g_api.get_type_from_variant(GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY);
	auto dtor = g_api.variant_get_ptr_dtor(GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY);
	fn(&pb, const_cast<GDExtensionVariantPtr>(v));
	out.resize(static_cast<size_t>(n));
	for (int64_t i = 0; i < n; ++i) {
		const int32_t* elem = g_api.pi32_idx_const(&pb, i);
		out[static_cast<size_t>(i)] = *elem;
	}
	if (dtor) dtor(&pb);
	return out;
}

void write_bool(GDExtensionVariantPtr r_ret, bool val) {
	uint8_t b = val ? 1 : 0;
	auto fn = g_api.get_variant_from_type(GDEXTENSION_VARIANT_TYPE_BOOL);
	if (fn && r_ret) fn(r_ret, &b);
}

void write_int(GDExtensionVariantPtr r_ret, int64_t val) {
	auto fn = g_api.get_variant_from_type(GDEXTENSION_VARIANT_TYPE_INT);
	if (fn && r_ret) fn(r_ret, &val);
}

void write_string(GDExtensionVariantPtr r_ret, const std::string& val) {
	StringBuf sb;
	g_api.str_new_utf8_len(&sb, val.c_str(), static_cast<GDExtensionInt>(val.size()));
	auto fn = g_api.get_variant_from_type(GDEXTENSION_VARIANT_TYPE_STRING);
	auto dtor = g_api.variant_get_ptr_dtor(GDEXTENSION_VARIANT_TYPE_STRING);
	if (fn && r_ret) fn(r_ret, &sb);
	if (dtor) dtor(&sb);
}

void write_packed_vec3(GDExtensionVariantPtr r_ret, const std::vector<studio::Vec3>& val) {
	PackedBuf pb;
	const int64_t n = static_cast<int64_t>(val.size());
	if (!prepare_packed_out(GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY, pb, n)) return;
	for (int64_t i = 0; i < n; ++i) {
		void* dst = g_api.pv3_idx(&pb, i);
		std::memcpy(dst, &val[static_cast<size_t>(i)], sizeof(studio::Vec3));
	}
	finish_packed_out(GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR3_ARRAY, r_ret, pb);
}

void write_packed_vec2(GDExtensionVariantPtr r_ret, const std::vector<studio::Vec2>& val) {
	PackedBuf pb;
	const int64_t n = static_cast<int64_t>(val.size());
	if (!prepare_packed_out(GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR2_ARRAY, pb, n)) return;
	for (int64_t i = 0; i < n; ++i) {
		void* dst = g_api.pv2_idx(&pb, i);
		std::memcpy(dst, &val[static_cast<size_t>(i)], sizeof(studio::Vec2));
	}
	finish_packed_out(GDEXTENSION_VARIANT_TYPE_PACKED_VECTOR2_ARRAY, r_ret, pb);
}

void write_packed_i32(GDExtensionVariantPtr r_ret, const std::vector<int32_t>& val) {
	PackedBuf pb;
	const int64_t n = static_cast<int64_t>(val.size());
	if (!prepare_packed_out(GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY, pb, n)) return;
	for (int64_t i = 0; i < n; ++i) {
		int32_t* dst = g_api.pi32_idx(&pb, i);
		*dst = val[static_cast<size_t>(i)];
	}
	finish_packed_out(GDEXTENSION_VARIANT_TYPE_PACKED_INT32_ARRAY, r_ret, pb);
}

void write_packed_f32(GDExtensionVariantPtr r_ret, const std::vector<float>& val) {
	PackedBuf pb;
	const int64_t n = static_cast<int64_t>(val.size());
	if (!prepare_packed_out(GDEXTENSION_VARIANT_TYPE_PACKED_FLOAT32_ARRAY, pb, n)) return;
	for (int64_t i = 0; i < n; ++i) {
		float* dst = g_api.pf32_idx(&pb, i);
		*dst = val[static_cast<size_t>(i)];
	}
	finish_packed_out(GDEXTENSION_VARIANT_TYPE_PACKED_FLOAT32_ARRAY, r_ret, pb);
}

} // namespace gdext
