module;
#include <hdf5.h>
#include <cstddef>
#include <filesystem>
#include <numeric>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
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

// Reopen an existing dataset. WriteHDF5Dataset closes the dataset it creates,
// so metadata belonging to the dataset itself rather than to its parent group
// is attached through this pair.
export hid_t OpenHDF5Dataset(hid_t parent_id, const std::string& name) {
    hid_t dataset_id = H5Dopen2(parent_id, name.c_str(), H5P_DEFAULT);
    if (dataset_id < 0) {
        throw std::runtime_error("OpenHDF5Dataset: could not open dataset: " + name);
    }
    return dataset_id;
}

export void CloseHDF5Dataset(hid_t dataset_id) {
    if (H5Dclose(dataset_id) < 0) {
        throw std::runtime_error("CloseHDF5Dataset: could not close dataset");
    }
}

// N-dimensional dataset writer. `data` is assumed flat row-major (C order) so
// that the product of `extents` equals data.size() and the last axis varies
// fastest. HDF5 datasets are row-major, so this matches the on-disk layout.
export template <typename T>
void WriteHDF5Dataset(hid_t parent_id, const std::string& name,
                      std::span<const T> data,
                      std::span<const hsize_t> extents) {
    const std::size_t expected =
        std::accumulate(extents.begin(), extents.end(), std::size_t{1},
                        std::multiplies<std::size_t>{});
    if (expected != data.size()) {
        throw std::runtime_error(
            "WriteHDF5Dataset: product of extents does not match data size for dataset: " + name);
    }
    const int rank = static_cast<int>(extents.size());
    hid_t space_id = H5Screate_simple(rank, extents.data(), nullptr);
    if (space_id < 0) {
        throw std::runtime_error("WriteHDF5Dataset: could not create dataspace for dataset: " + name);
    }
    hid_t dset_id  = H5Dcreate2(parent_id, name.c_str(),
                                  NativeHDF5Type<T>(), space_id,
                                  H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT);
    if (dset_id < 0) {
        throw std::runtime_error("WriteHDF5Dataset: could not create dataset: " + name);
    }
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

// 1D convenience overload — forwards to the N-D writer with a single extent.
export template <typename T>
void WriteHDF5Dataset(hid_t parent_id, const std::string& name, std::span<const T> data) {
    const hsize_t extents[1] = {data.size()};
    WriteHDF5Dataset<T>(parent_id, name, data,
                        std::span<const hsize_t>(extents, 1));
}

// Constrained to arithmetic types so string-ish arguments fall through to the
// string_view overload below instead of binding here and tripping the
// static_assert in NativeHDF5Type.
export template <typename T>
    requires std::is_arithmetic_v<T>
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

// String-valued attribute, as a fixed-length null-terminated type sized to the
// value. Writing a name rather than an enum code is the whole point: h5dump
// prints it verbatim and h5py reads it back as bytes, so the file explains
// itself without a copy of this header.
export void WriteHDF5Attribute(hid_t location_id, const std::string& name,
                               std::string_view value) {
    // H5Awrite reads value.size() + 1 bytes out of the buffer, so it needs a
    // terminator a string_view cannot promise. One owning copy provides it.
    const std::string terminated(value);
    hid_t type_id = H5Tcopy(H5T_C_S1);
    if (type_id < 0) {
        throw std::runtime_error("WriteHDF5Attribute: could not create string type for attribute: " + name);
    }
    // + 1 because H5T_STR_NULLTERM stores the terminator inside the field.
    if (H5Tset_size(type_id, value.size() + 1) < 0) {
        throw std::runtime_error("WriteHDF5Attribute: could not size string type for attribute: " + name);
    }
    if (H5Tset_strpad(type_id, H5T_STR_NULLTERM) < 0) {
        throw std::runtime_error("WriteHDF5Attribute: could not set string padding for attribute: " + name);
    }
    hid_t space_id = H5Screate(H5S_SCALAR);
    if (space_id < 0) {
        throw std::runtime_error("WriteHDF5Attribute: could not create dataspace for attribute: " + name);
    }
    hid_t attr_id = H5Acreate2(location_id, name.c_str(), type_id, space_id,
                               H5P_DEFAULT, H5P_DEFAULT);
    if (attr_id < 0) {
        throw std::runtime_error("WriteHDF5Attribute: could not create attribute: " + name);
    }
    if (H5Awrite(attr_id, type_id, terminated.c_str()) < 0) {
        throw std::runtime_error("WriteHDF5Attribute: could not write attribute: " + name);
    }
    if (H5Aclose(attr_id) < 0) {
        throw std::runtime_error("WriteHDF5Attribute: could not close attribute: " + name);
    }
    if (H5Sclose(space_id) < 0) {
        throw std::runtime_error("WriteHDF5Attribute: could not close dataspace for attribute: " + name);
    }
    if (H5Tclose(type_id) < 0) {
        throw std::runtime_error("WriteHDF5Attribute: could not close string type for attribute: " + name);
    }
}

}  // namespace numerical_sandbox
