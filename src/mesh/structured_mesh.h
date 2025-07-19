#ifndef NUMERICAL_SANDBOX_MESH_STRUCTURED_MESH_H_
#define NUMERICAL_SANDBOX_MESH_STRUCTURED_MESH_H_

#include <map>
#include <memory>
#include <string>
#include <typeindex>
#include <typeinfo>
#include <unordered_set>
#include <vector>
#include <set>
// #include <iostream>
// #include <fstream>

#include "cartesian_axis.h"
// #include "field.h"

namespace numerical_sandbox {

enum class FieldLocation;

template <typename T>
class Field;

class StructuredMesh {
 public:
  using VertexIndex = Index<IndexType::Vertex>;
  using CellIndex = Index<IndexType::Cell>;

  StructuredMesh(std::vector<double> verts);

  // TODO Update for 2D and 3D
  StructuredMesh(double x_min, double x_max, std::size_t n_cells);

  std::size_t NVerts(void) const;

  std::size_t NCells(void) const;

  double Vertex(const VertexIndex &) const;

  double CellCenter(const CellIndex &) const;

  void Write(const std::string filename) const;

  // template <typename T>
  //bool CreateField(const std::string field_name, FieldLocation field_location);

  // Move to cell
  bool ValidCellIndex(const CellIndex &) const;

  // Move to cell or index
  bool CellIndex2IJK(const CellIndex &) const;

  std::set<CellIndex> CellNeighbors(const CellIndex& idx) const;

 private:

  CartesianAxis x_axis_;
  CartesianAxis y_axis_;
  CartesianAxis z_axis_;

  //template <typename T>
  //using field_set_t = std::unordered_set<std::shared_ptr<Field<T> > >;

  //field_set_t<double> double_fields = {};

  // std::unordered_set< std::shared_ptr< Field<double> > > feild_container =
  // {}; using double_feild_container_t = std::unordered_set< std::shared_ptr<
  // Field<double> > >;

  // std::map< std::type_index(typeid(double)), std::unordered_set<
  // std::shared_ptr< Field<double> > > = std::map<
  // std::type_index(typeid(double)), field_set_t<double> > =
};

}  // namespace numerical_sandbox

#endif  // NUMERICAL_SANDBOX_MESH_STRUCTURED_MESH_H_