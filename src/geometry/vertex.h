#pragma once

#include <array>

namespace numerical_sandbox {

template <std::size_t N>
class Vertex {

  static_assert(N == 1 || N == 2 || N == 3, "Vertex only supports 1D, 2D, or 3D.");

 public:

  // Overloaded constructors for 1D, 2D, and 3D using the SFINAE (Substitution Failure Is Not An Error) trick
  // 1D
  template <typename T = void>
  Vertex(double x, typename std::enable_if<N == 1, T>::type* = nullptr)
      : coords_{ {x} } {}

  // 2D
  template <typename T = void>
  Vertex(double x, double y, typename std::enable_if<N == 2, T>::type* = nullptr)
      : coords_{ {x, y} } {}

  // 3D
  template <typename T = void>
  Vertex(double x, double y, double z, typename std::enable_if<N == 3, T>::type* = nullptr)
      : coords_{ {x, y, z} } {}

  double x() const { static_assert(N >= 1, "No x coordinate"); return coords_[0]; }
  double y() const { static_assert(N >= 2, "No y coordinate for this dimension"); return coords_[1]; }
  double z() const { static_assert(N >= 3, "No z coordinate for this dimension"); return coords_[2]; }

  const std::array<double, N>& coords() const { return coords_; }

 private:
  std::array<double, N> coords_;

 public:
    // Lexicographical comparison for STL containers
    bool operator<(const Vertex& other) const {
        return coords_ < other.coords_;
    }

    // Equality comparison for tests and STL
    bool operator==(const Vertex& other) const {
        return coords_ == other.coords_;
    }

    // Subtract two vertices
    Vertex operator-(const Vertex& other) const {
        Vertex result(*this);
        for (std::size_t i = 0; i < N; ++i) {
            result.coords_[i] -= other.coords_[i];
        }
        return result;
    }

    // Add two vertices
    Vertex operator+(const Vertex& other) const {
        Vertex result(*this);
        for (std::size_t i = 0; i < N; ++i) {
            result.coords_[i] += other.coords_[i];
        }
        return result;
    }

    // Scalar multiplication
    Vertex operator*(double scalar) const {
        Vertex result(*this);
        for (std::size_t i = 0; i < N; ++i) {
            result.coords_[i] *= scalar;
        }
        return result;
    }

};

}  // namespace numerical_sandbox
