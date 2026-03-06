module;
#include <cstddef>

export module mesh;

namespace numerical_sandbox {

export template <std::size_t SpatialDimension>
class Mesh {
  static_assert(SpatialDimension == 1 || SpatialDimension == 2 || SpatialDimension == 3, "Mesh only supports dimensions 1, 2, or 3.");
 public:
  virtual ~Mesh() = default;
  constexpr std::size_t GetSpatialDimension() const { return spatial_dimension_; }
  virtual std::size_t NCells(void) const = 0;
  virtual std::size_t NFaces(void) const = 0;
  virtual std::size_t NVerts(void) const = 0;
private:
  static constexpr std::size_t spatial_dimension_ = SpatialDimension;
};

export template <>
class Mesh<1> {
 public:  
  virtual ~Mesh() = default;
  constexpr std::size_t GetSpatialDimension() const { return 1; }
  virtual std::size_t NCells(void) const = 0;
  virtual std::size_t NFaces(void) const = 0;
  virtual std::size_t NVerts(void) const = 0;
};

}  // namespace numerical_sandbox