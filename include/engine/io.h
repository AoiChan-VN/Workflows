#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include "engine/scene.h"

namespace engine {

enum class Format : uint8_t {
	Auto = 0,
	Obj = 1,
	Gltf = 2,
	Glb = 3,
	Fbx = 4
};

struct IOResult {
	bool ok = false;
	std::string error;
};

struct ImageData {
	uint32_t width = 0u;
	uint32_t height = 0u;
	uint32_t channels = 4u;
	std::vector<uint8_t> rgba;
};

IOResult import_obj(const std::string& text, Scene& out);
IOResult export_obj(const Scene& scene, std::string& out_text);

IOResult import_gltf(const uint8_t* data, size_t size, Scene& out);
IOResult export_gltf(const Scene& scene, bool binary_glb, std::vector<uint8_t>& out_bytes);

IOResult import_fbx(const uint8_t* data, size_t size, Scene& out);
IOResult export_fbx(const Scene& scene, std::vector<uint8_t>& out_bytes);

IOResult import_memory(const uint8_t* data, size_t size, Format fmt, Scene& out);
IOResult export_memory(const Scene& scene, Format fmt, std::vector<uint8_t>& out_bytes);

IOResult import_file(const std::string& path, Scene& out, Format fmt = Format::Auto);
IOResult export_file(const std::string& path, const Scene& scene, Format fmt = Format::Auto);

IOResult decode_image(const uint8_t* data, size_t size, ImageData& out_img);
IOResult encode_png(const ImageData& img, std::vector<uint8_t>& out_bytes);

} // namespace engine
