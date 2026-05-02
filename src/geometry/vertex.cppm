module;
#include <array>

export module vertex;

namespace numerical_sandbox {

export template <std::size_t N>
class Vertex {

  static_assert(N == 1 || N == 2 || N == 3, "Vertex only supports 1D, 2D, or 3D.");

 public:

  Vertex(double x) requires (N == 1) : coords_{ {x} } {}
  Vertex(double x, double y) requires (N == 2) : coords_{ {x, y} } {}
  Vertex(double x, double y, double z) requires (N == 3) : coords_{ {x, y, z} } {}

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
