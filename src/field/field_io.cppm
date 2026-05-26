module;
#include <hdf5.h>
#include <array>
#include <cstddef>
#include <filesystem>
#include <span>

export module field_io;

import field;
import hdf5_helpers;

namespace numerical_sandbox {

// Single N-generic writer. Reads extents from the field's view and forwards
// to the multi-dim WriteHDF5Dataset (I1). data is flat row-major, matching
// HDF5's layout — no transpose.
export template <std::size_t SpatialDimension, typename T>
void WriteHDF5(const Field<SpatialDimension, T>& field, hid_t parent_id) {
    const auto& extents = field.View().extents();
    std::array<hsize_t, SpatialDimension> dims;
    for (std::size_t k = 0; k < SpatialDimension; ++k) {
        dims[k] = static_cast<hsize_t>(extents[k]);
    }
    WriteHDF5Dataset<T>(parent_id, field.Name(), field.Data(),
                        std::span<const hsize_t>(dims));
}

export template <std::size_t SpatialDimension, typename T>
void WriteHDF5(const Field<SpatialDimension, T>& field,
               const std::filesystem::path& path) {
    hid_t file_id = CreateHDF5File(path);
    WriteHDF5(field, file_id);
    CloseHDF5File(file_id);
}

}  // namespace numerical_sandbox
