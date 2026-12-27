#include "engine/anim.h"

#include <algorithm>
#include <cmath>

namespace engine {

namespace {

float hermite_scalar(float p0, float m0, float p1, float m1, float t, float dt) {
	const float t2 = t * t;
	const float t3 = t2 * t;
	return (2.0f * t3 - 3.0f * t2 + 1.0f) * p0
		+ (t3 - 2.0f * t2 + t) * (m0 * dt)
		+ (-2.0f * t3 + 3.0f * t2) * p1
		+ (t3 - t2) * (m1 * dt);
}

template <typename KeyT>
size_t find_interval(const std::vector<KeyT>& keys, float time) {
	size_t lo = 0;
	size_t hi = keys.size() - 1u;
	while (lo + 1u < hi) {
		const size_t mid = lo + (hi - lo) / 2u;
		if (keys[mid].time <= time) lo = mid;
		else hi = mid;
	}
	return lo;
}

} // namespace

void Channel::sort() {
	auto cmp = [](const auto& a, const auto& b) { return a.time < b.time; };
	std::sort(vec3_keys.begin(), vec3_keys.end(), cmp);
	std::sort(quat_keys.begin(), quat_keys.end(), cmp);
	std::sort(float_keys.begin(), float_keys.end(), cmp);
}

Vec3 Channel::sample_vec3(float time, const Vec3& fallback) const {
	if (vec3_keys.empty()) return fallback;
	if (vec3_keys.size() == 1u || time <= vec3_keys.front().time) return vec3_keys.front().value;
	if (time >= vec3_keys.back().time) return vec3_keys.back().value;

	const size_t i = find_interval(vec3_keys, time);
	const KeyVec3& k0 = vec3_keys[i];
	const KeyVec3& k1 = vec3_keys[i + 1u];
	if (interp == Interpolation::Step) return k0.value;

	const float dt = std::max(k1.time - k0.time, k_eps);
	const float u = clampf((time - k0.time) / dt, 0.0f, 1.0f);
	if (interp == Interpolation::Cubic) {
		return Vec3(
			hermite_scalar(k0.value.x, k0.out_tangent.x, k1.value.x, k1.in_tangent.x, u, dt),
			hermite_scalar(k0.value.y, k0.out_tangent.y, k1.value.y, k1.in_tangent.y, u, dt),
			hermite_scalar(k0.value.z, k0.out_tangent.z, k1.value.z, k1.in_tangent.z, u, dt)
		);
	}
	return lerp(k0.value, k1.value, u);
}

Quat Channel::sample_quat(float time, const Quat& fallback) const {
	if (quat_keys.empty()) return fallback;
	if (quat_keys.size() == 1u || time <= quat_keys.front().time) return quat_normalize(quat_keys.front().value);
	if (time >= quat_keys.back().time) return quat_normalize(quat_keys.back().value);

	const size_t i = find_interval(quat_keys, time);
	const KeyQuat& k0 = quat_keys[i];
	const KeyQuat& k1 = quat_keys[i + 1u];
	if (interp == Interpolation::Step) return quat_normalize(k0.value);

	const float dt = std::max(k1.time - k0.time, k_eps);
	const float u = clampf((time - k0.time) / dt, 0.0f, 1.0f);
	if (interp == Interpolation::Cubic) {
		return quat_normalize(Quat(
			hermite_scalar(k0.value.x, k0.out_tangent.x, k1.value.x, k1.in_tangent.x, u, dt),
			hermite_scalar(k0.value.y, k0.out_tangent.y, k1.value.y, k1.in_tangent.y, u, dt),
			hermite_scalar(k0.value.z, k0.out_tangent.z, k1.value.z, k1.in_tangent.z, u, dt),
			hermite_scalar(k0.value.w, k0.out_tangent.w, k1.value.w, k1.in_tangent.w, u, dt)
		));
	}
	return quat_slerp(k0.value, k1.value, u);
}

float Channel::sample_float(float time, float fallback) const {
	if (float_keys.empty()) return fallback;
	if (float_keys.size() == 1u || time <= float_keys.front().time) return float_keys.front().value;
	if (time >= float_keys.back().time) return float_keys.back().value;

	const size_t i = find_interval(float_keys, time);
	const KeyFloat& k0 = float_keys[i];
	const KeyFloat& k1 = float_keys[i + 1u];
	if (interp == Interpolation::Step) return k0.value;

	const float dt = std::max(k1.time - k0.time, k_eps);
	const float u = clampf((time - k0.time) / dt, 0.0f, 1.0f);
	if (interp == Interpolation::Cubic) {
		return hermite_scalar(k0.value, k0.out_tangent, k1.value, k1.in_tangent, u, dt);
	}
	return lerpf(k0.value, k1.value, u);
}

void Clip::sort_and_update_duration() {
	float max_t = 0.0f;
	for (Channel& ch : channels) {
		ch.sort();
		if (!ch.vec3_keys.empty()) max_t = std::max(max_t, ch.vec3_keys.back().time);
		if (!ch.quat_keys.empty()) max_t = std::max(max_t, ch.quat_keys.back().time);
		if (!ch.float_keys.empty()) max_t = std::max(max_t, ch.float_keys.back().time);
	}
	duration = max_t;
}

float Clip::wrap_time(float time) const {
	if (duration <= k_eps) return 0.0f;
	if (!loop) return clampf(time, 0.0f, duration);
	float t = std::fmod(time, duration);
	if (t < 0.0f) t += duration;
	return t;
}

} // namespace engine
