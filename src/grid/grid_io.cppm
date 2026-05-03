module;
#include <hdf5.h>
#include <filesystem>
#include <span>
#include <vector>

export module grid_io;

import uniform_cartesian_grid;
import hdf5_helpers;

namespace numerical_sandbox {

export void WriteHDF5(const UniformCartesianGrid<1>& grid, hid_t parent_id) {
    std::vector<double> x_coords;
    x_coords.reserve(grid.NumPoints());
    for (std::size_t i : grid.Indices()) {
        x_coords.push_back(grid.Point(i).x);
    }
    WriteHDF5Dataset<double>(parent_id, "x", std::span<const double>(x_coords));
}

export void WriteHDF5(const UniformCartesianGrid<2>& grid, hid_t parent_id) {
    std::vector<double> x_coords;
    x_coords.reserve(grid.NumPointsX());
    for (std::size_t i : grid.IndicesX()) {
        x_coords.push_back(grid.Point(i, 0).x);
    }
    WriteHDF5Dataset<double>(parent_id, "x", std::span<const double>(x_coords));

    std::vector<double> y_coords;
    y_coords.reserve(grid.NumPointsY());
    for (std::size_t j : grid.IndicesY()) {
        y_coords.push_back(grid.Point(0, j).y);
    }
    WriteHDF5Dataset<double>(parent_id, "y", std::span<const double>(y_coords));
}

export template <std::size_t N>
void WriteHDF5(const UniformCartesianGrid<N>& grid,
               const std::filesystem::path& path) {
    hid_t file_id = CreateHDF5File(path);
    WriteHDF5(grid, file_id);
    CloseHDF5File(file_id);
}

}  // namespace numerical_sandbox
