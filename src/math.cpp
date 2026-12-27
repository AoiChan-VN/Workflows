#include "engine/math.h"

#include <algorithm>
#include <cmath>

namespace engine {

float clampf(float v, float lo, float hi) {
	return std::clamp(v, lo, hi);
}

float lerpf(float a, float b, float t) {
	return a + (b - a) * t;
}

Vec3 lerp(const Vec3& a, const Vec3& b, float t) {
	return Vec3(lerpf(a.x, b.x, t), lerpf(a.y, b.y, t), lerpf(a.z, b.z, t));
}

float dot(const Vec3& a, const Vec3& b) {
	return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 cross(const Vec3& a, const Vec3& b) {
	return Vec3(
		a.y * b.z - a.z * b.y,
		a.z * b.x - a.x * b.z,
		a.x * b.y - a.y * b.x
	);
}

float length_sq(const Vec3& v) {
	return dot(v, v);
}

float length(const Vec3& v) {
	return std::sqrt(length_sq(v));
}

Vec3 normalize_safe(const Vec3& v, const Vec3& fallback) {
	const float ls = length_sq(v);
	if (ls <= k_eps * k_eps || !std::isfinite(ls)) return fallback;
	const float inv = 1.0f / std::sqrt(ls);
	return Vec3(v.x * inv, v.y * inv, v.z * inv);
}

float angle_between(const Vec3& a, const Vec3& b) {
	const Vec3 na = normalize_safe(a);
	const Vec3 nb = normalize_safe(b);
	return std::acos(clampf(dot(na, nb), -1.0f, 1.0f));
}

float quat_dot(const Quat& a, const Quat& b) {
	return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

Quat quat_normalize(const Quat& q) {
	const float ls = quat_dot(q, q);
	if (ls <= k_eps * k_eps || !std::isfinite(ls)) return Quat::identity();
	const float inv = 1.0f / std::sqrt(ls);
	return Quat(q.x * inv, q.y * inv, q.z * inv, q.w * inv);
}

Quat quat_conjugate(const Quat& q) {
	return Quat(-q.x, -q.y, -q.z, q.w);
}

Quat quat_mul(const Quat& a, const Quat& b) {
	return Quat(
		a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
		a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
		a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
		a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z
	);
}

Vec3 quat_rotate(const Quat& q, const Vec3& v) {
	const Vec3 u(q.x, q.y, q.z);
	const Vec3 t = cross(u, v) * 2.0f;
	return v + t * q.w + cross(u, t);
}

Quat quat_from_axis_angle(const Vec3& axis, float radians) {
	const Vec3 na = normalize_safe(axis, Vec3(0.0f, 1.0f, 0.0f));
	const float half = radians * 0.5f;
	const float s = std::sin(half);
	return quat_normalize(Quat(na.x * s, na.y * s, na.z * s, std::cos(half)));
}

Quat quat_from_euler_xyz(const Vec3& e) {
	const Quat qx = quat_from_axis_angle(Vec3(1.0f, 0.0f, 0.0f), e.x);
	const Quat qy = quat_from_axis_angle(Vec3(0.0f, 1.0f, 0.0f), e.y);
	const Quat qz = quat_from_axis_angle(Vec3(0.0f, 0.0f, 1.0f), e.z);
	return quat_normalize(quat_mul(qz, quat_mul(qy, qx)));
}

Vec3 quat_to_euler_xyz(const Quat& q_in) {
	const Quat q = quat_normalize(q_in);
	const float sinr_cosp = 2.0f * (q.w * q.x + q.y * q.z);
	const float cosr_cosp = 1.0f - 2.0f * (q.x * q.x + q.y * q.y);
	const float roll = std::atan2(sinr_cosp, cosr_cosp);

	const float sinp = clampf(2.0f * (q.w * q.y - q.z * q.x), -1.0f, 1.0f);
	const float pitch = std::asin(sinp);

	const float siny_cosp = 2.0f * (q.w * q.z + q.x * q.y);
	const float cosy_cosp = 1.0f - 2.0f * (q.y * q.y + q.z * q.z);
	const float yaw = std::atan2(siny_cosp, cosy_cosp);
	return Vec3(roll, pitch, yaw);
}

Quat quat_from_to(const Vec3& from_dir, const Vec3& to_dir) {
	const Vec3 f = normalize_safe(from_dir);
	const Vec3 t = normalize_safe(to_dir);
	const float d = clampf(dot(f, t), -1.0f, 1.0f);
	if (d > 1.0f - 1e-6f) {
		return Quat::identity();
	}
	if (d < -1.0f + 1e-6f) {
		Vec3 ortho = cross(Vec3(1.0f, 0.0f, 0.0f), f);
		if (length_sq(ortho) < 1e-6f) {
			ortho = cross(Vec3(0.0f, 1.0f, 0.0f), f);
		}
		return quat_from_axis_angle(ortho, k_pi);
	}
	const Vec3 c = cross(f, t);
	return quat_normalize(Quat(c.x, c.y, c.z, 1.0f + d));
}

Quat quat_slerp(const Quat& a_in, const Quat& b_in, float t_in) {
	const float t = clampf(t_in, 0.0f, 1.0f);
	const Quat a = quat_normalize(a_in);
	Quat b = quat_normalize(b_in);
	float d = quat_dot(a, b);
	if (d < 0.0f) {
		b = Quat(-b.x, -b.y, -b.z, -b.w);
		d = -d;
	}
	d = clampf(d, 0.0f, 1.0f);
	if (d > 0.9995f) {
		return quat_normalize(Quat(
			lerpf(a.x, b.x, t),
			lerpf(a.y, b.y, t),
			lerpf(a.z, b.z, t),
			lerpf(a.w, b.w, t)
		));
	}
	const float theta = std::acos(d);
	const float sin_theta = std::sin(theta);
	if (sin_theta < k_eps) return a;
	const float w0 = std::sin((1.0f - t) * theta) / sin_theta;
	const float w1 = std::sin(t * theta) / sin_theta;
	return quat_normalize(Quat(
		a.x * w0 + b.x * w1,
		a.y * w0 + b.y * w1,
		a.z * w0 + b.z * w1,
		a.w * w0 + b.w * w1
	));
}

Quat quat_from_mat4(const Mat4& mat) {
	Vec3 x = normalize_safe(Vec3(mat.at(0, 0), mat.at(0, 1), mat.at(0, 2)), Vec3(1.0f, 0.0f, 0.0f));
	Vec3 y = normalize_safe(Vec3(mat.at(1, 0), mat.at(1, 1), mat.at(1, 2)), Vec3(0.0f, 1.0f, 0.0f));
	Vec3 z = normalize_safe(Vec3(mat.at(2, 0), mat.at(2, 1), mat.at(2, 2)), Vec3(0.0f, 0.0f, 1.0f));

	const float m00 = x.x, m10 = x.y, m20 = x.z;
	const float m01 = y.x, m11 = y.y, m21 = y.z;
	const float m02 = z.x, m12 = z.y, m22 = z.z;

	const float trace = m00 + m11 + m22;
	Quat q;
	if (trace > 0.0f) {
		const float s = 0.5f / std::sqrt(trace + 1.0f);
		q.w = 0.25f / s;
		q.x = (m21 - m12) * s;
		q.y = (m02 - m20) * s;
		q.z = (m10 - m01) * s;
	} else if (m00 > m11 && m00 > m22) {
		const float s = 2.0f * std::sqrt(std::max(1.0f + m00 - m11 - m22, k_eps));
		q.w = (m21 - m12) / s;
		q.x = 0.25f * s;
		q.y = (m01 + m10) / s;
		q.z = (m02 + m20) / s;
	} else if (m11 > m22) {
		const float s = 2.0f * std::sqrt(std::max(1.0f + m11 - m00 - m22, k_eps));
		q.w = (m02 - m20) / s;
		q.x = (m01 + m10) / s;
		q.y = 0.25f * s;
		q.z = (m12 + m21) / s;
	} else {
		const float s = 2.0f * std::sqrt(std::max(1.0f + m22 - m00 - m11, k_eps));
		q.w = (m10 - m01) / s;
		q.x = (m02 + m20) / s;
		q.y = (m12 + m21) / s;
		q.z = 0.25f * s;
	}
	return quat_normalize(q);
}

Mat4 mat4_mul(const Mat4& a, const Mat4& b) {
	Mat4 r;
	for (int col = 0; col < 4; ++col) {
		for (int row = 0; row < 4; ++row) {
			r.at(col, row) =
				a.at(0, row) * b.at(col, 0) +
				a.at(1, row) * b.at(col, 1) +
				a.at(2, row) * b.at(col, 2) +
				a.at(3, row) * b.at(col, 3);
		}
	}
	return r;
}

Mat4 mat4_from_transform(const Transform& tf) {
	const Quat q = quat_normalize(tf.rotation);
	const float xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z;
	const float xy = q.x * q.y, xz = q.x * q.z, yz = q.y * q.z;
	const float wx = q.w * q.x, wy = q.w * q.y, wz = q.w * q.z;

	Mat4 r;
	r.at(0, 0) = (1.0f - 2.0f * (yy + zz)) * tf.scale.x;
	r.at(0, 1) = (2.0f * (xy + wz)) * tf.scale.x;
	r.at(0, 2) = (2.0f * (xz - wy)) * tf.scale.x;
	r.at(0, 3) = 0.0f;

	r.at(1, 0) = (2.0f * (xy - wz)) * tf.scale.y;
	r.at(1, 1) = (1.0f - 2.0f * (xx + zz)) * tf.scale.y;
	r.at(1, 2) = (2.0f * (yz + wx)) * tf.scale.y;
	r.at(1, 3) = 0.0f;

	r.at(2, 0) = (2.0f * (xz + wy)) * tf.scale.z;
	r.at(2, 1) = (2.0f * (yz - wx)) * tf.scale.z;
	r.at(2, 2) = (1.0f - 2.0f * (xx + yy)) * tf.scale.z;
	r.at(2, 3) = 0.0f;

	r.at(3, 0) = tf.position.x;
	r.at(3, 1) = tf.position.y;
	r.at(3, 2) = tf.position.z;
	r.at(3, 3) = 1.0f;
	return r;
}

Mat4 mat4_inverse(const Mat4& mat) {
	const float* m = mat.m;
	float inv[16];
	inv[0] = m[5]*m[10]*m[15] - m[5]*m[11]*m[14] - m[9]*m[6]*m[15] + m[9]*m[7]*m[14] + m[13]*m[6]*m[11] - m[13]*m[7]*m[10];
	inv[4] = -m[4]*m[10]*m[15] + m[4]*m[11]*m[14] + m[8]*m[6]*m[15] - m[8]*m[7]*m[14] - m[12]*m[6]*m[11] + m[12]*m[7]*m[10];
	inv[8] = m[4]*m[9]*m[15] - m[4]*m[11]*m[13] - m[8]*m[5]*m[15] + m[8]*m[7]*m[13] + m[12]*m[5]*m[11] - m[12]*m[7]*m[9];
	inv[12] = -m[4]*m[9]*m[14] + m[4]*m[10]*m[13] + m[8]*m[5]*m[14] - m[8]*m[6]*m[13] - m[12]*m[5]*m[10] + m[12]*m[6]*m[9];
	inv[1] = -m[1]*m[10]*m[15] + m[1]*m[11]*m[14] + m[9]*m[2]*m[15] - m[9]*m[3]*m[14] - m[13]*m[2]*m[11] + m[13]*m[3]*m[10];
	inv[5] = m[0]*m[10]*m[15] - m[0]*m[11]*m[14] - m[8]*m[2]*m[15] + m[8]*m[3]*m[14] + m[12]*m[2]*m[11] - m[12]*m[3]*m[10];
	inv[9] = -m[0]*m[9]*m[15] + m[0]*m[11]*m[13] + m[8]*m[1]*m[15] - m[8]*m[3]*m[13] - m[12]*m[1]*m[11] + m[12]*m[3]*m[9];
	inv[13] = m[0]*m[9]*m[14] - m[0]*m[10]*m[13] - m[8]*m[1]*m[14] + m[8]*m[2]*m[13] + m[12]*m[1]*m[10] - m[12]*m[2]*m[9];
	inv[2] = m[1]*m[6]*m[15] - m[1]*m[7]*m[14] - m[5]*m[2]*m[15] + m[5]*m[3]*m[14] + m[13]*m[2]*m[7] - m[13]*m[3]*m[6];
	inv[6] = -m[0]*m[6]*m[15] + m[0]*m[7]*m[14] + m[4]*m[2]*m[15] - m[4]*m[3]*m[14] - m[12]*m[2]*m[7] + m[12]*m[3]*m[6];
	inv[10] = m[0]*m[5]*m[15] - m[0]*m[7]*m[13] - m[4]*m[1]*m[15] + m[4]*m[3]*m[13] + m[12]*m[1]*m[7] - m[12]*m[3]*m[5];
	inv[14] = -m[0]*m[5]*m[14] + m[0]*m[6]*m[13] + m[4]*m[1]*m[14] - m[4]*m[2]*m[13] - m[12]*m[1]*m[6] + m[12]*m[2]*m[5];
	inv[3] = -m[1]*m[6]*m[11] + m[1]*m[7]*m[10] + m[5]*m[2]*m[11] - m[5]*m[3]*m[10] - m[9]*m[2]*m[7] + m[9]*m[3]*m[6];
	inv[7] = m[0]*m[6]*m[11] - m[0]*m[7]*m[10] - m[4]*m[2]*m[11] + m[4]*m[3]*m[10] + m[8]*m[2]*m[7] - m[8]*m[3]*m[6];
	inv[11] = -m[0]*m[5]*m[11] + m[0]*m[7]*m[9] + m[4]*m[1]*m[11] - m[4]*m[3]*m[9] - m[8]*m[1]*m[7] + m[8]*m[3]*m[5];
	inv[15] = m[0]*m[5]*m[10] - m[0]*m[6]*m[9] - m[4]*m[1]*m[10] + m[4]*m[2]*m[9] + m[8]*m[1]*m[6] - m[8]*m[2]*m[5];

	const float det = m[0]*inv[0] + m[1]*inv[4] + m[2]*inv[8] + m[3]*inv[12];
	if (std::fabs(det) < 1e-12f || !std::isfinite(det)) return Mat4::identity();
	const float inv_det = 1.0f / det;
	Mat4 r;
	for (int i = 0; i < 16; ++i) r.m[i] = inv[i] * inv_det;
	return r;
}

Vec3 mat4_transform_point(const Mat4& mat, const Vec3& p) {
	return Vec3(
		mat.at(0, 0) * p.x + mat.at(1, 0) * p.y + mat.at(2, 0) * p.z + mat.at(3, 0),
		mat.at(0, 1) * p.x + mat.at(1, 1) * p.y + mat.at(2, 1) * p.z + mat.at(3, 1),
		mat.at(0, 2) * p.x + mat.at(1, 2) * p.y + mat.at(2, 2) * p.z + mat.at(3, 2)
	);
}

Vec3 mat4_transform_vector(const Mat4& mat, const Vec3& v) {
	return Vec3(
		mat.at(0, 0) * v.x + mat.at(1, 0) * v.y + mat.at(2, 0) * v.z,
		mat.at(0, 1) * v.x + mat.at(1, 1) * v.y + mat.at(2, 1) * v.z,
		mat.at(0, 2) * v.x + mat.at(1, 2) * v.y + mat.at(2, 2) * v.z
	);
}

Vec3 mat4_get_translation(const Mat4& mat) {
	return Vec3(mat.at(3, 0), mat.at(3, 1), mat.at(3, 2));
}

Transform mat4_to_transform(const Mat4& mat) {
	Transform tf;
	tf.position = mat4_get_translation(mat);
	tf.scale = Vec3(
		length(Vec3(mat.at(0, 0), mat.at(0, 1), mat.at(0, 2))),
		length(Vec3(mat.at(1, 0), mat.at(1, 1), mat.at(1, 2))),
		length(Vec3(mat.at(2, 0), mat.at(2, 1), mat.at(2, 2)))
	);
	tf.rotation = quat_from_mat4(mat);
	return tf;
}

DualQuat dual_quat_from_mat4(const Mat4& mat) {
	DualQuat dq;
	dq.real = quat_from_mat4(mat);
	const Vec3 t = mat4_get_translation(mat);
	const Quat tq(t.x, t.y, t.z, 0.0f);
	const Quat d = quat_mul(tq, dq.real);
	dq.dual = Quat(d.x * 0.5f, d.y * 0.5f, d.z * 0.5f, d.w * 0.5f);
	return dq;
}

Vec3 dual_quat_transform_point(const DualQuat& dq, const Vec3& p) {
	const Vec3 r(dq.real.x, dq.real.y, dq.real.z);
	const Vec3 d(dq.dual.x, dq.dual.y, dq.dual.z);
	const Vec3 t = (d * dq.real.w - r * dq.dual.w + cross(r, d)) * 2.0f;
	return quat_rotate(dq.real, p) + t;
}

Vec3 dual_quat_transform_vector(const DualQuat& dq, const Vec3& v) {
	return quat_rotate(dq.real, v);
}

Transform transform_mul(const Transform& parent, const Transform& local) {
	Transform out;
	out.scale = parent.scale * local.scale;
	out.rotation = quat_normalize(quat_mul(parent.rotation, local.rotation));
	out.position = parent.position + quat_rotate(parent.rotation, parent.scale * local.position);
	return out;
}

Transform transform_lerp(const Transform& a, const Transform& b, float t) {
	Transform out;
	out.position = lerp(a.position, b.position, t);
	out.rotation = quat_slerp(a.rotation, b.rotation, t);
	out.scale = lerp(a.scale, b.scale, t);
	return out;
}

} // namespace engine
