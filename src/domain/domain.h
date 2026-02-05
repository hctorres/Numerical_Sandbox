#pragma once

#include <memory>
#include <cstddef>

#include "line.h"

namespace numerical_sandbox {

template <std::size_t SpatialDimension>
class Domain {
  static_assert(SpatialDimension == 1 || SpatialDimension == 2 || SpatialDimension == 3, "Domain only supports dimensions 1, 2, or 3.");
 public:
  virtual ~Domain() = default;

  std::size_t SpatialDimension() const { return spatial_dimension_; }

  std::shared_ptr< Geometry<SpatialDimension> > Geometry() const { return geometry_; }
  std::shared_ptr< Mesh<SpatialDimension> > Mesh() const { return mesh_; }

  protected:
    std::shared_ptr< Geometry<SpatialDimension> > geometry_;
    std::shared_ptr< Mesh<SpatialDimension> > mesh_;
    const std::size_t spatial_dimension_ = SpatialDimension;
};

// Template-based StructuredDomain
template <std::size_t SpatialDimension>
class StructuredDomain : public Domain<SpatialDimension> {
  static_assert(SpatialDimension == 1 || SpatialDimension == 2 || SpatialDimension == 3, "StructuredDomain only supports dimensions 1, 2, or 3.");
  public:
    virtual ~StructuredDomain() = default;

    std::shared_ptr< Geometry<SpatialDimension> > Geometry() const {
        return structured_geometry_;
    }

  protected:
    // Additional members for structured domains can be added here
    std::shared_ptr< StructuredMesh<SpatialDimension> > structured_mesh_;
    std::shared_ptr< Geometry<SpatialDimension> > structured_geometry_;
};

// 1D specialization
template <>
class StructuredDomain<1> : public Domain<1> {
 public:
  StructuredDomain(const double x_min, const double x_max, const std::size_t n_cells_x);

  virtual ~StructuredDomain() = default;

 private:
  // 1D geometry and mesh members
  std::shared_ptr< Line<1> > structured_geometry_;
  //std::shared_ptr< StructuredMesh > mesh_;
};

StructuredDomain<1>::StructuredDomain(const double x_min, const double x_max, const std::size_t n_cells_x) {
    // Raise invalid argument errors as needed
    if (x_max <= x_min) {
        throw std::invalid_argument("x_max must be greater than x_min.");
    }
    if (n_cells_x == 0) {
        throw std::invalid_argument("n_cells_x must be greater than 0.");
    }

    // Initialize 1D geometry and mesh here
    geometry_ = std::make_shared<Line<1>>(x_min, x_max);
    mesh_ = std::make_shared< UniformCartesianMesh<1> >(geometry_, n_cells_x);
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