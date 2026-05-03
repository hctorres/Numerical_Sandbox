module;
#include <hdf5.h>
#include <filesystem>
#include <span>
#include <string>

export module field_io;

import field;
import hdf5_helpers;

namespace numerical_sandbox {

export template <typename T>
void WriteHDF5(const Field<1, T>& field, hid_t file_id,
               const std::string& group = "/") {
    hid_t parent_id = file_id;
    if (group != "/") {
        parent_id = OpenOrCreateGroup(file_id, group);
    }

    WriteDataset<T>(parent_id, field.name, std::span<const T>(field.data));

    if (parent_id != file_id) {
        H5Gclose(parent_id);
    }
}

export template <typename T>
void WriteHDF5(const Field<1, T>& field, const std::filesystem::path& path) {
    hid_t file_id = CreateHDF5(path);
    WriteHDF5(field, file_id);
    CloseHDF5(file_id);
}

}  // namespace numerical_sandbox
