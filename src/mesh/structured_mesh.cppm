module;
#include <cstddef>
#include <stdexcept>
#include <array>
#include <ranges>
#include <algorithm>

export module structured_mesh;

import mesh;

namespace numerical_sandbox {

export template <std::size_t SpatialDimension>
class StructuredMesh : public Mesh<SpatialDimension> {
 public:
  StructuredMesh(const std::array<std::size_t, SpatialDimension>& num_cells) : num_cells_(num_cells) {

    if (std::ranges::any_of(num_cells_, [](std::size_t n){ return n == 0; })) {
    throw std::invalid_argument("Number of cells in each dimension must be greater than 0.");
    }

  }

  virtual ~StructuredMesh() = default;

 private:
  std::array<std::size_t, SpatialDimension> num_cells_;
};

// 1D specialization
export template <>
class StructuredMesh<1> : public Mesh<1> {
 public:
  StructuredMesh(std::array<std::size_t, 1> num_cells_i) : num_cells_(num_cells_i) {}
  StructuredMesh(std::size_t num_cells_i) : num_cells_{{num_cells_i}} {}
  virtual ~StructuredMesh() = default;

  // From Mesh interface
  std::size_t NCells() const override final { return NCellsI(); }
  std::size_t NFaces() const override final { return NFacesI(); }
  std::size_t NVerts() const override final { return NVertsI(); }

  // Additional methods specific to 1D structured grids
  std::size_t NCellsI() const { return num_cells_[0]; }
  std::size_t NFacesI() const { return num_cells_[0] + 1; }
  std::size_t NVertsI() const { return num_cells_[0] + 1; }
  bool ValidCellIndex(std::size_t i) const { return i < NCellsI(); }
  bool ValidFaceIndex(std::size_t i) const { return i < NFacesI(); }
  bool ValidVertexIndex(std::size_t i) const { return i < NVertsI(); }

 private:
  std::array<std::size_t, 1> num_cells_;

};

}  // namespace numerical_sandbox