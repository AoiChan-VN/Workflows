#pragma once

#include <algorithm>
#include <cmath>

namespace studio {

constexpr float PI_F = 3.14159265358979f;

struct Vec2 {
	float x = 0.0f;
	float y = 0.0f;

	constexpr Vec2() = default;
	constexpr Vec2(float px, float py) : x(px), y(py) {}

	constexpr Vec2 operator+(const Vec2& o) const { return {x + o.x, y + o.y}; }
	constexpr Vec2 operator-(const Vec2& o) const { return {x - o.x, y - o.y}; }
	constexpr Vec2 operator*(float s) const { return {x * s, y * s}; }
	Vec2& operator+=(const Vec2& o) { x += o.x; y += o.y; return *this; }
	Vec2& operator/=(float s) { const float inv = 1.0f / s; x *= inv; y *= inv; return *this; }
};

struct Vec3 {
	float x = 0.0f;
	float y = 0.0f;
	float z = 0.0f;

	constexpr Vec3() = default;
	constexpr explicit Vec3(float v) : x(v), y(v), z(v) {}
	constexpr Vec3(float px, float py, float pz) : x(px), y(py), z(pz) {}

	constexpr Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
	constexpr Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
	constexpr Vec3 operator-() const { return {-x, -y, -z}; }
	constexpr Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
	constexpr Vec3 operator/(float s) const { const float inv = 1.0f / s; return {x * inv, y * inv, z * inv}; }
	Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
	Vec3& operator-=(const Vec3& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
	Vec3& operator*=(float s) { x *= s; y *= s; z *= s; return *this; }
	Vec3& operator/=(float s) { const float inv = 1.0f / s; x *= inv; y *= inv; z *= inv; return *this; }
};

inline constexpr float dot(const Vec3& a, const Vec3& b) {
	return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline constexpr Vec3 cross(const Vec3& a, const Vec3& b) {
	return {
		a.y * b.z - a.z * b.y,
		a.z * b.x - a.x * b.z,
		a.x * b.y - a.y * b.x
	};
}

inline float length(const Vec3& v) {
	return std::sqrt(dot(v, v));
}

inline Vec3 normalize_safe(const Vec3& v, const Vec3& fallback = Vec3(0.0f, 1.0f, 0.0f)) {
	const float lsq = dot(v, v);
	if (lsq <= 1e-10f) return fallback;
	return v / std::sqrt(lsq);
}

inline constexpr Vec3 lerp(const Vec3& a, const Vec3& b, float t) {
	return {
		a.x + (b.x - a.x) * t,
		a.y + (b.y - a.y) * t,
		a.z + (b.z - a.z) * t
	};
}

} // namespace studio
