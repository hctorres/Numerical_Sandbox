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
hid_t HdfNativeType() {
    if constexpr (std::is_same_v<T, double>) return H5T_NATIVE_DOUBLE;
    else if constexpr (std::is_same_v<T, float>)  return H5T_NATIVE_FLOAT;
    else if constexpr (std::is_same_v<T, int>)    return H5T_NATIVE_INT;
    else static_assert(sizeof(T) == 0, "Unsupported scalar type for HDF5 output");
}

export hid_t OpenOrCreateGroup(hid_t parent_id, const std::string& group) {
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
void WriteDataset(hid_t parent_id, const std::string& name, std::span<const T> data) {
    hsize_t dims[1] = {data.size()};
    hid_t space_id = H5Screate_simple(1, dims, nullptr);
    hid_t dset_id  = H5Dcreate2(parent_id, name.c_str(),
                                  HdfNativeType<T>(), space_id,
                                  H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT);
    H5Dwrite(dset_id, HdfNativeType<T>(), H5S_ALL, H5S_ALL, H5P_DEFAULT,
             data.data());
    H5Dclose(dset_id);
    H5Sclose(space_id);
}

}  // namespace numerical_sandbox
