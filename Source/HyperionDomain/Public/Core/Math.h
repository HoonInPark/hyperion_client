#pragma once

#include "Core/DomainExport.h"

namespace hyperion::domain {

struct HYPERIONDOMAIN_API Vec3 {
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;

  auto operator+(const Vec3& other) const -> Vec3 { return Vec3{x + other.x, y + other.y, z + other.z}; }

  auto operator-(const Vec3& other) const -> Vec3 { return Vec3{x - other.x, y - other.y, z - other.z}; }

  auto operator*(float scalar) const -> Vec3 { return Vec3{x * scalar, y * scalar, z * scalar}; }

  auto operator+=(const Vec3& other) -> Vec3& {
    x += other.x;
    y += other.y;
    z += other.z;
    return *this;
  }
};

struct HYPERIONDOMAIN_API Quat {
  float x = 0.0f;
  float y = 0.0f;
  float z = 0.0f;
  float w = 1.0f;
};

struct HYPERIONDOMAIN_API LookAngles {
  float yaw_deg   = 0.0f;
  float pitch_deg = 0.0f;
  float roll_deg  = 0.0f;
};

HYPERIONDOMAIN_API auto Clamp(float val,
                              float min_val,
                              float max_val) -> float;
HYPERIONDOMAIN_API auto Clamp01(float val) -> float;
HYPERIONDOMAIN_API auto Dot(const Vec3& a,
                            const Vec3& b) -> float;
HYPERIONDOMAIN_API auto LengthSquared(const Vec3& v) -> float;
HYPERIONDOMAIN_API auto Length(const Vec3& v) -> float;
HYPERIONDOMAIN_API auto DistanceSquared(const Vec3& a,
                                        const Vec3& b) -> float;
HYPERIONDOMAIN_API auto Normalized(const Vec3& v) -> Vec3;
HYPERIONDOMAIN_API auto Lerp(const Vec3& a,
                             const Vec3& b,
                             float       alpha) -> Vec3;
HYPERIONDOMAIN_API auto Lerp(float a,
                             float b,
                             float alpha) -> float;
HYPERIONDOMAIN_API auto Normalized(const Quat& q) -> Quat;
HYPERIONDOMAIN_API auto Slerp(const Quat& a,
                              const Quat& b,
                              float       alpha) -> Quat;

} // namespace hyperion::domain
