#ifndef NUMERICAL_SANDBOX_CASE_CASE_H_
#define NUMERICAL_SANDBOX_CASE_CASE_H_

#include <memory>
#include <string>
#include <unordered_set>
#include <set>
#include <set>

#include "structured_mesh.h"
#include "field.h"

namespace numerical_sandbox {

template <typename T>
class Field;

class Case {

public:
  Case(std::shared_ptr<StructuredMesh> m) : mesh_(m) {}

  template <typename T>
  std::shared_ptr< Field<T> > CreateField(const std::string field_name, FieldLocation field_location);

  template <typename T>
  std::shared_ptr< Field<T> > GetField(const std::string field_name) const;

  void Write(const std::string filename) const;

private:

  std::shared_ptr<StructuredMesh> mesh_;

  template <typename T>
  using field_set_t = std::unordered_set< std::shared_ptr< Field<T> > >;
  field_set_t<double> double_fields_ = {};
  field_set_t<std::size_t> size_t_fields_ = {};

  std::set<std::string> field_names;

};

}  // namespace numerical_sandbox

#endif  // NUMERICAL_SANDBOX_CASE_CASE_H_