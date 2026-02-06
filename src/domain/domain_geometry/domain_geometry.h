#pragma once

#include <cstddef>

namespace numerical_sandbox {

template <std::size_t SpatialDimension>
class DomainGeometry {

  static_assert(SpatialDimension == 1 || SpatialDimension == 2 || SpatialDimension == 3, "Domain only supports dimensions 1, 2, or 3.");

 public:
  DomainGeometry() : spatial_dimension_(SpatialDimension)  {};
  virtual ~DomainGeometry() = default;

  std::size_t GetSpatialDimension() const { return spatial_dimension_; }

  protected:
    const std::size_t spatial_dimension_;
};

template <std::size_t SpatialDimension>
class StructuredDomainGeometry : public DomainGeometry<SpatialDimension> {
 public:
  virtual ~StructuredDomainGeometry() = default;

 protected:
    // Additional members for structured domain geometries can be added here
};

//template <>
//class StructuredDomainGeometry<1> : public DomainGeometry<1> {
// public:
//  StructuredDomainGeometry(const double i_min, const double i_max) {
//    if (i_max <= i_min) {
//      throw std::invalid_argument("i_max must be greater than i_min.");
//    }
//
//    i_min_ = i_min;
//    i_max_ = i_max;
//  };
//
//  virtual ~StructuredDomainGeometry() = default;
//
//  double IMin() const { return i_min_; }
//  double IMax() const { return i_max_; }
//
// private:
//  // 1D geometry members
//  double i_min_, i_max_;
//};


//// Template-based StructuredDomain
//template <std::size_t SpatialDimension>
//class CartesianGeometry : public DomainGeometry<SpatialDimension> {
//
//  static_assert(SpatialDimension == 1 || SpatialDimension == 2 || SpatialDimension == 3, "CartesianGeometry only supports dimensions 1, 2, or 3.");
//
// public:
//  CartesianGeometry() : DomainGeometry<SpatialDimension>() {};
//
//  // Overloaded constructors for 1D, 2D, and 3D using the SFINAE (Substitution Failure Is Not An Error) trick
//  // 1D
//  template <typename T = void>
//  CartesianGeometry(double x_min, double x_max, typename std::enable_if<SpatialDimension == 1, T>::type* = nullptr)
//      : DomainGeometry<SpatialDimension>(), x_min_(x_min), x_max_(x_max) {
//
//        if (x_max <= x_min) {
//          std::raise invalid_argument("x_max must be greater than x_min");
//        }
//
//        geometry_ = std::make_shared< Line<SpatialDimension> >(Vertex<SpatialDimension>(x_min), Vertex<SpatialDimension>(x_max));
//      }
//
//  // 2D
//  template <typename T = void>
//  CartesianGeometry(double x_min, double x_max, double y_min, double y_max, typename std::enable_if<SpatialDimension == 2, T>::type* = nullptr)
//      : DomainGeometry<SpatialDimension>() {}
//
//  // 3D
//  template <typename T = void>
//  CartesianGeometry(double x_min, double x_max, double y_min, double y_max, double z_min, double z_max, typename std::enable_if<SpatialDimension == 3, T>::type* = nullptr)
//      : DomainGeometry<SpatialDimension>() {}
//
//  double XMin() const { static_assert(SpatialDimension >= 1, "No x coordinate"); return x_min_; }
//  double XMax() const { static_assert(SpatialDimension >= 1, "No x coordinate"); return x_max_; }
//  double YMin() const { static_assert(SpatialDimension >= 2, "No y coordinate for this dimension"); return y_min_; }
//  double YMax() const { static_assert(SpatialDimension >= 2, "No y coordinate for this dimension"); return y_max_; }
//  double ZMin() const { static_assert(SpatialDimension >= 3, "No z coordinate for this dimension"); return z_min_; }
//  double ZMax() const { static_assert(SpatialDimension >= 3, "No z coordinate for this dimension"); return z_max_; }
//
//  private:
//    double x_min_, x_max_, y_min_, y_max_, z_min_, z_max_;
//    std::shared_ptr< Line<SpatialDimension> > geometry_;
//};

}  // namespace numerical_sandbox