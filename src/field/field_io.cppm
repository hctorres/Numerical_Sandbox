module;
#include <hdf5.h>
#include <filesystem>
#include <span>

export module field_io;

import field;
import hdf5_helpers;

namespace numerical_sandbox {

export template <typename T>
void WriteHDF5(const Field<1, T>& field, hid_t parent_id) {
    WriteHDF5Dataset<T>(parent_id, field.name, std::span<const T>(field.data));
}

export template <typename T>
void WriteHDF5(const Field<1, T>& field, const std::filesystem::path& path) {
    hid_t file_id = CreateHDF5File(path);
    WriteHDF5(field, file_id);
    CloseHDF5File(file_id);
}

}  // namespace numerical_sandbox
