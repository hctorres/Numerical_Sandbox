#ifndef NUMERICAL_SANDBOX_CASE_CASE_H_
#define NUMERICAL_SANDBOX_CASE_CASE_H_

#include <map>
#include <memory>
#include <string>
#include <typeindex>
#include <typeinfo>
#include <unordered_set>
#include <set>
#include <vector>
#include <set>
#include <stdexcept>
// #include <iostream>
// #include <fstream>

// Put in the .cc file when definitions are moved there
#include "hdf5.h"

#include "structured_mesh.h"
#include "field.h"

namespace numerical_sandbox {

template <typename T>
class Field;

class Case {

public:
  Case(std::shared_ptr<StructuredMesh> m) : mesh_(m) {}

  template <typename T>
  bool CreateField(const std::string field_name, FieldLocation field_location);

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

template <>
bool Case::CreateField<double>(const std::string field_name,
                                 FieldLocation field_location) {

  if (field_names.contains(field_name)) {
    throw std::invalid_argument("Field with that name already exists.");
  }

  auto [it, inserted] = double_fields_.insert(
      std::make_shared< Field<double> >(field_name, mesh_, field_location));

  if (inserted) {
    field_names.insert(field_name);
  }
  else {
    throw std::invalid_argument("Failed to create field.");
  }

  return inserted;

}

template <>
bool Case::CreateField<std::size_t>(const std::string field_name,
                                 FieldLocation field_location) {

  if (field_names.contains(field_name)) {
    throw std::invalid_argument("Field with that name already exists.");
  }

  auto [it, inserted] = size_t_fields_.insert(
      std::make_shared< Field<std::size_t> >(field_name, mesh_, field_location));

  if (inserted) {
    field_names.insert(field_name);
  }
  else {
    throw std::invalid_argument("Failed to create field.");
  }

  return inserted;

}

template <>
std::shared_ptr< Field<double> > Case::GetField<double>(const std::string field_name) const {

  std::shared_ptr< Field<double> > ret;

  if (field_names.contains(field_name)) {
    for (auto f : double_fields_) {
      if (f->name == field_name) {
        ret = f;
      }
    }
  }
  else {
    throw std::invalid_argument("Field does not exist.");
  }

  return ret;
}

template <>
std::shared_ptr< Field<std::size_t> > Case::GetField<std::size_t>(const std::string field_name) const {

  std::shared_ptr< Field<std::size_t> > ret;

  if (field_names.contains(field_name)) {
    for (auto f : size_t_fields_) {
      if (f->name == field_name) {
        ret = f;
      }
    }
  }
  else {
    throw std::invalid_argument("Field does not exist.");
  }

  return ret;
}

void Case::Write(const std::string filename) const {
  {
    mesh_->Write(filename);

    hid_t file_id, dataset_id, dataspace_id;
    hsize_t dims[1];
    herr_t status;

    file_id = H5Fopen(filename.c_str(), H5F_ACC_RDWR, H5P_DEFAULT);

    for (auto f :  double_fields_) {
      dims[0] = f->data.size();
      dataspace_id = H5Screate_simple(1, dims, NULL);

      dataset_id =
          H5Dcreate2(file_id, f->name.c_str(), H5T_NATIVE_DOUBLE, dataspace_id,
                     H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT);

      status = H5Dwrite(dataset_id, H5T_NATIVE_DOUBLE, H5S_ALL, H5S_ALL,
                        H5P_DEFAULT, f->data.data());

      status = H5Dclose(dataset_id);
      status = H5Sclose(dataspace_id);
    }

    for (auto f :  size_t_fields_) {
      dims[0] = f->data.size();
      dataspace_id = H5Screate_simple(1, dims, NULL);

      dataset_id =
          H5Dcreate2(file_id, f->name.c_str(), H5T_NATIVE_ULONG, dataspace_id,
                     H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT);

      status = H5Dwrite(dataset_id, H5T_NATIVE_ULONG, H5S_ALL, H5S_ALL,
                        H5P_DEFAULT, f->data.data());

      status = H5Dclose(dataset_id);
      status = H5Sclose(dataspace_id);
    }

    status = H5Fclose(file_id);
  }
}

}  // namespace numerical_sandbox

#endif  // NUMERICAL_SANDBOX_CASE_CASE_H_