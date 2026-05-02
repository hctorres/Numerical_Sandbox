module;
#include <array>
#include <cmath>

export module line;

import vertex;

namespace numerical_sandbox {

export template <std::size_t N>
class Line {

  static_assert(N == 1 || N == 2 || N == 3, "Line only supports 1D, 2D, or 3D.");

public:

  Line(Vertex<N> start_vertex, Vertex<N> end_vertex);

  double Length() const;

  // Returns a unit vector as std::array<double, N> in the Direction from start_ to end_
  std::array<double, N> Direction() const;

  Vertex<N> Start() const;

  Vertex<N> End() const;

  std::array<Vertex<N>, 2> Vertices() const;

  Vertex<N> Midpoint() const;

private:

  Vertex<N> start_;
  Vertex<N> end_;

};

// C++17 deduction guide for Line
template <std::size_t N>
Line(Vertex<N>, Vertex<N>) -> Line<N>;

template <std::size_t N>
inline Line<N>::Line(Vertex<N> start_vertex, Vertex<N> end_vertex)
    : start_(start_vertex), end_(end_vertex) {}

template <std::size_t N>
inline double Line<N>::Length() const {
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
inline std::array<double, N> Line<N>::Direction() const {
  std::array<double, N> direction{};
  double len = Length();
  if constexpr (N >= 1) direction[0] = (end_.x() - start_.x()) / len;
  if constexpr (N >= 2) direction[1] = (end_.y() - start_.y()) / len;
  if constexpr (N == 3) direction[2] = (end_.z() - start_.z()) / len;
  return direction;
}

template <std::size_t N>
Vertex<N> Line<N>::Start() const { return start_; }

template <std::size_t N>
Vertex<N> Line<N>::End() const { return end_; }

template <std::size_t N>
Vertex<N> Line<N>::Midpoint() const {
  return start_ + ((end_ - start_) * 0.5);
}

template <std::size_t N>
std::array<Vertex<N>, 2> Line<N>::Vertices() const {
    return {start_, end_};
}

}  // namespace numerical_sandbox
