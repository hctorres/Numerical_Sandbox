#ifndef NUMERICAL_SANDBOX_MESH_VERTEX_H_
#define NUMERICAL_SANDBOX_MESH_VERTEX_H_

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

};

}  // namespace numerical_sandbox

#endif  // NUMERICAL_SANDBOX_MESH_VERTEX_H_