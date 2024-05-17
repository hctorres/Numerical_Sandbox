#ifndef NUMERICAL_SANDBOX_FIELD_FIELD_H
#define NUMERICAL_SANDBOX_FIELD_FIELD_H

#include <string>
#include <vector>
// #include <iostream>
// #include <fstream>

#include "structured_mesh.h"

namespace numerical_sandbox {

enum class FieldLocation { CellCentered, FaceCentered };

// class StructuredMesh;

template <typename T>
class Field {
 public:
  Field(const std::string field_name, const StructuredMesh* const m,
        const FieldLocation field_location);

  const std::string name;
  const StructuredMesh* const mesh;
  const FieldLocation location;
  std::vector<T> data;

  bool operator==(const Field<T>&) const = default;

  // template <typename T2>
  // bool operator==(const Field<T2>&) const = default;

 private:
};

template <typename T>
Field<T>::Field(const std::string field_name, const StructuredMesh* const m,
                const FieldLocation field_location)
    : name(field_name), mesh(m), location(field_location) {
  if (field_location == FieldLocation::CellCentered) {
    data = std::vector<double>(mesh->NCells());
  } else {
    throw std::invalid_argument("Invalid Input");
  }
}

}  // namespace numerical_sandbox

#endif  // NUMERICAL_SANDBOX_FIELD_FIELD_H