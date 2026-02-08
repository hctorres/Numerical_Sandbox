#pragma once

namespace numerical_sandbox {

// Template-based Mesh
template <std::size_t SpatialDimension>
class Mesh {
  static_assert(SpatialDimension == 1 || SpatialDimension == 2 || SpatialDimension == 3, "Mesh only supports dimensions 1, 2, or 3.");
 public:
  virtual ~Mesh() = default;
  virtual std::size_t NCell(void) const = 0;
  virtual std::size_t NFace(void) const = 0;
  virtual std::size_t NVert(void) const = 0;
};


// Template-based StructuredMesh
template <std::size_t SpatialDimension>
class StructuredMesh : public Mesh<SpatialDimension> {
};

// 1D specialization
template <>
class StructuredMesh<1> : public Mesh<1> {
 public:
  StructuredMesh() = default;
//  StructuredMesh(std::shared_ptr<Line<1>> geometry) : Mesh<1>(geometry) {}
  virtual ~StructuredMesh() = default;
//  virtual std::size_t NCell(void) const = 0;
//  virtual std::size_t NCellI(void) const = 0;
//  virtual std::size_t NCellJ(void) const = 0;
//  virtual std::size_t NCellK(void) const = 0;
//
//  virtual std::size_t NFaces(void) const = 0;
//
//  virtual std::size_t NVerts(void) const = 0;
};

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

template <std::size_t SpatialDimension>
class CartesianMeshBase {
public:
  CartesianMeshBase(std::shared_ptr<CartesianGeometry<SpatialDimension>> geometry,
           const std::array<std::size_t, SpatialDimension>& n_cells)
    : geometry_(geometry), n_cells_per_dim_(n_cells) {}
protected:
  std::shared_ptr<CartesianGeometry<SpatialDimension>> geometry_;
  std::array<std::size_t, SpatialDimension> n_cells_per_dim_;
};

template <std::size_t SpatialDimension>
class CartesianMesh : public CartesianMeshBase<SpatialDimension>, public StructuredMesh<SpatialDimension> {
public:
    CartesianMesh(std::shared_ptr<CartesianGeometry<SpatialDimension>> geometry,
                 const std::array<std::size_t, SpatialDimension>& n_cells)
        : CartesianMeshBase<SpatialDimension>(geometry, n_cells) {}
    virtual ~CartesianMesh() = default;
};

// 1D specialization
template <>
class CartesianMesh<1> : public CartesianMeshBase<1>, public StructuredMesh<1> {
public:
    CartesianMesh(std::shared_ptr<CartesianGeometry<1>> geometry, std::size_t n_cell_x)
        : CartesianMeshBase<1>(geometry, std::array<std::size_t, 1>{n_cell_x}) {
        if (geometry == nullptr) {
            throw std::invalid_argument("Geometry pointer cannot be null.");
        }
        if (n_cell_x == 0) {
            throw std::invalid_argument("n_cell_x must be greater than 0.");
        }
    }
    virtual ~CartesianMesh() = default;

    std::size_t NCellX() const { return n_cells_per_dim_[0]; }
    std::size_t NVertX() const { return NCellX() + 1; }
    std::size_t NFaceX() const { return NCellX() + 1; }

    std::size_t NVert() const override final { return NVertX(); }
    std::size_t NFace() const override final { return NFaceX(); }
    std::size_t NCell() const override final { return NCellX(); }
};

template <std::size_t SpatialDimension>
class UniformCartesianMesh : public CartesianMesh<SpatialDimension> {
public:
    UniformCartesianMesh(std::shared_ptr<CartesianGeometry<SpatialDimension>> geometry,
                         const std::array<std::size_t, SpatialDimension>& n_cells)
        : CartesianMesh<SpatialDimension>(geometry, n_cells) {}
    virtual ~UniformCartesianMesh() = default;
};

template <>
class UniformCartesianMesh<1> : public CartesianMesh<1> {
public:
    UniformCartesianMesh(std::shared_ptr<CartesianGeometry<1>> geometry, std::size_t n_cell_x)
        : CartesianMesh<1>(geometry, n_cell_x) {}
    virtual ~UniformCartesianMesh() = default;
};  

class UniformAxis {
public:
    UniformAxis(double min, double max, std::size_t n_steps) : min_(min), max_(max), n_steps_(n_steps) {
        if (max <= min) {
            throw std::invalid_argument("max must be greater than min.");
        }
        if (n_steps == 0) {
            throw std::invalid_argument("n_steps must be greater than 0."); 
        }
    } 

    std::size_t NumPoints() const { return n_steps_ + 1; }

    double Point(std::size_t i) const {
        if (!ValidIndex(i)) {
            throw std::out_of_range("Index out of range.");
        }
        return min_ + i * StepSize();
    }

    double StepSize() const { return (max_ - min_) / n_steps_; }

    bool ValidIndex(std::size_t i) const { return i <= n_steps_; }

private:    
    double min_;
    double max_;
    std::size_t n_steps_;
};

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