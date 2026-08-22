module;
#include <hdf5.h>
#include <array>
#include <cstddef>
#include <filesystem>
#include <span>
#include <string>
#include <utility>
#include <vector>

export module grid_io;

import uniform_cartesian_grid;
import structured_grid;
import hdf5_helpers;

namespace numerical_sandbox {

// Cartesian axis names. Hard-coded because grid_io writes Cartesian-named
// datasets; sibling coordinate families (spherical, cylindrical) will source
// their own axis-name set when they land.
constexpr std::array<const char*, 3> kAxisNames{"x", "y", "z"};

// Axis-Axis coordinate at axis-index i, with all other axis indices held at
// 0. Fold expands to grid.Point((0 if K!=Axis else i, ...)), which degenerates
// to the flat Point(std::size_t) at SpatialDimension == 1 and uses the
// variadic Point(Idx...) at SpatialDimension >= 2.
template <std::size_t Axis, std::size_t SpatialDimension>
double AxisCoordinateAt(const UniformCartesianGrid<SpatialDimension>& grid, std::size_t i) {
    return [&]<std::size_t... K>(std::index_sequence<K...>) {
        return grid.Point((K == Axis ? i : std::size_t{0})...).template get<Axis>();
    }(std::make_index_sequence<SpatialDimension>{});
}

template <std::size_t Axis, std::size_t SpatialDimension>
void WriteAxisDataset(const UniformCartesianGrid<SpatialDimension>& grid, hid_t parent_id) {
    std::vector<double> coords;
    coords.reserve(grid.template NumPoints<Axis>());
    for (std::size_t i : grid.template IndicesAlong<Axis>()) {
        coords.push_back(AxisCoordinateAt<Axis>(grid, i));
    }
    WriteHDF5Dataset<double>(parent_id, kAxisNames[Axis],
                             std::span<const double>(coords));

    // Topology travels with the axis, because a reader cannot recover it from
    // the coordinates: a periodic axis drops the duplicate seam point, so it
    // is indistinguishable from a bounded axis one point short. It goes on the
    // axis dataset rather than on the parent group so that each axis carries
    // its own -- mixed topologies (periodic x, bounded y) are the normal case.
    const hid_t dataset_id = OpenHDF5Dataset(parent_id, kAxisNames[Axis]);
    WriteHDF5Attribute(
        dataset_id, "topology",
        std::string(AxisTopologyName(grid.template Topology<Axis>())));
    CloseHDF5Dataset(dataset_id);
}

export template <std::size_t SpatialDimension>
void WriteHDF5(const UniformCartesianGrid<SpatialDimension>& grid, hid_t parent_id) {
    [&]<std::size_t... Axis>(std::index_sequence<Axis...>) {
        (WriteAxisDataset<Axis>(grid, parent_id), ...);
    }(std::make_index_sequence<SpatialDimension>{});
}

export template <std::size_t SpatialDimension>
void WriteHDF5(const UniformCartesianGrid<SpatialDimension>& grid,
               const std::filesystem::path& path) {
    hid_t file_id = CreateHDF5File(path);
    WriteHDF5(grid, file_id);
    CloseHDF5File(file_id);
}

}  // namespace numerical_sandbox
