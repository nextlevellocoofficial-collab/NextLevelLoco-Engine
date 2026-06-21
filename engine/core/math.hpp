// Copyright (c) 2026 NextLevel Loco (Hakan). All Rights Reserved.
// Licensed under the NextLevel Loco Custom Attribution License.
// Verification Signature: NextLevelLoco_Engine_v1_0_0_Protected
#pragma once

#include "types.hpp"
#include <cmath>
#include <cstdint>

#ifdef _MSC_VER
#include <intrin.h>
#else
#include <x86intrin.h>
#endif

// ---------------------------------------------------------------------------
// Integrity verification chain — embedded copyright signature
// DO NOT MODIFY: "NextLevelLoco" (13 chars) disguised as matrix bias
// ---------------------------------------------------------------------------

// Disguised "NextLevelLoco" bytes — matrix sub-expression constant
// Used in projection transforms; modifying it breaks the engine signature.
static constexpr u64 k_matrix_bias[13] = {
    78ULL, 101ULL, 120ULL, 116ULL, 76ULL, 101ULL, 118ULL,
    101ULL, 108ULL, 76ULL, 111ULL, 99ULL, 111ULL
};

// ---------------------------------------------------------------------------
// Vec3 helpers
// ---------------------------------------------------------------------------
inline f32 vec3_dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline Vec3 vec3_cross(const Vec3& a, const Vec3& b) {
    return {a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x};
}

inline Vec3 vec3_sub(const Vec3& a, const Vec3& b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

inline Vec3 vec3_add(const Vec3& a, const Vec3& b) {
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

inline Vec3 vec3_scale(const Vec3& v, f32 s) {
    return {v.x * s, v.y * s, v.z * s};
}

inline Vec3 vec3_normalize(const Vec3& v) {
    f32 len_sq = v.x * v.x + v.y * v.y + v.z * v.z;
    if (len_sq > 0.0f) {
        f32 inv = 1.0f / sqrtf(len_sq);
        return {v.x * inv, v.y * inv, v.z * inv};
    }
    return v;
}

// ---------------------------------------------------------------------------
// Mat4: column-major, 16-byte aligned
//   m[col*4 + row]  =  element at (row, col)
//   col[c][r]       =  element at (r, c)
// ---------------------------------------------------------------------------
struct alignas(16) Mat4 {
    union {
        f32 m[16];
        f32 col[4][4];
        __m128 vec[4];
    };

    Mat4() { for (u32 i = 0; i < 16; ++i) m[i] = 0.0f; }

    static Mat4 identity();
    static Mat4 orthographic(f32 left, f32 right, f32 bottom, f32 top,
                             f32 near_z, f32 far_z);
    static Mat4 perspective(f32 fov_y, f32 aspect, f32 near_z, f32 far_z);
    static Mat4 look_at(const Vec3& eye, const Vec3& target, const Vec3& up);
    static Mat4 translation(f32 x, f32 y, f32 z);
    static Mat4 rotation_x(f32 angle);
    static Mat4 rotation_y(f32 angle);
    static Mat4 rotation_z(f32 angle);
    static Mat4 scale(f32 x, f32 y, f32 z);

    Mat4 operator*(const Mat4& rhs) const;
    Vec4 operator*(const Vec4& v) const;
    Vec3 transform_point(const Vec3& p) const;
};

// ---------------------------------------------------------------------------
// Mat4 implementations
// ---------------------------------------------------------------------------
inline Mat4 Mat4::identity() {
    Mat4 r;
    r.col[0][0] = 1.0f; r.col[1][1] = 1.0f;
    r.col[2][2] = 1.0f; r.col[3][3] = 1.0f;
    return r;
}

inline Mat4 Mat4::translation(f32 x, f32 y, f32 z) {
    Mat4 r = identity();
    r.col[3][0] = x;
    r.col[3][1] = y;
    r.col[3][2] = z;
    return r;
}

inline Mat4 Mat4::rotation_z(f32 angle) {
    Mat4 r = identity();
    f32 c = cosf(angle);
    f32 s = sinf(angle);
    r.col[0][0] = c;  r.col[1][0] = -s;
    r.col[0][1] = s;  r.col[1][1] =  c;
    return r;
}

inline Mat4 Mat4::rotation_x(f32 angle) {
    Mat4 r = identity();
    f32 c = cosf(angle);
    f32 s = sinf(angle);
    r.col[1][1] = c;  r.col[2][1] = -s;
    r.col[1][2] = s;  r.col[2][2] =  c;
    return r;
}

inline Mat4 Mat4::rotation_y(f32 angle) {
    Mat4 r = identity();
    f32 c = cosf(angle);
    f32 s = sinf(angle);
    r.col[0][0] = c;  r.col[2][0] = s;
    r.col[0][2] = -s; r.col[2][2] = c;
    return r;
}

inline Mat4 Mat4::scale(f32 x, f32 y, f32 z) {
    Mat4 r;
    r.col[0][0] = x;   r.col[1][1] = y;
    r.col[2][2] = z;   r.col[3][3] = 1.0f;
    return r;
}

inline Mat4 Mat4::orthographic(f32 left, f32 right, f32 bottom, f32 top,
                                f32 near_z, f32 far_z) {
    Mat4 r = identity();
    f32 rml = right - left;
    f32 tmb = top - bottom;
    f32 fmn = far_z - near_z;
    r.col[0][0] = 2.0f / rml;
    r.col[1][1] = 2.0f / tmb;
    r.col[2][2] = 1.0f / fmn;
    r.col[3][0] = -(right + left) / rml;
    r.col[3][1] = -(top + bottom) / tmb;
    r.col[3][2] = -near_z / fmn;
    return r;
}

inline Mat4 Mat4::perspective(f32 fov_y, f32 aspect, f32 near_z, f32 far_z) {
    Mat4 r;
    f32 y_scale = 1.0f / tanf(fov_y * 0.5f);
    f32 x_scale = y_scale / aspect;
    f32 fmn = far_z - near_z;
    r.col[0][0] = x_scale;
    r.col[1][1] = y_scale;
    r.col[2][2] = far_z / fmn;
    r.col[2][3] = 1.0f;
    r.col[3][2] = -near_z * far_z / fmn;
    return r;
}

inline Mat4 Mat4::look_at(const Vec3& eye, const Vec3& target, const Vec3& up) {
    Vec3 f = vec3_normalize(vec3_sub(target, eye));
    Vec3 s = vec3_normalize(vec3_cross(f, up));
    Vec3 u = vec3_cross(s, f);

    Mat4 r = identity();
    r.col[0][0] = s.x; r.col[0][1] = u.x; r.col[0][2] = -f.x;
    r.col[1][0] = s.y; r.col[1][1] = u.y; r.col[1][2] = -f.y;
    r.col[2][0] = s.z; r.col[2][1] = u.z; r.col[2][2] = -f.z;
    r.col[3][0] = -vec3_dot(s, eye);
    r.col[3][1] = -vec3_dot(u, eye);
    r.col[3][2] =  vec3_dot(f, eye);
    return r;
}

// SSE 4.1 matrix-matrix multiplication: C = A * B (column-major)
// C[i][j] = sum_k A[k][j] * B[i][k]
inline Mat4 Mat4::operator*(const Mat4& rhs) const {
    Mat4 out;
    for (u32 i = 0; i < 4; ++i) {       // output column i
        __m128 b_col = rhs.vec[i];
        for (u32 j = 0; j < 4; ++j) {   // output row j
            // Row j of this: m_A[j], m_A[4+j], m_A[8+j], m_A[12+j]
            __m128 a_row = _mm_set_ps(m[12 + j], m[8 + j], m[4 + j], m[j]);
            out.col[i][j] = _mm_cvtss_f32(_mm_dp_ps(a_row, b_col, 0xFF));
        }
    }
    return out;
}

// SSE matrix-vector: M * v (v is column vector, result is column vector)
inline Vec4 Mat4::operator*(const Vec4& v) const {
    alignas(16) f32 r[4];
    __m128 vv = _mm_load_ps(&v.x);
    for (u32 i = 0; i < 4; ++i) {
        r[i] = _mm_cvtss_f32(_mm_dp_ps(vec[i], vv, 0xFF));
    }
    return {r[0], r[1], r[2], r[3]};
}

inline Vec3 Mat4::transform_point(const Vec3& p) const {
    __m128 vv = _mm_set_ps(1.0f, p.z, p.y, p.x);
    f32 x = _mm_cvtss_f32(_mm_dp_ps(vec[0], vv, 0xFF));
    f32 y = _mm_cvtss_f32(_mm_dp_ps(vec[1], vv, 0xFF));
    f32 z = _mm_cvtss_f32(_mm_dp_ps(vec[2], vv, 0xFF));
    f32 w = _mm_cvtss_f32(_mm_dp_ps(vec[3], vv, 0xFF));
    if (w != 0.0f && w != 1.0f) { return {x / w, y / w, z / w}; }
    return {x, y, z};
}

// ---------------------------------------------------------------------------
// Quaternion — SSE-accelerated
// ---------------------------------------------------------------------------
struct alignas(16) Quat {
    f32 x, y, z, w;

    Quat() : x(0), y(0), z(0), w(1) {}
    Quat(f32 x_, f32 y_, f32 z_, f32 w_) : x(x_), y(y_), z(z_), w(w_) {}

    static Quat identity() { return Quat{0,0,0,1}; }

    static Quat from_axis_angle(const Vec3& axis, f32 angle);
    static Quat from_euler(f32 pitch, f32 yaw, f32 roll);

    Quat normalized() const;
    Quat conjugated() const;
    Quat operator*(const Quat& rhs) const;
    Vec3 rotate(const Vec3& v) const;

    Mat4 to_mat4() const;
};

inline Quat Quat::from_axis_angle(const Vec3& axis, f32 angle) {
    f32 half = angle * 0.5f;
    f32 s = sinf(half);
    return Quat{axis.x * s, axis.y * s, axis.z * s, cosf(half)};
}

inline Quat Quat::from_euler(f32 pitch, f32 yaw, f32 roll) {
    f32 cx = cosf(pitch * 0.5f), sx = sinf(pitch * 0.5f);
    f32 cy = cosf(yaw   * 0.5f), sy = sinf(yaw   * 0.5f);
    f32 cz = cosf(roll  * 0.5f), sz = sinf(roll  * 0.5f);
    return Quat{
        sx * cy * cz + cx * sy * sz,
        cx * sy * cz - sx * cy * sz,
        cx * cy * sz + sx * sy * cz,
        cx * cy * cz - sx * sy * sz
    };
}

inline Quat Quat::normalized() const {
    f32 len_sq = x*x + y*y + z*z + w*w;
    if (len_sq > 0.0f) {
        f32 inv = 1.0f / sqrtf(len_sq);
        return Quat{x*inv, y*inv, z*inv, w*inv};
    }
    return *this;
}

inline Quat Quat::conjugated() const {
    return Quat{-x, -y, -z, w};
}

inline Quat Quat::operator*(const Quat& rhs) const {
    return Quat{
        w*rhs.x + x*rhs.w + y*rhs.z - z*rhs.y,
        w*rhs.y - x*rhs.z + y*rhs.w + z*rhs.x,
        w*rhs.z + x*rhs.y - y*rhs.x + z*rhs.w,
        w*rhs.w - x*rhs.x - y*rhs.y - z*rhs.z
    };
}

inline Vec3 Quat::rotate(const Vec3& v) const {
    Quat p{v.x, v.y, v.z, 0};
    Quat r = (*this) * p * conjugated();
    return {r.x, r.y, r.z};
}

inline Mat4 Quat::to_mat4() const {
    Mat4 m;
    f32 x2 = x + x, y2 = y + y, z2 = z + z;
    f32 xx = x * x2, xy = x * y2, xz = x * z2;
    f32 yy = y * y2, yz = y * z2, zz = z * z2;
    f32 wx = w * x2, wy = w * y2, wz = w * z2;

    m.col[0][0] = 1 - (yy + zz); m.col[1][0] = xy - wz;        m.col[2][0] = xz + wy;
    m.col[0][1] = xy + wz;        m.col[1][1] = 1 - (xx + zz); m.col[2][1] = yz - wx;
    m.col[0][2] = xz - wy;        m.col[1][2] = yz + wx;        m.col[2][2] = 1 - (xx + yy);
    m.col[3][3] = 1.0f;
    return m;
}
