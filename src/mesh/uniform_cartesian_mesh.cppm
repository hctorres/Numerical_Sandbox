module;
#include <array>
#include <concepts>
#include <cstddef>
#include <utility>

export module uniform_cartesian_mesh;

import cartesian_mesh;
import grid_point;
import uniform_axis;
import uniform_cartesian_grid;

namespace numerical_sandbox {

export template <std::size_t SpatialDimension>
  requires (SpatialDimension >= 1 && SpatialDimension <= 3)
class UniformCartesianMesh : public CartesianMesh<SpatialDimension> {
 public:
  // Canonical constructor — takes one UniformAxis per dimension. Validation
  // (max > min, n_steps > 0) is enforced by UniformAxis and inherited by the
  // CartesianMesh cell-count check via ExtractNumCells.
  explicit UniformCartesianMesh(std::array<UniformAxis, SpatialDimension> axes)
      : CartesianMesh<SpatialDimension>(ExtractNumCells(axes)),
        vertex_grid_(std::move(axes)) {}

  // 1D convenience constructor.
  UniformCartesianMesh(double x_min, double x_max, std::size_t n_cell_x)
    requires (SpatialDimension == 1)
      : UniformCartesianMesh(std::array<UniformAxis, 1>{
            UniformAxis(x_min, x_max, n_cell_x)}) {}

  // 2D convenience constructor.
  UniformCartesianMesh(double x_min, double x_max, std::size_t n_cell_x,
                       double y_min, double y_max, std::size_t n_cell_y)
    requires (SpatialDimension == 2)
      : UniformCartesianMesh(std::array<UniformAxis, 2>{
            UniformAxis(x_min, x_max, n_cell_x),
            UniformAxis(y_min, y_max, n_cell_y)}) {}

  // Flat vertex accessor. UniformCartesianGrid::Point(flat) does its own
  // bounds check and throws std::out_of_range on invalid flat indices.
  GridPoint<SpatialDimension> Vertex(std::size_t flat_index) const {
    return vertex_grid_.Point(flat_index);
  }

  // Multi-index vertex. SpatialDimension >= 2 so it does not collide with the
  // flat Vertex(std::size_t) at SpatialDimension == 1.
  template <std::convertible_to<std::size_t>... Idx>
    requires (sizeof...(Idx) == SpatialDimension && SpatialDimension >= 2)
  GridPoint<SpatialDimension> Vertex(Idx... idx) const {
    return vertex_grid_.Point(idx...);
  }

 private:
  static std::array<std::size_t, SpatialDimension> ExtractNumCells(
      const std::array<UniformAxis, SpatialDimension>& axes) {
    std::array<std::size_t, SpatialDimension> out{};
    for (std::size_t k = 0; k < SpatialDimension; ++k) {
      out[k] = axes[k].NumPoints() - 1;
    }
    return out;
  }

  UniformCartesianGrid<SpatialDimension> vertex_grid_;
};

}  // namespace numerical_sandbox
