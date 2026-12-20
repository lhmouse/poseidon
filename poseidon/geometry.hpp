// This file is part of Poseidon.
// Copyright (C) 2022-2026 LH_Mouse. All wrongs reserved.

#ifndef POSEIDON_GEOMETRY_
#define POSEIDON_GEOMETRY_

#include "fwd.hpp"
#include <cmath>
#include <xmmintrin.h>
namespace poseidon {

class degrees
  {
  private:
    int m_val;

  private:
    static __attribute__((__const__, __leaf__))
    const float*
    do_sin_cos_tan(int theta) noexcept;

  public:
    constexpr degrees() noexcept
      :
        m_val(0)
      {
      }

    explicit constexpr degrees(int value) noexcept
      :
        m_val(value)
      {
      }

    constexpr
    degrees&
    swap(degrees& rhs) noexcept
      {
        ::std::swap(this->m_val, rhs.m_val);
        return *this;
      }

    constexpr
    int
    to_int() const noexcept
      {
        return this->m_val;
      }

    constexpr
    degrees
    abs() const noexcept
      {
        return degrees(::std::abs(this->m_val));
      }

    constexpr
    degrees
    reduce360() const noexcept
      {
        // [0,359]
        return degrees(static_cast<int>(
            (static_cast<uint32_t>(this->m_val) + 2147483160) % 360));
      }

    constexpr
    degrees
    reduce180() const noexcept
      {
        // [-179,180]
        return degrees(static_cast<int>(
            (static_cast<uint32_t>(this->m_val) + 2147483339) % 360 - 179));
      }

    constexpr
    float
    sin() const noexcept
      {
        if(ASTERIA_CONSTANT_P(::std::sin(static_cast<float>(this->m_val) * 0.0174532925F)))
          return ::std::sin(static_cast<float>(this->m_val) * 0.0174532925F);
        else
          return do_sin_cos_tan(this->m_val)[0];
      }

    constexpr
    float
    cos() const noexcept
      {
        if(ASTERIA_CONSTANT_P(::std::cos(static_cast<float>(this->m_val) * 0.0174532925F)))
          return ::std::cos(static_cast<float>(this->m_val) * 0.0174532925F);
        else
          return do_sin_cos_tan(this->m_val)[1];
      }

    constexpr
    float
    tan() const noexcept
      {
        if(ASTERIA_CONSTANT_P(::std::tan(static_cast<float>(this->m_val) * 0.0174532925F)))
          return ::std::tan(static_cast<float>(this->m_val) * 0.0174532925F);
        else
          return do_sin_cos_tan(this->m_val)[2];
      }
  };

constexpr
void
swap(degrees& lhs, degrees& rhs) noexcept
  {
    lhs.swap(rhs);
  }

inline
tinyfmt&
operator<<(tinyfmt& fmt, degrees d)
  {
    return fmt << d.to_int() << "\u00B0";
  }

constexpr
bool
operator==(degrees lhs, degrees rhs) noexcept
  {
    return lhs.to_int() == rhs.to_int();
  }

constexpr
bool
operator!=(degrees lhs, degrees rhs) noexcept
  {
    return lhs.to_int() != rhs.to_int();
  }

constexpr
degrees
operator+(degrees rhs) noexcept
  {
    return rhs;
  }

constexpr
degrees
operator-(degrees rhs) noexcept
  {
    return degrees(-(rhs.to_int()));
  }

constexpr
degrees
operator+(degrees lhs, degrees rhs) noexcept
  {
    return degrees(lhs.to_int() + rhs.to_int());
  }

constexpr
degrees
operator-(degrees lhs, degrees rhs) noexcept
  {
    return degrees(lhs.to_int() - rhs.to_int());
  }

constexpr
degrees
operator*(degrees lhs, int rhs) noexcept
  {
    return degrees(lhs.to_int() * rhs);
  }

constexpr
degrees
operator*(int lhs, degrees rhs) noexcept
  {
    return degrees(lhs * rhs.to_int());
  }

constexpr
degrees
operator*(degrees lhs, float rhs) noexcept
  {
    return degrees(static_cast<int>(::std::lrint(static_cast<float>(lhs.to_int()) * rhs)));
  }

constexpr
degrees
operator*(float lhs, degrees rhs) noexcept
  {
    return degrees(static_cast<int>(::std::lrint(lhs * static_cast<float>(rhs.to_int()))));
  }

constexpr
degrees
operator/(degrees lhs, int rhs) noexcept
  {
    return degrees(lhs.to_int() / rhs);
  }

constexpr
degrees
operator/(degrees lhs, float rhs) noexcept
  {
    return degrees(static_cast<int>(::std::lrint(static_cast<float>(lhs.to_int()) / rhs)));
  }

constexpr
degrees&
operator+=(degrees& lhs, degrees rhs) noexcept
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

class point2
  {
  private:
    float m_x, m_y;

  public:
    constexpr point2() noexcept
      :
        m_x(0), m_y(0)
      {
      }

    constexpr point2(float x1, float y1) noexcept
      :
        m_x(x1), m_y(y1)
      {
      }

    constexpr
    point2&
    swap(point2& other) noexcept
      {
        ::std::swap(this->m_x, other.m_x);
        ::std::swap(this->m_y, other.m_y);
        return *this;
      }

    constexpr
    float
    x() const noexcept
      {
        return this->m_x;
      }

    constexpr
    float
    y() const noexcept
      {
        return this->m_y;
      }
  };

constexpr
void
swap(point2& lhs, point2& rhs) noexcept
  {
    lhs.swap(rhs);
  }

inline
tinyfmt&
operator<<(tinyfmt& fmt, point2 p)
  {
    return fmt << '(' << p.x() << ',' << p.y() << ')';
  }

constexpr
bool
operator==(point2 lhs, point2 rhs) noexcept
  {
    return (lhs.x() == rhs.x()) && (lhs.y() == rhs.y());
  }

constexpr
bool
operator!=(point2 lhs, point2 rhs) noexcept
  {
    return (lhs.x() != rhs.x()) || (lhs.y() != rhs.y());
  }

class vector2
  {
  private:
    float m_x, m_y;

  private:
    static __attribute__((__const__, __leaf__))
    int
    do_atan2_degrees(float y1, float x1) noexcept;

  public:
    constexpr vector2() noexcept
      :
        m_x(0), m_y(0)
      {
      }

    constexpr vector2(float x1, float y1) noexcept
      :
        m_x(x1), m_y(y1)
      {
      }

    constexpr vector2(float rho, degrees theta) noexcept
      :
        m_x(rho * theta.cos()), m_y(rho * theta.sin())
      {
      }

    constexpr vector2(point2 from, point2 to) noexcept
      :
        m_x(to.x() - from.x()), m_y(to.y() - from.y())
      {
      }

    constexpr
    vector2&
    swap(vector2& other) noexcept
      {
        ::std::swap(this->m_x, other.m_x);
        ::std::swap(this->m_y, other.m_y);
        return *this;
      }

    constexpr
    float
    x() const noexcept
      {
        return this->m_x;
      }

    constexpr
    float
    y() const noexcept
      {
        return this->m_y;
      }

    constexpr
    float
    dot(vector2 rhs) const noexcept
      {
        return this->m_x * rhs.x() + this->m_y * rhs.y();
      }

    constexpr
    float
    cross(vector2 rhs) const noexcept
      {
        return this->m_x * rhs.y() - this->m_y * rhs.x();
      }

    constexpr
    float
    magnitude() const noexcept
      {
        if(ASTERIA_CONSTANT_P(::std::hypot(this->m_x, this->m_y)))
          return ::std::hypot(this->m_x, this->m_y);
        else {
          __m128 ps = _mm_castsi128_ps(_mm_loadu_si64(this));
          __m128 r2 = _mm_hadd_ps(_mm_mul_ps(ps, ps), _mm_setzero_ps());
          return _mm_cvtss_f32(_mm_sqrt_ss(r2));
        }
      }

    constexpr
    degrees
    direction() const noexcept
      {
        if(ASTERIA_CONSTANT_P(::std::lrint(::std::atan2(this->m_y, this->m_x) * 57.2957795F)))
          return degrees(static_cast<int>(
              ::std::lrint(::std::atan2(this->m_y, this->m_x) * 57.2957795F)));
        else
          return degrees(do_atan2_degrees(this->m_y, this->m_x));
      }

    constexpr
    vector2
    unit() const noexcept
      {
        if(ASTERIA_CONSTANT_P(::std::hypot(this->m_x, this->m_y)))
          return vector2(this->m_x / ::std::hypot(this->m_x, this->m_y),
                         this->m_y / ::std::hypot(this->m_x, this->m_y));
        else if((this->m_y == 0) || (this->m_y != this->m_y))
          return vector2(::std::signbit(this->m_x) ? -1 : 1, 0);
        else if((this->m_x == 0) || (this->m_x != this->m_x))
          return vector2(0, ::std::signbit(this->m_y) ? -1 : 1);
        else {
          __m128 ps = _mm_castsi128_ps(_mm_loadu_si64(this));
          __m128 r2 = _mm_hadd_ps(_mm_mul_ps(ps, ps), _mm_setzero_ps());
          ps = _mm_mul_ps(ps, _mm_rsqrt_ps(_mm_unpacklo_ps(r2, r2)));
          float rv[2] = { };
          _mm_storeu_si64(rv, _mm_castps_si128(ps));
          return vector2(rv[0], rv[1]);
        }
      }

    constexpr
    vector2
    rotate(degrees theta) const noexcept
      {
        float ct = theta.cos(), st = theta.sin();
        return vector2(this->m_x * ct - this->m_y * st, this->m_x * st + this->m_y * ct);
      }

    constexpr
    degrees
    angle_from(vector2 from) const noexcept
      {
        return vector2(from.dot(*this), from.cross(*this)).direction();
      }
  };

constexpr
void
swap(vector2& lhs, vector2& rhs) noexcept
  {
    lhs.swap(rhs);
  }

inline
tinyfmt&
operator<<(tinyfmt& fmt, vector2 v)
  {
    return fmt << "\u27E8" << v.x() << ',' << v.y() << "\u27E9";
  }

constexpr
bool
operator==(vector2 lhs, vector2 rhs) noexcept
  {
    return (lhs.x() == rhs.x()) && (lhs.y() == rhs.y());
  }

constexpr
bool
operator!=(vector2 lhs, vector2 rhs) noexcept
  {
    return (lhs.x() != rhs.x()) || (lhs.y() != rhs.y());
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
vector2
operator+(vector2 rhs) noexcept
  {
    return rhs;
  }

constexpr
vector2
operator-(vector2 rhs) noexcept
  {
    return vector2(- rhs.x(), - rhs.y());
  }

constexpr
vector2
operator+(vector2 lhs, vector2 rhs) noexcept
  {
    return vector2(lhs.x() + rhs.x(), lhs.y() + rhs.y());
  }

constexpr
point2
operator+(vector2 lhs, point2 rhs) noexcept
  {
    return point2(lhs.x() + rhs.x(), lhs.y() + rhs.y());
  }

constexpr
point2
operator+(point2 lhs, vector2 rhs) noexcept
  {
    return point2(lhs.x() + rhs.x(), lhs.y() + rhs.y());
  }

constexpr
vector2
operator-(vector2 lhs, vector2 rhs) noexcept
  {
    return vector2(lhs.x() - rhs.x(), lhs.y() - rhs.y());
  }

constexpr
point2
operator-(point2 lhs, vector2 rhs) noexcept
  {
    return point2(lhs.x() - rhs.x(), lhs.y() - rhs.y());
  }

constexpr
vector2
operator-(point2 lhs, point2 rhs) noexcept
  {
    return vector2(lhs.x() - rhs.x(), lhs.y() - rhs.y());
  }

constexpr
vector2
operator*(vector2 lhs, int rhs) noexcept
  {
    return vector2(lhs.x() * static_cast<float>(rhs), lhs.y() * static_cast<float>(rhs));
  }

constexpr
vector2
operator*(int lhs, vector2 rhs) noexcept
  {
    return vector2(static_cast<float>(lhs) * rhs.x(), static_cast<float>(lhs) * rhs.y());
  }

constexpr
vector2
operator*(vector2 lhs, float rhs) noexcept
  {
    return vector2(lhs.x() * rhs, lhs.y() * rhs);
  }

constexpr
vector2
operator*(float lhs, vector2 rhs) noexcept
  {
    return vector2(lhs * rhs.x(), lhs * rhs.y());
  }

constexpr
vector2
operator/(vector2 lhs, int rhs) noexcept
  {
    return vector2(lhs.x() / static_cast<float>(rhs), lhs.y() / static_cast<float>(rhs));
  }

constexpr
vector2
operator/(vector2 lhs, float rhs) noexcept
  {
    return vector2(lhs.x() / rhs, lhs.y() / rhs);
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
#endif
