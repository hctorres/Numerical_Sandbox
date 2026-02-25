#pragma once

#include <cstddef>
#include <map>
#include <string>

namespace numerical_sandbox {

enum BoundaryCondition {
    Periodic,
    Dirichlet,
    Neumann,
    Robin
};

template <std::size_t SpatialDimension>
class DomainGeometry {

  static_assert(SpatialDimension == 1 || SpatialDimension == 2 || SpatialDimension == 3, "Domain only supports dimensions 1, 2, or 3.");

 public:
  DomainGeometry() = default;
  virtual ~DomainGeometry() = default;

  constexpr std::size_t GetSpatialDimension() { return spatial_dimension_; }

  void SetBoundaryCondition(const std::string& name, BoundaryCondition condition) {
    boundary_conditions_[name] = condition;
  }

  BoundaryCondition GetBoundaryCondition(const std::string& name) const {
    if (boundary_conditions_.contains(name)) {
      return boundary_conditions_.at(name);
    } else {
      throw std::invalid_argument("Boundary condition not found for name: " + name);
    }
  }

 protected:
  static constexpr const std::size_t spatial_dimension_ = SpatialDimension;
  std::map<std::string, BoundaryCondition> boundary_conditions_;
};

template <>
class DomainGeometry<1> {
 public:
  DomainGeometry() = default;
  virtual ~DomainGeometry() = default;

  constexpr std::size_t GetSpatialDimension() { return 1; }

  void SetBoundaryCondition(const std::string& name, BoundaryCondition condition) {
    boundary_conditions_[name] = condition;
  }

  BoundaryCondition GetBoundaryCondition(const std::string& name) const {
    if (boundary_conditions_.contains(name)) {
      return boundary_conditions_.at(name);
    } else {
      throw std::invalid_argument("Boundary condition not found for name: " + name);
    }
  }

 private:
  std::map<std::string, BoundaryCondition> boundary_conditions_;
};


}  // namespace numerical_sandbox