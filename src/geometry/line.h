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

  Line(nsb::Vertex<N> start_vertex, nsb::Vertex<N> end_vertex);

  double Length() const;

  // Returns a unit vector as std::array<double, N> in the Direction from start_ to end_
  std::array<double, N> Direction() const;

  nsb::Vertex<N> Start() const;

  nsb::Vertex<N> End() const;

  std::array<nsb::Vertex<N>, 2> Vertices() const;

  nsb::Vertex<N> Midpoint() const;

private:

  nsb::Vertex<N> start_;
  nsb::Vertex<N> end_;

};

// C++17 deduction guide for Line
template <std::size_t N>
Line(Vertex<N>, Vertex<N>) -> Line<N>;

// Implementation of Line constructor
template <std::size_t N>
inline numerical_sandbox::Line<N>::Line(numerical_sandbox::Vertex<N> start_vertex, numerical_sandbox::Vertex<N> end_vertex)
    : start_(start_vertex), end_(end_vertex) {}

template <std::size_t N>
inline double numerical_sandbox::Line<N>::Length() const {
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
inline std::array<double, N> numerical_sandbox::Line<N>::Direction() const {
  std::array<double, N> direction{};
  double len = Length();
  if constexpr (N >= 1) direction[0] = (end_.x() - start_.x()) / len;
  if constexpr (N >= 2) direction[1] = (end_.y() - start_.y()) / len;
  if constexpr (N == 3) direction[2] = (end_.z() - start_.z()) / len;
  return direction;
}

template <std::size_t N>
numerical_sandbox::Vertex<N> numerical_sandbox::Line<N>::Start() const { return start_; }

template <std::size_t N>
numerical_sandbox::Vertex<N> numerical_sandbox::Line<N>::End() const { return end_; }

template <std::size_t N>
numerical_sandbox::Vertex<N> numerical_sandbox::Line<N>::Midpoint() const { 
  return start_ + ((end_ - start_) * 0.5);
}

template <std::size_t N>
std::array<nsb::Vertex<N>, 2 > numerical_sandbox::Line<N>::Vertices() const {
    return {start_, end_};
}

}  // namespace numerical_sandbox
