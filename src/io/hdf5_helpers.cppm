module;
#include <hdf5.h>
#include <filesystem>
#include <span>
#include <stdexcept>
#include <string>
#include <type_traits>

export module hdf5_helpers;

namespace numerical_sandbox {

export template <typename T>
hid_t NativeHDF5Type() {
    if constexpr (std::is_same_v<T, double>) return H5T_NATIVE_DOUBLE;
    else if constexpr (std::is_same_v<T, float>)  return H5T_NATIVE_FLOAT;
    else if constexpr (std::is_same_v<T, int>)         return H5T_NATIVE_INT;
    else if constexpr (std::is_same_v<T, std::size_t>) return H5T_NATIVE_UINT64;
    else static_assert(sizeof(T) == 0, "Unsupported scalar type for HDF5 output");
}

export hid_t CreateHDF5File(const std::filesystem::path& path) {
    hid_t file_id = H5Fcreate(path.c_str(), H5F_ACC_TRUNC, H5P_DEFAULT, H5P_DEFAULT);
    if (file_id < 0) {
        throw std::runtime_error("CreateHDF5File: could not create file: " + path.string());
    }
    return file_id;
}

export void CloseHDF5File(hid_t file_id) {
    if (H5Fclose(file_id) < 0) {
        throw std::runtime_error("CloseHDF5File: could not close file");
    }
}

export hid_t CreateHDF5Group(hid_t parent_id, const std::string& name) {
    hid_t group_id = H5Gcreate2(parent_id, name.c_str(),
                                  H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT);
    if (group_id < 0) {
        throw std::runtime_error("CreateHDF5Group: could not create group: " + name);
    }
    return group_id;
}

export void CloseHDF5Group(hid_t group_id) {
    if (H5Gclose(group_id) < 0) {
        throw std::runtime_error("CloseHDF5Group: could not close group");
    }
}

export template <typename T>
void WriteHDF5Dataset(hid_t parent_id, const std::string& name, std::span<const T> data) {
    hsize_t dims[1] = {data.size()};
    hid_t space_id = H5Screate_simple(1, dims, nullptr);
    hid_t dset_id  = H5Dcreate2(parent_id, name.c_str(),
                                  NativeHDF5Type<T>(), space_id,
                                  H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT);
    if (H5Dwrite(dset_id, NativeHDF5Type<T>(), H5S_ALL, H5S_ALL, H5P_DEFAULT,
             data.data()) < 0) {
        throw std::runtime_error("WriteHDF5Dataset: could not write dataset: " + name);
    }
    if (H5Dclose(dset_id) < 0) {
        throw std::runtime_error("WriteHDF5Dataset: could not close dataset: " + name);
    }
    if (H5Sclose(space_id) < 0) {
        throw std::runtime_error("WriteHDF5Dataset: could not close dataspace for dataset: " + name);
    }
}

export template <typename T>
void WriteHDF5Attribute(hid_t location_id, const std::string& name, T value) {
    hid_t space_id = H5Screate(H5S_SCALAR);
    if (space_id < 0) {
        throw std::runtime_error("WriteHDF5Attribute: could not create dataspace for attribute: " + name);
    }
    hid_t attr_id  = H5Acreate2(location_id, name.c_str(),
                                  NativeHDF5Type<T>(), space_id,
                                  H5P_DEFAULT, H5P_DEFAULT);
    if (attr_id < 0) {
        throw std::runtime_error("WriteHDF5Attribute: could not create attribute: " + name);
    }
    if (H5Awrite(attr_id, NativeHDF5Type<T>(), &value) < 0) {
        throw std::runtime_error("WriteHDF5Attribute: could not write attribute: " + name);
    }
    if (H5Aclose(attr_id) < 0) {
        throw std::runtime_error("WriteHDF5Attribute: could not close attribute: " + name);
    }
    if (H5Sclose(space_id) < 0) {
        throw std::runtime_error("WriteHDF5Attribute: could not close dataspace for attribute: " + name);
    }
}

}  // namespace numerical_sandbox
