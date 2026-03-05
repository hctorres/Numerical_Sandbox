module;
#include <cstddef>
#include <stdexcept>
#include <array>
#include <ranges>
#include <algorithm>

export module structured_mesh;

import mesh;

//#include <map>
//#include <memory>
//#include <string>
//#include <typeindex>
//#include <typeinfo>
//#include <unordered_set>
//#include <vector>
//#include <set>
// #include <iostream>
// #include <fstream>

//#include "cartesian_axis.h"
// #include "field.h"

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


//enum class FieldLocation;
//
//template <typename T>
//class Field;
//
//class StructuredMesh {
// public:
//  using VertexIndex = Index<IndexType::Vertex>;
//  using CellIndex = Index<IndexType::Cell>;
//
//  StructuredMesh(std::vector<double> verts);
//
//  // TODO Update for 2D and 3D
//  StructuredMesh(double x_min, double x_max, std::size_t n_cells);
//
//  std::size_t NVerts(void) const;
//
//  std::size_t NCells(void) const;
//
//  double Vertex(const VertexIndex &) const;
//
//  double CellCenter(const CellIndex &) const;
//
//  void Write(const std::string filename) const;
//
//  // template <typename T>
//  //bool CreateField(const std::string field_name, FieldLocation field_location);
//
//  // Move to cell
//  bool ValidCellIndex(const CellIndex &) const;
//
//  // Move to cell or index
//  bool CellIndex2IJK(const CellIndex &) const;
//
//  std::set<CellIndex> CellNeighbors(const CellIndex& idx) const;
//
// private:
//
//  CartesianAxis x_axis_;
//  CartesianAxis y_axis_;
//  CartesianAxis z_axis_;
//
//  //template <typename T>
//  //using field_set_t = std::unordered_set<std::shared_ptr<Field<T> > >;
//
//  //field_set_t<double> double_fields = {};
//
//  // std::unordered_set< std::shared_ptr< Field<double> > > feild_container =
//  // {}; using double_feild_container_t = std::unordered_set< std::shared_ptr<
//  // Field<double> > >;
//
//  // std::map< std::type_index(typeid(double)), std::unordered_set<
//  // std::shared_ptr< Field<double> > > = std::map<
//  // std::type_index(typeid(double)), field_set_t<double> > =
//};

}  // namespace numerical_sandbox