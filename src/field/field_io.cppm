module;
#include <hdf5.h>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <type_traits>

export module field_io;

import field;

namespace numerical_sandbox {

template <typename T>
hid_t HdfNativeType() {
    if constexpr (std::is_same_v<T, double>) return H5T_NATIVE_DOUBLE;
    else if constexpr (std::is_same_v<T, float>)  return H5T_NATIVE_FLOAT;
    else if constexpr (std::is_same_v<T, int>)    return H5T_NATIVE_INT;
    else static_assert(sizeof(T) == 0, "Unsupported scalar type for HDF5 output");
}

hid_t OpenOrCreateGroup(hid_t parent_id, const std::string& group) {
    hid_t group_id;
    if (H5Lexists(parent_id, group.c_str(), H5P_DEFAULT) > 0) {
        group_id = H5Gopen2(parent_id, group.c_str(), H5P_DEFAULT);
    } else {
        group_id = H5Gcreate2(parent_id, group.c_str(), H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT);
    }
    if (group_id < 0) {
        throw std::runtime_error("OpenOrCreateGroup: could not open or create group: " + group);
    }
    return group_id;
}

export hid_t CreateHDF5(const std::filesystem::path& path) {
    hid_t file_id = H5Fcreate(path.c_str(), H5F_ACC_TRUNC, H5P_DEFAULT, H5P_DEFAULT);
    if (file_id < 0) {
        throw std::runtime_error("CreateHDF5: could not create file: " + path.string());
    }
    return file_id;
}

export void CloseHDF5(hid_t file_id) {
    H5Fclose(file_id);
}

export template <typename T>
void WriteHDF5(const Field<1, T>& field, hid_t file_id,
               const std::string& group = "/") {
    hid_t parent_id = file_id;
    if (group != "/") {
        parent_id = OpenOrCreateGroup(file_id, group);
    }

    hsize_t dims[1] = {field.Size()};
    hid_t space_id = H5Screate_simple(1, dims, nullptr);
    hid_t dset_id  = H5Dcreate2(parent_id, field.name.c_str(),
                                  HdfNativeType<T>(), space_id,
                                  H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT);
    H5Dwrite(dset_id, HdfNativeType<T>(), H5S_ALL, H5S_ALL, H5P_DEFAULT,
             field.data.data());
    H5Dclose(dset_id);
    H5Sclose(space_id);
    if (parent_id != file_id) H5Gclose(parent_id);
}

export template <typename T>
void WriteHDF5(const Field<1, T>& field, const std::filesystem::path& path) {
    hid_t file_id = CreateHDF5(path);
    WriteHDF5(field, file_id);
    CloseHDF5(file_id);
}

}  // namespace numerical_sandbox
