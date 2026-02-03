#pragma once

#include <memory>
#include <cstddef>

#include "line.h"

namespace numerical_sandbox {

class Domain {
 public:
  virtual ~Domain() = default;
 
};

// Template-based StructuredDomain
template <std::size_t Dim>
class StructuredDomain {
  static_assert(Dim == 1 || Dim == 2 || Dim == 3, "StructuredDomain only supports dimensions 1, 2, or 3.");
};

// 1D specialization
template <>
class StructuredDomain<1> : public Domain {
 public:
  StructuredDomain(double x_min, double x_max, std::size_t n_cells_x);

  virtual ~StructuredDomain() = default;

 private:
  // 1D geometry and mesh members
  std::shared_ptr< Line<1> > geometry_;
  //std::shared_ptr< StructuredMesh > mesh_;
};

StructuredDomain<1>::StructuredDomain(double x_min, double x_max, std::size_t n_cells_x) {
    // Initialize 1D geometry and mesh here
    geometry_ = std::make_shared<Line<1>>(x_min, x_max);
    //mesh_ = std::make_shared<Mesh>(geometry_, n_cells_x);
}


//// 2D specialization
//template <>
//class StructuredDomain<2> : public Domain {
// public:
//  StructuredDomain(double x_min, double x_max, std::size_t n_cells_x,
//                   double y_min, double y_max, std::size_t n_cells_y);
//  virtual ~StructuredDomain() = default;
// private:
//  // 2D geometry and mesh members
//  std::shared_ptr<Rectangle> geometry_;
//  std::shared_ptr<Mesh> mesh_;
//};
//
//// 3D specialization
//template <>
//class StructuredDomain<3> : public Domain {
// public:
//  StructuredDomain(double x_min, double x_max, std::size_t n_cells_x,
//                   double y_min, double y_max, std::size_t n_cells_y,
//                   double z_min, double z_max, std::size_t n_cells_z);
//  virtual ~StructuredDomain() = default;
// private:
//  std::shared_ptr<RectangularPrism> geometry;
//  std::shared_ptr<Mesh> mesh_;
//};

}  // namespace numerical_sandbox