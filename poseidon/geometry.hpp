// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_GEOMETRY_
#define POSEIDON_GEOMETRY_

#include "fwd.hpp"
#include <cmath>
#include <xmmintrin.h>
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wconversion"
#pragma GCC diagnostic ignored "-Wfloat-conversion"
#pragma GCC diagnostic error "-Wdouble-promotion"
namespace poseidon {

struct Trigonometric
  {
    float sin;
    float cos;
    float tan;
  };

__attribute__((__const__, __leaf__))
const Trigonometric&
trig_degrees(int theta) noexcept;

__attribute__((__const__, __leaf__))
int
arctan_degrees(float y, float x) noexcept;

struct degrees
  {
    int t;

    constexpr degrees() noexcept
      :
        t(0)
      {
      }

    explicit constexpr degrees(int n1) noexcept
      :
        t(n1)
      {
      }

    constexpr
    bool
    operator==(degrees rhs) const noexcept
      {
        return t == rhs.t;
      }

    constexpr
    bool
    operator!=(degrees rhs) const noexcept
      {
        return t != rhs.t;
      }

    constexpr
    degrees
    abs() const noexcept
      {
        return degrees(::std::abs(t));
      }

    constexpr
    degrees
    reduce360() const noexcept
      {
        // [0,359]
        uint32_t t0 = (static_cast<uint32_t>(t) + 2147483160) % 360;
        return degrees(static_cast<int>(t0));
      }

    constexpr
    degrees
    reduce180() const noexcept
      {
        // [-179,180]
        uint32_t t0 = (static_cast<uint32_t>(t) + 2147483339) % 360 - 179;
        return degrees(static_cast<int>(t0));
      }

    constexpr
    float
    sin() const noexcept
      {
        if(ASTERIA_CONSTANT_P(::std::sin(t * 0.0174532925F)))
          return ::std::sin(t * 0.0174532925F);
        else
          return noadl::trig_degrees(t).sin;
      }

    constexpr
    float
    cos() const noexcept
      {
        if(ASTERIA_CONSTANT_P(::std::cos(t * 0.0174532925F)))
          return ::std::cos(t * 0.0174532925F);
        else
          return noadl::trig_degrees(t).cos;
      }

    constexpr
    float
    tan() const noexcept
      {
        if(ASTERIA_CONSTANT_P(::std::tan(t * 0.0174532925F)))
          return ::std::tan(t * 0.0174532925F);
        else
          return noadl::trig_degrees(t).tan;
      }
  };

inline
void
swap(degrees& lhs, degrees& rhs) noexcept
  {
    ::std::swap(lhs.t, rhs.t);
  }

inline
tinyfmt&
operator<<(tinyfmt& fmt, degrees d)
  {
    return fmt << d.t << "\u00B0";
  }

struct point2
  {
    float x, y;

    constexpr point2() noexcept
      :
        x(0), y(0)
      {
      }

    constexpr point2(float x1, float y1) noexcept
      :
        x(x1), y(y1)
      {
      }

    constexpr
    bool
    operator==(point2 rhs) const noexcept
      {
        return (x == rhs.x) && (y == rhs.y);
      }

    constexpr
    bool
    operator!=(point2 rhs) const noexcept
      {
        return (x != rhs.x) || (y != rhs.y);
      }
  };

inline
void
swap(point2& lhs, point2& rhs) noexcept
  {
    ::std::swap(lhs.x, rhs.x);
    ::std::swap(lhs.y, rhs.y);
  }

inline
tinyfmt&
operator<<(tinyfmt& fmt, point2 p)
  {
    return fmt << '(' << p.x << ',' << p.y << ')';
  }

struct vector2
  {
    float x, y;

    constexpr vector2() noexcept
      :
        x(0), y(0)
      {
      }

    constexpr vector2(float x1, float y1) noexcept
      :
        x(x1), y(y1)
      {
      }

    constexpr vector2(float rho, degrees theta) noexcept
      :
        x(rho * theta.cos()), y(rho * theta.sin())
      {
      }

    constexpr vector2(point2 from, point2 to) noexcept
      :
        x(to.x - from.x), y(to.y - from.y)
      {
      }

    constexpr
    bool
    operator==(vector2 rhs) const noexcept
      {
        return (x == rhs.x) && (y == rhs.y);
      }

    constexpr
    bool
    operator!=(vector2 rhs) const noexcept
      {
        return (x != rhs.x) || (y != rhs.y);
      }

    constexpr
    float
    dot(vector2 rhs) const noexcept
      {
        return x * rhs.x + y * rhs.y;
      }

    constexpr
    float
    cross(vector2 rhs) const noexcept
      {
        return x * rhs.y - y * rhs.x;
      }

    constexpr
    float
    magnitude() const noexcept
      {
        if(ASTERIA_CONSTANT_P(::std::hypot(x, y)))
          return ::std::hypot(x, y);
        else {
          __m128 ps = _mm_castpd_ps(_mm_load_sd(reinterpret_cast<const double*>(this)));
          __m128 r2 = _mm_hadd_ps(_mm_mul_ps(ps, ps), _mm_setzero_ps());
          return _mm_cvtss_f32(_mm_sqrt_ss(r2));
        }
      }

    constexpr
    degrees
    direction() const noexcept
      {
        if(ASTERIA_CONSTANT_P(::std::atan2(y, x) * 57.2957795F))
          return degrees(::std::atan2(y, x) * 57.2957795F);
        else
          return degrees(noadl::arctan_degrees(y, x));
      }

    constexpr
    vector2
    unit() const noexcept
      {
        if((y == 0) || (y != y))
          return vector2(::std::signbit(x) ? -1 : 1, 0);
        else if((x == 0) || (x != x))
          return vector2(0, ::std::signbit(y) ? -1 : 1);

        if(ASTERIA_CONSTANT_P(::std::hypot(x, y)))
          return vector2(x / ::std::hypot(x, y), y / ::std::hypot(x, y));
        else {
          __m128 ps = _mm_castpd_ps(_mm_load_sd(reinterpret_cast<const double*>(this)));
          __m128 r2 = _mm_hadd_ps(_mm_mul_ps(ps, ps), _mm_setzero_ps());
          ps = _mm_mul_ps(ps, _mm_rsqrt_ps(_mm_unpacklo_ps(r2, r2)));
          alignas(16) vector2 rv[2];
          _mm_store_ps(reinterpret_cast<float*>(rv), ps);
          return rv[0];
        }
      }

    constexpr
    vector2
    rotate(degrees theta) const noexcept
      {
        float cos_th = theta.cos();
        float sin_th = theta.sin();
        return vector2(x * cos_th - y * sin_th, x * sin_th + y * cos_th);
      }

    constexpr
    degrees
    angle_from(vector2 from) const noexcept
      {
        float delta_x = from.dot(*this);
        float delta_y = from.cross(*this);
        return vector2(delta_x, delta_y).direction();
      }
  };

inline
void
swap(vector2& lhs, vector2& rhs) noexcept
  {
    ::std::swap(lhs.x, rhs.x);
    ::std::swap(lhs.y, rhs.y);
  }

inline
tinyfmt&
operator<<(tinyfmt& fmt, vector2 v)
  {
    return fmt << "\u27E8" << v.x << ',' << v.y << "\u27E9";
  }

constexpr
degrees
abs(degrees d) noexcept
  {
    return d.abs();
  }

constexpr
degrees
reduce360(degrees d) noexcept
  {
    return d.reduce360();
  }

constexpr
degrees
reduce180(degrees d) noexcept
  {
    return d.reduce180();
  }

constexpr
float
sin(degrees d) noexcept
  {
    return d.sin();
  }

constexpr
float
cos(degrees d) noexcept
  {
    return d.cos();
  }

constexpr
float
tan(degrees d) noexcept
  {
    return d.tan();
  }

constexpr
float
dot(vector2 lhs, vector2 rhs) noexcept
  {
    return lhs.dot(rhs);
  }

constexpr
float
cross(vector2 lhs, vector2 rhs) noexcept
  {
    return lhs.cross(rhs);
  }

constexpr
float
magnitude(vector2 v) noexcept
  {
    return v.magnitude();
  }

constexpr
degrees
direction(vector2 v) noexcept
  {
    return v.direction();
  }

constexpr
vector2
unit(vector2 v) noexcept
  {
    return v.unit();
  }

constexpr
vector2
rotate(vector2 v, degrees theta) noexcept
  {
    return v.rotate(theta);
  }

constexpr
degrees
angle(vector2 from, vector2 to) noexcept
  {
    return to.angle_from(from);
  }

constexpr
degrees
operator+(degrees rhs) noexcept
  {
    return rhs;
  }

constexpr
vector2
operator+(vector2 rhs) noexcept
  {
    return rhs;
  }

constexpr
degrees
operator-(degrees rhs) noexcept
  {
    return degrees(- rhs.t);
  }

constexpr
vector2
operator-(vector2 rhs) noexcept
  {
    return vector2(- rhs.x, - rhs.y);
  }

constexpr
degrees
operator+(degrees lhs, degrees rhs) noexcept
  {
    return degrees(lhs.t + rhs.t);
  }

constexpr
vector2
operator+(vector2 lhs, vector2 rhs) noexcept
  {
    return vector2(lhs.x + rhs.x, lhs.y + rhs.y);
  }

constexpr
point2
operator+(vector2 lhs, point2 rhs) noexcept
  {
    return point2(lhs.x + rhs.x, lhs.y + rhs.y);
  }

constexpr
point2
operator+(point2 lhs, vector2 rhs) noexcept
  {
    return point2(lhs.x + rhs.x, lhs.y + rhs.y);
  }

constexpr
degrees
operator-(degrees lhs, degrees rhs) noexcept
  {
    return degrees(lhs.t - rhs.t);
  }

constexpr
vector2
operator-(vector2 lhs, vector2 rhs) noexcept
  {
    return vector2(lhs.x - rhs.x, lhs.y - rhs.y);
  }

constexpr
point2
operator-(point2 lhs, vector2 rhs) noexcept
  {
    return point2(lhs.x - rhs.x, lhs.y - rhs.y);
  }

constexpr
vector2
operator-(point2 lhs, point2 rhs) noexcept
  {
    return vector2(lhs.x - rhs.x, lhs.y - rhs.y);
  }

constexpr
degrees
operator*(degrees lhs, int rhs) noexcept
  {
    return degrees(lhs.t * rhs);
  }

constexpr
degrees
operator*(int lhs, degrees rhs) noexcept
  {
    return degrees(lhs * rhs.t);
  }

constexpr
degrees
operator*(degrees lhs, float rhs) noexcept
  {
    return degrees(::std::lrint(lhs.t * rhs));
  }

constexpr
degrees
operator*(float lhs, degrees rhs) noexcept
  {
    return degrees(::std::lrint(lhs * rhs.t));
  }

constexpr
vector2
operator*(vector2 lhs, int rhs) noexcept
  {
    return vector2(lhs.x * rhs, lhs.y * rhs);
  }

constexpr
vector2
operator*(int lhs, vector2 rhs) noexcept
  {
    return vector2(lhs * rhs.x, lhs * rhs.y);
  }

constexpr
vector2
operator*(vector2 lhs, float rhs) noexcept
  {
    return vector2(lhs.x * rhs, lhs.y * rhs);
  }

constexpr
vector2
operator*(float lhs, vector2 rhs) noexcept
  {
    return vector2(lhs * rhs.x, lhs * rhs.y);
  }

constexpr
degrees
operator/(degrees lhs, int rhs) noexcept
  {
    return degrees(lhs.t / rhs);
  }

constexpr
degrees
operator/(degrees lhs, float rhs) noexcept
  {
    return degrees(lhs.t / rhs);
  }

constexpr
vector2
operator/(vector2 lhs, int rhs) noexcept
  {
    return vector2(lhs.x / rhs, lhs.y / rhs);
  }

constexpr
vector2
operator/(vector2 lhs, float rhs) noexcept
  {
    return vector2(lhs.x / rhs, lhs.y / rhs);
  }

constexpr
degrees&
operator+=(degrees& lhs, degrees rhs) noexcept
  {
    return lhs = lhs + rhs;
  }

constexpr
vector2&
operator+=(vector2& lhs, vector2 rhs) noexcept
  {
    return lhs = lhs + rhs;
  }

constexpr
point2&
operator+=(point2& lhs, vector2 rhs) noexcept
  {
    return lhs = lhs + rhs;
  }

constexpr
degrees&
operator-=(degrees& lhs, degrees rhs) noexcept
  {
    return lhs = lhs - rhs;
  }

constexpr
vector2&
operator-=(vector2& lhs, vector2 rhs) noexcept
  {
    return lhs = lhs - rhs;
  }

constexpr
point2&
operator-=(point2& lhs, vector2 rhs) noexcept
  {
    return lhs = lhs - rhs;
  }

constexpr
degrees&
operator*=(degrees& lhs, int rhs) noexcept
  {
    return lhs = lhs * rhs;
  }

constexpr
degrees&
operator*=(degrees& lhs, float rhs) noexcept
  {
    return lhs = lhs * rhs;
  }

constexpr
vector2&
operator*=(vector2& lhs, int rhs) noexcept
  {
    return lhs = lhs * rhs;
  }

constexpr
vector2&
operator*=(vector2& lhs, float rhs) noexcept
  {
    return lhs = lhs * rhs;
  }

constexpr
degrees&
operator/=(degrees& lhs, int rhs) noexcept
  {
    return lhs = lhs / rhs;
  }

constexpr
degrees&
operator/=(degrees& lhs, float rhs) noexcept
  {
    return lhs = lhs / rhs;
  }

constexpr
vector2&
operator/=(vector2& lhs, int rhs) noexcept
  {
    return lhs = lhs / rhs;
  }

constexpr
vector2&
operator/=(vector2& lhs, float rhs) noexcept
  {
    return lhs = lhs / rhs;
  }

}  // namespace poseidon
#pragma GCC diagnostic pop
#endif
