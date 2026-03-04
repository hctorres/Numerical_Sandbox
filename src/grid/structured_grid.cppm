module;
#include <cstddef>

export module structured_grid;

import grid;
import grid_point;

namespace numerical_sandbox {

// Template-based StructuredGrid
export template <std::size_t SpatialDimension>
class StructuredGrid : public Grid<SpatialDimension> {
 public:
  virtual ~StructuredGrid() = default;
};

// 1D specialization
export template <>
class StructuredGrid<1> : public Grid<1> {
 public:
  StructuredGrid(std::size_t num_points_i) : num_points_i_(num_points_i) {}
  virtual ~StructuredGrid() = default;

  // From Grid interface
  std::size_t NumPoints() const override final { return NumPointsI(); }
  bool ValidIndex(std::size_t i) const override final { return i < NumPointsI(); }

  // Additional methods specific to 1D structured grids
  std::size_t NumPointsI() const { return num_points_i_; }

 private:
  std::size_t num_points_i_;  

};

// 2D specialization
export template <>
class StructuredGrid<2> : public Grid<2> {
 public:
  StructuredGrid(std::size_t num_points_i, std::size_t num_points_j) : num_points_i_(num_points_i), num_points_j_(num_points_j) {}
  virtual ~StructuredGrid() = default;
  // From Grid interface
  std::size_t NumPoints() const override final { return NumPointsI() * NumPointsJ(); }  
  bool ValidIndex(std::size_t i, std::size_t j) const { return i < NumPointsI() && j < NumPointsJ(); }

  // Additional methods specific to 2D structured grids
  virtual GridPoint<2> Point(std::size_t i, std::size_t j) const = 0;  // Pure virtual method to be implemented by derived classes
  std::size_t NumPointsI() const { return num_points_i_; }
  std::size_t NumPointsJ() const { return num_points_j_; }

 private:
  std::size_t num_points_i_;
  std::size_t num_points_j_;
};

}  // namespace numerical_sandbox   