#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include "engine/math.h"

namespace engine {

enum class Interpolation : uint8_t {
	Step = 0,
	Linear = 1,
	Cubic = 2
};

enum class ChannelPath : uint8_t {
	Translation = 0,
	Rotation = 1,
	Scale = 2,
	Weight = 3
};

struct KeyVec3 {
	float time = 0.0f;
	Vec3 value;
	Vec3 in_tangent;
	Vec3 out_tangent;
};

struct KeyQuat {
	float time = 0.0f;
	Quat value;
	Quat in_tangent = Quat(0.0f, 0.0f, 0.0f, 0.0f);
	Quat out_tangent = Quat(0.0f, 0.0f, 0.0f, 0.0f);
};

struct KeyFloat {
	float time = 0.0f;
	float value = 0.0f;
	float in_tangent = 0.0f;
	float out_tangent = 0.0f;
};

struct Channel {
	std::string target;
	ChannelPath path = ChannelPath::Translation;
	Interpolation interp = Interpolation::Linear;
	std::vector<KeyVec3> vec3_keys;
	std::vector<KeyQuat> quat_keys;
	std::vector<KeyFloat> float_keys;

	void sort();
	Vec3 sample_vec3(float time, const Vec3& fallback = Vec3()) const;
	Quat sample_quat(float time, const Quat& fallback = Quat::identity()) const;
	float sample_float(float time, float fallback = 0.0f) const;
};

struct Clip {
	std::string name;
	float duration = 0.0f;
	bool loop = true;
	std::vector<Channel> channels;

	void sort_and_update_duration();
	float wrap_time(float time) const;
};

struct Layer {
	uint32_t clip_index = 0u;
	float time = 0.0f;
	float weight = 1.0f;
	bool additive = false;
};

} // namespace engine
