#include "Core/Math.h"

#include <cmath>

namespace hyperion::domain {

namespace {

inline constexpr float kLengthEpsilon        = 1e-6f;
inline constexpr float kSlerpLinearThreshold = 0.9995f;

} // namespace

auto Clamp(float val,
           float min_val,
           float max_val) -> float {
  if (val < min_val) {
    return min_val;
  }
  if (val > max_val) {
    return max_val;
  }
  return val;
}

auto Clamp01(float val) -> float { return Clamp(val, 0.0f, 1.0f); }

auto Dot(const Vec3& a,
         const Vec3& b) -> float {
  return (a.x * b.x) + (a.y * b.y) + (a.z * b.z);
}

auto LengthSquared(const Vec3& v) -> float { return Dot(v, v); }

auto Length(const Vec3& v) -> float { return std::sqrt(LengthSquared(v)); }

auto DistanceSquared(const Vec3& a,
                     const Vec3& b) -> float {
  return LengthSquared(a - b);
}

auto Normalized(const Vec3& v) -> Vec3 {
  const float len = Length(v);
  if (len <= kLengthEpsilon) {
    return Vec3{};
  }
  const float inv_len = 1.0f / len;
  return v * inv_len;
}

auto Lerp(const Vec3& a,
          const Vec3& b,
          float       alpha) -> Vec3 {
  const float t = Clamp01(alpha);
  return Vec3{
      a.x + ((b.x - a.x) * t),
      a.y + ((b.y - a.y) * t),
      a.z + ((b.z - a.z) * t),
  };
}

auto Lerp(float a,
          float b,
          float alpha) -> float {
  const float t = Clamp01(alpha);
  return a + ((b - a) * t);
}

auto Normalized(const Quat& q) -> Quat {
  const float len_sq = (q.x * q.x) + (q.y * q.y) + (q.z * q.z) + (q.w * q.w);
  if (len_sq <= (kLengthEpsilon * kLengthEpsilon)) {
    return Quat{};
  }
  const float inv_len = 1.0f / std::sqrt(len_sq);
  return Quat{
      q.x * inv_len,
      q.y * inv_len,
      q.z * inv_len,
      q.w * inv_len,
  };
}

auto Slerp(const Quat& a,
           const Quat& b,
           float       alpha) -> Quat {
  const float t  = Clamp01(alpha);
  const Quat  q0 = Normalized(a);
  Quat        q1 = Normalized(b);

  float dot = (q0.x * q1.x) + (q0.y * q1.y) + (q0.z * q1.z) + (q0.w * q1.w);
  if (dot < 0.0f) {
    q1  = Quat{-q1.x, -q1.y, -q1.z, -q1.w};
    dot = -dot;
  }

  dot = Clamp(dot, 0.0f, 1.0f);
  if (dot > kSlerpLinearThreshold) {
    return Normalized(Quat{
        q0.x + ((q1.x - q0.x) * t),
        q0.y + ((q1.y - q0.y) * t),
        q0.z + ((q1.z - q0.z) * t),
        q0.w + ((q1.w - q0.w) * t),
    });
  }

  const float theta_0     = std::acos(dot);
  const float theta       = theta_0 * t;
  const float sin_theta_0 = std::sin(theta_0);
  if (sin_theta_0 <= kLengthEpsilon) {
    return q0;
  }

  const float sin_theta = std::sin(theta);
  const float s0        = std::cos(theta) - (dot * (sin_theta / sin_theta_0));
  const float s1        = sin_theta / sin_theta_0;

  return Normalized(Quat{
      (s0 * q0.x) + (s1 * q1.x),
      (s0 * q0.y) + (s1 * q1.y),
      (s0 * q0.z) + (s1 * q1.z),
      (s0 * q0.w) + (s1 * q1.w),
  });
}

} // namespace hyperion::domain
