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

export template <typename T>
void WriteHDF5(const Field<1, T>& field, const std::filesystem::path& path) {
    hid_t file_id = H5Fcreate(path.c_str(), H5F_ACC_TRUNC,
                               H5P_DEFAULT, H5P_DEFAULT);
    if (file_id < 0)
        throw std::runtime_error("WriteHDF5: could not create file: " + path.string());

    hsize_t dims[1] = {field.Size()};
    hid_t space_id = H5Screate_simple(1, dims, nullptr);
    hid_t dset_id  = H5Dcreate2(file_id, field.name.c_str(),
                                  HdfNativeType<T>(), space_id,
                                  H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT);
    H5Dwrite(dset_id, HdfNativeType<T>(), H5S_ALL, H5S_ALL, H5P_DEFAULT,
             field.data.data());
    H5Dclose(dset_id);
    H5Sclose(space_id);
    H5Fclose(file_id);
}

}  // namespace numerical_sandbox
