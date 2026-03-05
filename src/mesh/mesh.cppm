module;
#include <cstddef>

export module mesh;

//#include "vertex.h"
//#include "grid.h"
//#include "uniform_cartesian_grid.h"
//#include "grid_point.h"
//#include "cartesian_geometry.h"
//#include "uniform_axis.h"

namespace numerical_sandbox {

// Template-based Mesh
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

//// Template-based StructuredMesh
//template <std::size_t SpatialDimension>
//class StructuredMesh : public Mesh<SpatialDimension> {
//};
//
//// 1D specialization
//template <>
//class StructuredMesh<1> : public Mesh<1> {
// public:
//  StructuredMesh() = default;
////  StructuredMesh(std::shared_ptr<Line<1>> geometry) : Mesh<1>(geometry) {}
//  virtual ~StructuredMesh() = default;
////  virtual std::size_t NCell(void) const = 0;
////  virtual std::size_t NCellI(void) const = 0;
////  virtual std::size_t NCellJ(void) const = 0;
////  virtual std::size_t NCellK(void) const = 0;
////
////  virtual std::size_t NFaces(void) const = 0;
////
////  virtual std::size_t NVerts(void) const = 0;
//};

//// 2D specialization
//template <>
//class StructuredMesh<2> : public Mesh<2> {
// public:
//  StructuredMesh(std::shared_ptr<Geometry> geometry) : Mesh<2>(geometry) {}
//  virtual ~StructuredMesh() = default;
//  virtual std::size_t NCells(void) const = 0;
//  virtual std::size_t NFaces(void) const = 0;
//  virtual std::size_t NVerts(void) const = 0;
//};
//
//// 3D specialization
//template <>
//class StructuredMesh<3> : public Mesh<3> {
// public:
//  StructuredMesh(std::shared_ptr<Geometry> geometry) : Mesh<3>(geometry) {}
//  virtual ~StructuredMesh() = default;
//  virtual std::size_t NCells(void) const = 0;
//  virtual std::size_t NFaces(void) const = 0;
//  virtual std::size_t NVerts(void) const = 0;
//};

//template <std::size_t SpatialDimension>
//class CartesianMeshBase {
//public:
//  CartesianMeshBase(std::shared_ptr<CartesianGeometry<SpatialDimension>> geometry,
//           const std::array<std::size_t, SpatialDimension>& n_cells)
//    : geometry_(geometry), n_cells_per_dim_(n_cells) {}
//protected:
//  std::shared_ptr<CartesianGeometry<SpatialDimension>> geometry_;
//  std::array<std::size_t, SpatialDimension> n_cells_per_dim_;
//};
//
//template <std::size_t SpatialDimension>
//class CartesianMesh : public CartesianMeshBase<SpatialDimension>, public StructuredMesh<SpatialDimension> {
//public:
//    CartesianMesh(std::shared_ptr<CartesianGeometry<SpatialDimension>> geometry,
//                 const std::array<std::size_t, SpatialDimension>& n_cells)
//        : CartesianMeshBase<SpatialDimension>(geometry, n_cells) {}
//    virtual ~CartesianMesh() = default;
//};
//
//// 1D specialization
//template <>
//class CartesianMesh<1> : public CartesianMeshBase<1>, public StructuredMesh<1> {
//public:
//    CartesianMesh(std::shared_ptr<CartesianGeometry<1>> geometry, std::size_t n_cell_x)
//        : CartesianMeshBase<1>(geometry, std::array<std::size_t, 1>{n_cell_x}) {
//        if (geometry == nullptr) {
//            throw std::invalid_argument("Geometry pointer cannot be null.");
//        }
//        if (n_cell_x == 0) {
//            throw std::invalid_argument("n_cell_x must be greater than 0.");
//        }
//    }
//    virtual ~CartesianMesh() = default;
//
//    std::size_t NCellX() const { return n_cells_per_dim_[0]; }
//    std::size_t NVertX() const { return NCellX() + 1; }
//    std::size_t NFaceX() const { return NCellX() + 1; }
//
//    std::size_t NVert() const override final { return NVertX(); }
//    std::size_t NFace() const override final { return NFaceX(); }
//    std::size_t NCell() const override final { return NCellX(); }
//};
//
//template <std::size_t SpatialDimension>
//class UniformCartesianMesh : public CartesianMesh<SpatialDimension> {
//public:
//    UniformCartesianMesh(std::shared_ptr<CartesianGeometry<SpatialDimension>> geometry,
//                         const std::array<std::size_t, SpatialDimension>& n_cells)
//        : CartesianMesh<SpatialDimension>(geometry, n_cells) {}
//    virtual ~UniformCartesianMesh() = default;
//private:
//    UniformCartesianGrid<SpatialDimension> vertex_grid_;
//};
//
//template <>
//class UniformCartesianMesh<1> : public CartesianMesh<1> {
//public:
//    UniformCartesianMesh(std::shared_ptr<CartesianGeometry<1>> geometry, std::size_t n_cell_x)
//        : CartesianMesh<1>(geometry, n_cell_x), vertex_grid_(geometry->XMin(), geometry->XMax(), n_cell_x) {}
//    virtual ~UniformCartesianMesh() = default;
//
//    GridPoint<1> Vertex(std::size_t i) const {
//        if (!ValidVertexIndex(i)) {
//            throw std::out_of_range("Index out of range.");
//        }
//        return vertex_grid_.Point(i);
//    }
//
//    GridPoint<1> Face(std::size_t i) const {
//        if (!ValidFaceIndex(i)) {
//            throw std::out_of_range("Index out of range.");
//        }
//        return Vertex(i);
//    }
//
//    GridPoint<1> CellCenter(std::size_t i) const {
//        if (!ValidCellIndex(i)) {
//            throw std::out_of_range("Index out of range.");
//        }
//        return GridPoint<1>((Vertex(i).x + Vertex(i + 1).x)/2.0);
//    }
//
//    // Uniform grid spacing, so Dx is constant
//    double Dx() const {
//        return vertex_grid_.Dx();
//    }
//
//    // Should put this in non-uniform CartesianMesh specialization, but we can just return the uniform Dx for now
//    double Dx(std::size_t i) const {
//        if (!ValidCellIndex(i)) {
//            throw std::out_of_range("Index out of range.");
//        }
//        return vertex_grid_.Dx(i);
//    }
//
//    bool ValidVertexIndex(std::size_t i) const {
//        return vertex_grid_.ValidIndex(i);
//    }
//
//    bool ValidFaceIndex(std::size_t i) const {
//        // Vertices and faces are the same in 1D, so we can just check vertex index validity
//        return ValidVertexIndex(i);
//    }
//
//    bool ValidCellIndex(std::size_t i) const {
//        return ValidVertexIndex(i) && ValidVertexIndex(i + 1);
//    }
//
//private:
//    UniformCartesianGrid<1> vertex_grid_;
//};

//// Template-based UniformCartesianMesh
//template <std::size_t SpatialDimension>
//class UniformCartesianMesh : public CartesianMesh<SpatialDimension> {
//  static_assert(SpatialDimension == 1 || SpatialDimension == 2 || SpatialDimension == 3, "UniformCartesianMesh only supports dimensions 1, 2, or 3.");
//};
//
//// 1D specialization
//template <>
//class UniformCartesianMesh<1> : public CartesianMesh<1> {
// public:
//  UniformCartesianMesh(std::shared_ptr<CartesianGeometry<1> > geometry, std::size_t n_cells)
//      : CartesianMesh<1>(geometry), n_cells_(n_cells) {}
//  virtual ~UniformCartesianMesh() = default;
//  // Implement or override methods as needed
//  std::size_t NCells(void) const override { return n_cells_; }
//  std::size_t NFaces(void) const override { return n_cells_ + 1; }
//  std::size_t NVerts(void) const override { return n_cells_ + 1; }
// private:
//  std::size_t n_cells_;
//};

}  // namespace numerical_sandbox