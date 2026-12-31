#pragma once
// Matemática mínima: vec2/3/4, mat4 (columnas, convención GL: clip z en [-1, 1]), quat, AABB, frustum.
// Todo en línea y sin dependencias. Ejes: Y arriba, -Z adelante de la cámara (mano derecha, como glTF).
#include <cmath>
#include <cstdint>

namespace bl {

constexpr float PI = 3.14159265358979323846f;
constexpr float TAU = 6.28318530717958647692f;

inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
inline float deg2rad(float d) { return d * (PI / 180.0f); }

struct vec2 {
  float x = 0, y = 0;
  constexpr vec2() = default;
  constexpr vec2(float x_, float y_) : x(x_), y(y_) {}
  vec2 operator+(vec2 o) const { return {x + o.x, y + o.y}; }
  vec2 operator-(vec2 o) const { return {x - o.x, y - o.y}; }
  vec2 operator*(float s) const { return {x * s, y * s}; }
  vec2 operator/(float s) const { return {x / s, y / s}; }
  vec2& operator+=(vec2 o) { x += o.x; y += o.y; return *this; }
  vec2& operator-=(vec2 o) { x -= o.x; y -= o.y; return *this; }
  vec2& operator*=(float s) { x *= s; y *= s; return *this; }
};
inline float dot(vec2 a, vec2 b) { return a.x * b.x + a.y * b.y; }
inline float length(vec2 a) { return std::sqrt(dot(a, a)); }
inline vec2 normalize(vec2 a) { float l = length(a); return l > 0 ? a / l : vec2{}; }

struct vec3 {
  float x = 0, y = 0, z = 0;
  constexpr vec3() = default;
  constexpr vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
  vec3 operator+(vec3 o) const { return {x + o.x, y + o.y, z + o.z}; }
  vec3 operator-(vec3 o) const { return {x - o.x, y - o.y, z - o.z}; }
  vec3 operator-() const { return {-x, -y, -z}; }
  vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
  vec3 operator*(vec3 o) const { return {x * o.x, y * o.y, z * o.z}; }
  vec3 operator/(float s) const { return {x / s, y / s, z / s}; }
  vec3& operator+=(vec3 o) { x += o.x; y += o.y; z += o.z; return *this; }
  vec3& operator-=(vec3 o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
  vec3& operator*=(float s) { x *= s; y *= s; z *= s; return *this; }
  float operator[](int i) const { return (&x)[i]; }
  float& operator[](int i) { return (&x)[i]; }
};
inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline vec3 cross(vec3 a, vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float length(vec3 a) { return std::sqrt(dot(a, a)); }
inline vec3 normalize(vec3 a) { float l = length(a); return l > 0 ? a / l : vec3{}; }
inline vec3 lerp(vec3 a, vec3 b, float t) { return a + (b - a) * t; }
inline vec3 vmin(vec3 a, vec3 b) { return {fminf(a.x, b.x), fminf(a.y, b.y), fminf(a.z, b.z)}; }
inline vec3 vmax(vec3 a, vec3 b) { return {fmaxf(a.x, b.x), fmaxf(a.y, b.y), fmaxf(a.z, b.z)}; }

struct vec4 {
  float x = 0, y = 0, z = 0, w = 0;
  constexpr vec4() = default;
  constexpr vec4(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_) {}
  constexpr vec4(vec3 v, float w_) : x(v.x), y(v.y), z(v.z), w(w_) {}
  vec3 xyz() const { return {x, y, z}; }
  vec4 operator+(vec4 o) const { return {x + o.x, y + o.y, z + o.z, w + o.w}; }
  vec4 operator*(float s) const { return {x * s, y * s, z * s, w * s}; }
};

// mat4 por columnas: m[col*4 + fila]. Se sube a GL tal cual (transpose = GL_FALSE).
struct mat4 {
  float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
  static mat4 identity() { return {}; }
  float& operator()(int row, int col) { return m[col * 4 + row]; }
  float operator()(int row, int col) const { return m[col * 4 + row]; }
  mat4 operator*(const mat4& b) const {
    mat4 r;
    for (int c = 0; c < 4; c++)
      for (int rr = 0; rr < 4; rr++) {
        float s = 0;
        for (int k = 0; k < 4; k++) s += (*this)(rr, k) * b(k, c);
        r(rr, c) = s;
      }
    return r;
  }
  vec4 operator*(vec4 v) const {
    return {m[0] * v.x + m[4] * v.y + m[8] * v.z + m[12] * v.w, m[1] * v.x + m[5] * v.y + m[9] * v.z + m[13] * v.w,
            m[2] * v.x + m[6] * v.y + m[10] * v.z + m[14] * v.w, m[3] * v.x + m[7] * v.y + m[11] * v.z + m[15] * v.w};
  }
  vec3 transform_point(vec3 p) const { return (*this * vec4(p, 1)).xyz(); }
  vec3 transform_dir(vec3 d) const { return (*this * vec4(d, 0)).xyz(); }
};

inline mat4 translate(vec3 t) { mat4 r; r.m[12] = t.x; r.m[13] = t.y; r.m[14] = t.z; return r; }
inline mat4 scale(vec3 s) { mat4 r; r.m[0] = s.x; r.m[5] = s.y; r.m[10] = s.z; return r; }
inline mat4 rotate_axis(vec3 axis, float ang) {
  vec3 a = normalize(axis);
  float c = cosf(ang), s = sinf(ang), t = 1 - c;
  mat4 r;
  r(0, 0) = t * a.x * a.x + c;       r(0, 1) = t * a.x * a.y - s * a.z; r(0, 2) = t * a.x * a.z + s * a.y;
  r(1, 0) = t * a.x * a.y + s * a.z; r(1, 1) = t * a.y * a.y + c;       r(1, 2) = t * a.y * a.z - s * a.x;
  r(2, 0) = t * a.x * a.z - s * a.y; r(2, 1) = t * a.y * a.z + s * a.x; r(2, 2) = t * a.z * a.z + c;
  return r;
}
inline mat4 rotate_y(float ang) { return rotate_axis({0, 1, 0}, ang); }
// Proyección perspectiva GL (fovy en radianes).
inline mat4 perspective(float fovy, float aspect, float znear, float zfar) {
  float f = 1.0f / tanf(fovy * 0.5f);
  mat4 r;
  r.m[0] = f / aspect; r.m[5] = f;
  r.m[10] = (zfar + znear) / (znear - zfar); r.m[11] = -1;
  r.m[14] = 2 * zfar * znear / (znear - zfar); r.m[15] = 0;
  return r;
}
// Ortográfica GL (la cámara isométrica es ortogonal: size = alto visible).
inline mat4 ortho(float l, float r_, float b, float t, float n, float f) {
  mat4 r;
  r.m[0] = 2 / (r_ - l); r.m[5] = 2 / (t - b); r.m[10] = -2 / (f - n);
  r.m[12] = -(r_ + l) / (r_ - l); r.m[13] = -(t + b) / (t - b); r.m[14] = -(f + n) / (f - n);
  return r;
}
inline mat4 look_at(vec3 eye, vec3 target, vec3 up) {
  vec3 f = normalize(target - eye), s = normalize(cross(f, up)), u = cross(s, f);
  mat4 r;
  r(0, 0) = s.x; r(0, 1) = s.y; r(0, 2) = s.z; r(0, 3) = -dot(s, eye);
  r(1, 0) = u.x; r(1, 1) = u.y; r(1, 2) = u.z; r(1, 3) = -dot(u, eye);
  r(2, 0) = -f.x; r(2, 1) = -f.y; r(2, 2) = -f.z; r(2, 3) = dot(f, eye);
  return r;
}
// Inversa general (cofactores). Devuelve identidad si es singular.
inline mat4 inverse(const mat4& a) {
  const float* m = a.m;
  float inv[16];
  inv[0] = m[5] * m[10] * m[15] - m[5] * m[11] * m[14] - m[9] * m[6] * m[15] + m[9] * m[7] * m[14] + m[13] * m[6] * m[11] - m[13] * m[7] * m[10];
  inv[4] = -m[4] * m[10] * m[15] + m[4] * m[11] * m[14] + m[8] * m[6] * m[15] - m[8] * m[7] * m[14] - m[12] * m[6] * m[11] + m[12] * m[7] * m[10];
  inv[8] = m[4] * m[9] * m[15] - m[4] * m[11] * m[13] - m[8] * m[5] * m[15] + m[8] * m[7] * m[13] + m[12] * m[5] * m[11] - m[12] * m[7] * m[9];
  inv[12] = -m[4] * m[9] * m[14] + m[4] * m[10] * m[13] + m[8] * m[5] * m[14] - m[8] * m[6] * m[13] - m[12] * m[5] * m[10] + m[12] * m[6] * m[9];
  inv[1] = -m[1] * m[10] * m[15] + m[1] * m[11] * m[14] + m[9] * m[2] * m[15] - m[9] * m[3] * m[14] - m[13] * m[2] * m[11] + m[13] * m[3] * m[10];
  inv[5] = m[0] * m[10] * m[15] - m[0] * m[11] * m[14] - m[8] * m[2] * m[15] + m[8] * m[3] * m[14] + m[12] * m[2] * m[11] - m[12] * m[3] * m[10];
  inv[9] = -m[0] * m[9] * m[15] + m[0] * m[11] * m[13] + m[8] * m[1] * m[15] - m[8] * m[3] * m[13] - m[12] * m[1] * m[11] + m[12] * m[3] * m[9];
  inv[13] = m[0] * m[9] * m[14] - m[0] * m[10] * m[13] - m[8] * m[1] * m[14] + m[8] * m[2] * m[13] + m[12] * m[1] * m[10] - m[12] * m[2] * m[9];
  inv[2] = m[1] * m[6] * m[15] - m[1] * m[7] * m[14] - m[5] * m[2] * m[15] + m[5] * m[3] * m[14] + m[13] * m[2] * m[7] - m[13] * m[3] * m[6];
  inv[6] = -m[0] * m[6] * m[15] + m[0] * m[7] * m[14] + m[4] * m[2] * m[15] - m[4] * m[3] * m[14] - m[12] * m[2] * m[7] + m[12] * m[3] * m[6];
  inv[10] = m[0] * m[5] * m[15] - m[0] * m[7] * m[13] - m[4] * m[1] * m[15] + m[4] * m[3] * m[13] + m[12] * m[1] * m[7] - m[12] * m[3] * m[5];
  inv[14] = -m[0] * m[5] * m[14] + m[0] * m[6] * m[13] + m[4] * m[1] * m[14] - m[4] * m[2] * m[13] - m[12] * m[1] * m[6] + m[12] * m[2] * m[5];
  inv[3] = -m[1] * m[6] * m[11] + m[1] * m[7] * m[10] + m[5] * m[2] * m[11] - m[5] * m[3] * m[10] - m[9] * m[2] * m[7] + m[9] * m[3] * m[6];
  inv[7] = m[0] * m[6] * m[11] - m[0] * m[7] * m[10] - m[4] * m[2] * m[11] + m[4] * m[3] * m[10] + m[8] * m[2] * m[7] - m[8] * m[3] * m[6];
  inv[11] = -m[0] * m[5] * m[11] + m[0] * m[7] * m[9] + m[4] * m[1] * m[11] - m[4] * m[3] * m[9] - m[8] * m[1] * m[7] + m[8] * m[3] * m[5];
  inv[15] = m[0] * m[5] * m[10] - m[0] * m[6] * m[9] - m[4] * m[1] * m[10] + m[4] * m[2] * m[9] + m[8] * m[1] * m[6] - m[8] * m[2] * m[5];
  float det = m[0] * inv[0] + m[1] * inv[4] + m[2] * inv[8] + m[3] * inv[12];
  mat4 r;
  if (det == 0) return r;
  det = 1.0f / det;
  for (int i = 0; i < 16; i++) r.m[i] = inv[i] * det;
  return r;
}

struct quat {
  float x = 0, y = 0, z = 0, w = 1;
  static quat axis_angle(vec3 axis, float ang) {
    vec3 a = normalize(axis) * sinf(ang * 0.5f);
    return {a.x, a.y, a.z, cosf(ang * 0.5f)};
  }
  quat operator*(quat b) const {
    return {w * b.x + x * b.w + y * b.z - z * b.y, w * b.y - x * b.z + y * b.w + z * b.x,
            w * b.z + x * b.y - y * b.x + z * b.w, w * b.w - x * b.x - y * b.y - z * b.z};
  }
  vec3 rotate(vec3 v) const {
    vec3 q{x, y, z};
    vec3 t = cross(q, v) * 2.0f;
    return v + t * w + cross(q, t);
  }
  mat4 to_mat4() const {
    mat4 r;
    float xx = x * x, yy = y * y, zz = z * z, xy = x * y, xz = x * z, yz = y * z, wx = w * x, wy = w * y, wz = w * z;
    r(0, 0) = 1 - 2 * (yy + zz); r(0, 1) = 2 * (xy - wz);     r(0, 2) = 2 * (xz + wy);
    r(1, 0) = 2 * (xy + wz);     r(1, 1) = 1 - 2 * (xx + zz); r(1, 2) = 2 * (yz - wx);
    r(2, 0) = 2 * (xz - wy);     r(2, 1) = 2 * (yz + wx);     r(2, 2) = 1 - 2 * (xx + yy);
    return r;
  }
};
inline quat slerp(quat a, quat b, float t) {
  float d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
  if (d < 0) { d = -d; b = {-b.x, -b.y, -b.z, -b.w}; }
  float k0, k1;
  if (d > 0.9995f) { k0 = 1 - t; k1 = t; }
  else { float th = acosf(d), s = sinf(th); k0 = sinf((1 - t) * th) / s; k1 = sinf(t * th) / s; }
  quat r{a.x * k0 + b.x * k1, a.y * k0 + b.y * k1, a.z * k0 + b.z * k1, a.w * k0 + b.w * k1};
  float l = sqrtf(r.x * r.x + r.y * r.y + r.z * r.z + r.w * r.w);
  return {r.x / l, r.y / l, r.z / l, r.w / l};
}

struct AABB {
  vec3 min{}, max{};
  vec3 center() const { return (min + max) * 0.5f; }
  vec3 extents() const { return (max - min) * 0.5f; }
  void expand(vec3 p) { min = vmin(min, p); max = vmax(max, p); }
};

// Frustum a partir de proj*view (Gribb-Hartmann). Planos (n, d): dentro si dot(n, p) + d >= 0.
struct Frustum {
  vec4 p[6];
  static Frustum from_matrix(const mat4& vp) {
    Frustum f;
    auto row = [&](int r) { return vec4(vp(r, 0), vp(r, 1), vp(r, 2), vp(r, 3)); };
    vec4 r0 = row(0), r1 = row(1), r2 = row(2), r3 = row(3);
    // izquierda, derecha, abajo, arriba, cerca, lejos
    vec4 pl[6] = {r3 + r0, r3 + r0 * -1.0f, r3 + r1, r3 + r1 * -1.0f, r3 + r2, r3 + r2 * -1.0f};
    for (int i = 0; i < 6; i++) {
      float l = length(pl[i].xyz());
      f.p[i] = l > 0 ? pl[i] * (1.0f / l) : pl[i];
    }
    return f;
  }
  // false si la caja queda entera fuera de algún plano.
  bool visible(const AABB& b) const {
    vec3 c = b.center(), e = b.extents();
    for (const vec4& pl : p) {
      float r = e.x * fabsf(pl.x) + e.y * fabsf(pl.y) + e.z * fabsf(pl.z);
      if (pl.x * c.x + pl.y * c.y + pl.z * c.z + pl.w < -r) return false;
    }
    return true;
  }
};

}  // namespace bl
