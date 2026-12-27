#pragma once

#include <cmath>
#include <cstdint>

namespace engine {

constexpr float k_pi = 3.14159265358979323846f;
constexpr float k_eps = 1e-6f;

struct Vec2 {
	float x = 0.0f;
	float y = 0.0f;
	Vec2() = default;
	Vec2(float x_, float y_) : x(x_), y(y_) {}
	Vec2 operator+(const Vec2& o) const { return Vec2(x + o.x, y + o.y); }
	Vec2 operator-(const Vec2& o) const { return Vec2(x - o.x, y - o.y); }
	Vec2 operator*(float s) const { return Vec2(x * s, y * s); }
};

struct Vec3 {
	float x = 0.0f;
	float y = 0.0f;
	float z = 0.0f;
	Vec3() = default;
	Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
	Vec3 operator+(const Vec3& o) const { return Vec3(x + o.x, y + o.y, z + o.z); }
	Vec3 operator-(const Vec3& o) const { return Vec3(x - o.x, y - o.y, z - o.z); }
	Vec3 operator-() const { return Vec3(-x, -y, -z); }
	Vec3 operator*(float s) const { return Vec3(x * s, y * s, z * s); }
	Vec3 operator*(const Vec3& o) const { return Vec3(x * o.x, y * o.y, z * o.z); }
	Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
	Vec3& operator-=(const Vec3& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
};

struct Vec4 {
	float x = 0.0f;
	float y = 0.0f;
	float z = 0.0f;
	float w = 1.0f;
	Vec4() = default;
	Vec4(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_) {}
};

struct Quat {
	float x = 0.0f;
	float y = 0.0f;
	float z = 0.0f;
	float w = 1.0f;
	Quat() = default;
	Quat(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_) {}
	static Quat identity() { return Quat(0.0f, 0.0f, 0.0f, 1.0f); }
};

struct DualQuat {
	Quat real = Quat(0.0f, 0.0f, 0.0f, 1.0f);
	Quat dual = Quat(0.0f, 0.0f, 0.0f, 0.0f);
	static DualQuat identity() { return DualQuat{}; }
};

// Column-major 4x4 matrix (OpenGL / Vulkan / glTF / Godot standard)
struct Mat4 {
	float m[16] = {
		1.0f, 0.0f, 0.0f, 0.0f,
		0.0f, 1.0f, 0.0f, 0.0f,
		0.0f, 0.0f, 1.0f, 0.0f,
		0.0f, 0.0f, 0.0f, 1.0f
	};
	static Mat4 identity() { return Mat4{}; }
	float& at(int col, int row) { return m[col * 4 + row]; }
	float at(int col, int row) const { return m[col * 4 + row]; }
};

struct Transform {
	Vec3 position;
	Quat rotation;
	Vec3 scale = Vec3(1.0f, 1.0f, 1.0f);
	static Transform identity() { return Transform{}; }
};

float clampf(float v, float lo, float hi);
float lerpf(float a, float b, float t);
Vec3 lerp(const Vec3& a, const Vec3& b, float t);
float dot(const Vec3& a, const Vec3& b);
Vec3 cross(const Vec3& a, const Vec3& b);
float length_sq(const Vec3& v);
float length(const Vec3& v);
Vec3 normalize_safe(const Vec3& v, const Vec3& fallback = Vec3(0.0f, 1.0f, 0.0f));
float angle_between(const Vec3& a, const Vec3& b);

float quat_dot(const Quat& a, const Quat& b);
Quat quat_normalize(const Quat& q);
Quat quat_conjugate(const Quat& q);
Quat quat_mul(const Quat& a, const Quat& b);
Vec3 quat_rotate(const Quat& q, const Vec3& v);
Quat quat_from_axis_angle(const Vec3& axis, float radians);
Quat quat_from_euler_xyz(const Vec3& euler_rad);
Vec3 quat_to_euler_xyz(const Quat& q);
Quat quat_from_to(const Vec3& from_dir, const Vec3& to_dir);
Quat quat_slerp(const Quat& a, const Quat& b, float t);
Quat quat_from_mat4(const Mat4& mat);

Mat4 mat4_mul(const Mat4& a, const Mat4& b);
Mat4 mat4_from_transform(const Transform& tf);
Mat4 mat4_inverse(const Mat4& mat);
Vec3 mat4_transform_point(const Mat4& mat, const Vec3& p);
Vec3 mat4_transform_vector(const Mat4& mat, const Vec3& v);
Vec3 mat4_get_translation(const Mat4& mat);
Transform mat4_to_transform(const Mat4& mat);

DualQuat dual_quat_from_mat4(const Mat4& mat);
Vec3 dual_quat_transform_point(const DualQuat& dq, const Vec3& p);
Vec3 dual_quat_transform_vector(const DualQuat& dq, const Vec3& v);

Transform transform_mul(const Transform& parent, const Transform& local);
Transform transform_lerp(const Transform& a, const Transform& b, float t);

} // namespace engine
