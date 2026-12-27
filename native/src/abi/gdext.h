#pragma once

#include "gdextension_interface.h"
#include "core/math.h"

#include <cstdint>
#include <string>
#include <vector>

namespace gdext {

struct ParamSpec {
	const char* name;
	GDExtensionVariantType type;
};

using MethodHandler = void (*)(
	void* instance,
	const GDExtensionConstVariantPtr* args,
	GDExtensionInt arg_count,
	GDExtensionVariantPtr r_ret
);

bool init(GDExtensionInterfaceGetProcAddress get_proc_address, GDExtensionClassLibraryPtr library);
void register_class(
	const char* class_name,
	const char* parent_name,
	GDExtensionClassCreateInstance2 create_fn,
	GDExtensionClassFreeInstance free_fn
);
GDExtensionObjectPtr create_object(const char* parent_name, const char* class_name, void* cpp_instance);
void bind_method(
	const char* class_name,
	const char* method_name,
	MethodHandler handler,
	GDExtensionVariantType return_type,
	const ParamSpec* params,
	uint32_t param_count
);

// Variant readers
bool read_bool(GDExtensionConstVariantPtr v);
int64_t read_int(GDExtensionConstVariantPtr v);
float read_float(GDExtensionConstVariantPtr v);
studio::Vec3 read_vec3(GDExtensionConstVariantPtr v);
std::string read_string(GDExtensionConstVariantPtr v);
std::vector<studio::Vec3> read_packed_vec3(GDExtensionConstVariantPtr v);
std::vector<studio::Vec2> read_packed_vec2(GDExtensionConstVariantPtr v);
std::vector<int32_t> read_packed_i32(GDExtensionConstVariantPtr v);

// Variant writers
void write_bool(GDExtensionVariantPtr r_ret, bool val);
void write_int(GDExtensionVariantPtr r_ret, int64_t val);
void write_string(GDExtensionVariantPtr r_ret, const std::string& val);
void write_packed_vec3(GDExtensionVariantPtr r_ret, const std::vector<studio::Vec3>& val);
void write_packed_vec2(GDExtensionVariantPtr r_ret, const std::vector<studio::Vec2>& val);
void write_packed_i32(GDExtensionVariantPtr r_ret, const std::vector<int32_t>& val);
void write_packed_f32(GDExtensionVariantPtr r_ret, const std::vector<float>& val);

} // namespace gdext
