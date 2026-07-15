#ifndef MATH_3D_H
#define MATH_3D_H

#include <algorithm>
#include <cmath>
#include <cstring>

#ifndef M_PI
#define M_PI 3.14159265358979323846f

#endif

// 1. Math Library
struct Vec3 {
  float x, y, z;
  Vec3() : x(0), y(0), z(0) {}
  Vec3(float x, float y, float z) : x(x), y(y), z(z) {}

  // vector operations
  Vec3 operator+(const Vec3 &v) const {
    return Vec3(x + v.x, y + v.y, z + v.z);
  }
  Vec3 operator-(const Vec3 &v) const {
    return Vec3(x - v.x, y - v.y, z - v.z);
  }
  Vec3 operator*(float s) const { return Vec3(x * s, y * s, z * s); }
  Vec3 operator/(float s) const { return Vec3(x / s, y / s, z / s); }

  Vec3 &operator+=(const Vec3 &v) {
    x += v.x;
    y += v.y;
    z += v.z;
    return *this;
  }
  Vec3 &operator-=(const Vec3 &v) {
    x -= v.x;
    y -= v.y;
    z -= v.z;
    return *this;
  }
  Vec3 &operator*=(float s) {
    x *= s;
    y *= s;
    z *= s;
    return *this;
  }

  float length() const { return std::sqrt(x * x + y * y + z * z); }
  Vec3 normalize() const {
    float len = length();
    if (len > 0.0f)
      return *this * (1.0f / len);
    return Vec3(0, 0, 0);
  }

  float dot(const Vec3 &v) const { return x * v.x + y * v.y + z * v.z; }
  Vec3 cross(const Vec3 &v) const {
    return Vec3(y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x);
  }
};

// 4d vectors
struct Vec4 {
  float x, y, z, w;
  Vec4() : x(0), y(0), z(0), w(1) {}
  Vec4(float x, float y, float z, float w = 1.0f) : x(x), y(y), z(z), w(w) {}
  Vec4(const Vec3 &v, float w = 1.0f) : x(v.x), y(v.y), z(v.z), w(w) {}

  Vec3 toVec3() const { return Vec3(x, y, z); }
};

// 4x4 matrices
struct Mat4 {
  float m[4][4];

  Mat4() { memset(m, 0, sizeof(m)); }

  static Mat4 identity() {
    Mat4 res;
    res.m[0][0] = 1.0f;
    res.m[1][1] = 1.0f;
    res.m[2][2] = 1.0f;
    res.m[3][3] = 1.0f;
    return res;
  }

  Mat4 operator*(const Mat4 &o) const {
    Mat4 res;
    for (int r = 0; r < 4; ++r) {
      for (int c = 0; c < 4; ++c) {
        res.m[r][c] = m[r][0] * o.m[0][c] + m[r][1] * o.m[1][c] +
                      m[r][2] * o.m[2][c] + m[r][3] * o.m[3][c];
      }
    }
    return res;
  }

  Vec4 operator*(const Vec4 &v) const {
    return Vec4(m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z + m[0][3] * v.w,
                m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z + m[1][3] * v.w,
                m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z + m[2][3] * v.w,
                m[3][0] * v.x + m[3][1] * v.y + m[3][2] * v.z + m[3][3] * v.w);
  }

  static Mat4 translation(const Vec3 &v) {
    Mat4 res = identity();
    res.m[0][3] = v.x;
    res.m[1][3] = v.y;
    res.m[2][3] = v.z;
    return res;
  }

  static Mat4 scale(const Vec3 &v) {
    Mat4 res = identity();
    res.m[0][0] = v.x;
    res.m[1][1] = v.y;
    res.m[2][2] = v.z;
    return res;
  }

  static Mat4 rotationX(float rad) {
    Mat4 res = identity();
    float c = cosf(rad);
    float s = sinf(rad);
    res.m[1][1] = c;
    res.m[1][2] = -s;
    res.m[2][1] = s;
    res.m[2][2] = c;
    return res;
  }

  static Mat4 rotationY(float rad) {
    Mat4 res = identity();
    float c = cosf(rad);
    float s = sinf(rad);
    res.m[0][0] = c;
    res.m[0][2] = s;
    res.m[2][0] = -s;
    res.m[2][2] = c;
    return res;
  }

  static Mat4 rotationZ(float rad) {
    Mat4 res = identity();
    float c = cosf(rad);
    float s = sinf(rad);
    res.m[0][0] = c;
    res.m[0][1] = -s;
    res.m[1][0] = s;
    res.m[1][1] = c;
    return res;
  }

  static Mat4 perspective(float fovRad, float aspect, float nearP, float farP) {
    Mat4 res;
    float tanHalfFov = tanf(fovRad / 2.0f);
    res.m[0][0] = 1.0f / (aspect * tanHalfFov);
    res.m[1][1] = 1.0f / tanHalfFov;
    res.m[2][2] = -(farP + nearP) / (farP - nearP);
    res.m[2][3] = -(2.0f * farP * nearP) / (farP - nearP);
    res.m[3][2] = -1.0f;
    res.m[3][3] = 0.0f;
    return res;
  }

  static Mat4 lookAt(Vec3 eye, Vec3 target, Vec3 up) {
    Vec3 z = (eye - target).normalize(); // Forward (pointing away in RH)
    Vec3 x = up.cross(z).normalize();    // Right
    Vec3 y = z.cross(x).normalize();     // Up

    Mat4 res = identity();
    res.m[0][0] = x.x;
    res.m[0][1] = x.y;
    res.m[0][2] = x.z;
    res.m[0][3] = -x.dot(eye);
    res.m[1][0] = y.x;
    res.m[1][1] = y.y;
    res.m[1][2] = y.z;
    res.m[1][3] = -y.dot(eye);
    res.m[2][0] = z.x;
    res.m[2][1] = z.y;
    res.m[2][2] = z.z;
    res.m[2][3] = -z.dot(eye);
    res.m[3][0] = 0.0f;
    res.m[3][1] = 0.0f;
    res.m[3][2] = 0.0f;
    res.m[3][3] = 1.0f;
    return res;
  }
};

inline Vec3 reflect(const Vec3 &I, const Vec3 &N) {
  return I - N * (2.0f * I.dot(N));
}

#endif // MATH_3D_H
