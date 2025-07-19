#pragma once

#include <array>
#include <cmath>

#include "vertex.h"

namespace numerical_sandbox {

namespace nsb = numerical_sandbox;

// Forward declaration for deduction guide
template <std::size_t N>
class Vertex;

template <std::size_t N>
class Line {

  static_assert(N == 1 || N == 2 || N == 3, "Line only supports 1D, 2D, or 3D.");

public:

  Line(nsb::Vertex<N> v1, nsb::Vertex<N> v2);

  double length() const;

  // Returns a unit vector as std::array<double, N> in the direction from start_ to end_
  std::array<double, N> direction() const;

private:

  nsb::Vertex<N> start_;
  nsb::Vertex<N> end_;

};

// C++17 deduction guide for Line
template <std::size_t N>
Line(Vertex<N>, Vertex<N>) -> Line<N>;

// Implementation of Line constructor
template <std::size_t N>
inline numerical_sandbox::Line<N>::Line(numerical_sandbox::Vertex<N> v1, numerical_sandbox::Vertex<N> v2)
    : start_((v1.x() <= v2.x()) ? v1 : v2),
      end_((v1.x() <= v2.x()) ? v2 : v1) {}

template <std::size_t N>
inline double numerical_sandbox::Line<N>::length() const {
  if constexpr (N == 1) {
    return std::abs(end_.x() - start_.x());
  } else if constexpr (N == 2) {
    double dx = end_.x() - start_.x();
    double dy = end_.y() - start_.y();
    return std::sqrt(dx * dx + dy * dy);
  } else if constexpr (N == 3) {
    double dx = end_.x() - start_.x();
    double dy = end_.y() - start_.y();
    double dz = end_.z() - start_.z();
    return std::sqrt(dx * dx + dy * dy + dz * dz);
  }
}

template <std::size_t N>
inline std::array<double, N> numerical_sandbox::Line<N>::direction() const {
  std::array<double, N> direction{};
  double len = length();
  if constexpr (N >= 1) direction[0] = (end_.x() - start_.x()) / len;
  if constexpr (N >= 2) direction[1] = (end_.y() - start_.y()) / len;
  if constexpr (N == 3) direction[2] = (end_.z() - start_.z()) / len;
  return direction;
}

}  // namespace numerical_sandbox
