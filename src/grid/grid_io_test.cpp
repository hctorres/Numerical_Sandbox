import grid_io;
import uniform_cartesian_grid;
import uniform_axis;
import structured_grid;
import hdf5_helpers;

#include <hdf5.h>
#include <gtest/gtest.h>

#include <array>
#include <cmath>
#include <string>
#include <filesystem>
#include <vector>

using namespace numerical_sandbox;

class GridIOTest : public ::testing::Test {
 protected:
  std::filesystem::path test_file =
      std::filesystem::temp_directory_path() / "grid_io_test.h5";

  void TearDown() override {
    if (std::filesystem::exists(test_file)) {
      std::filesystem::remove(test_file);
    }
  }
};

TEST_F(GridIOTest, Write1DGridToFreshFile) {
  UniformCartesianGrid<1> grid(0.0, 1.0, 10);
  WriteHDF5(grid, test_file);
  EXPECT_TRUE(std::filesystem::exists(test_file));

  hid_t file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  EXPECT_GE(file_id, 0);
  EXPECT_GT(H5Lexists(file_id, "x", H5P_DEFAULT), 0);
  H5Fclose(file_id);
}

TEST_F(GridIOTest, Write1DGridDatasetShape) {
  const std::size_t n_steps = 10;
  UniformCartesianGrid<1> grid(0.0, 1.0, n_steps);
  WriteHDF5(grid, test_file);

  hid_t file_id  = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  hid_t dset_id  = H5Dopen2(file_id, "x", H5P_DEFAULT);
  hid_t space_id = H5Dget_space(dset_id);

  hsize_t dims[1] = {0};
  H5Sget_simple_extent_dims(space_id, dims, nullptr);
  EXPECT_EQ(dims[0], n_steps + 1);

  H5Sclose(space_id);
  H5Dclose(dset_id);
  H5Fclose(file_id);
}

TEST_F(GridIOTest, Write1DGridDataRoundTrips) {
  const std::size_t n_steps = 5;
  const double x_min = 0.0;
  const double x_max = 1.0;
  UniformCartesianGrid<1> grid(x_min, x_max, n_steps);
  WriteHDF5(grid, test_file);

  const std::size_t n_points = n_steps + 1;
  std::vector<double> read_back(n_points);
  hid_t file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  hid_t dset_id = H5Dopen2(file_id, "x", H5P_DEFAULT);
  H5Dread(dset_id, H5T_NATIVE_DOUBLE, H5S_ALL, H5S_ALL, H5P_DEFAULT,
          read_back.data());
  H5Dclose(dset_id);
  H5Fclose(file_id);

  const double dx = (x_max - x_min) / static_cast<double>(n_steps);
  for (std::size_t i = 0; i < n_points; ++i) {
    EXPECT_DOUBLE_EQ(read_back[i], x_min + i * dx);
  }
}

TEST_F(GridIOTest, Write1DGridToGroup) {
  UniformCartesianGrid<1> grid(0.0, 1.0, 10);

  hid_t file_id = CreateHDF5File(test_file);
  hid_t group_id = CreateHDF5Group(file_id, "grid");
  WriteHDF5(grid, group_id);
  CloseHDF5Group(group_id);
  CloseHDF5File(file_id);

  file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  EXPECT_GT(H5Lexists(file_id, "grid", H5P_DEFAULT), 0);
  EXPECT_GT(H5Lexists(file_id, "grid/x", H5P_DEFAULT), 0);
  H5Fclose(file_id);
}

TEST_F(GridIOTest, Write2DGridToFreshFile) {
  UniformCartesianGrid<2> grid(0.0, 1.0, 5, 0.0, 2.0, 8);
  WriteHDF5(grid, test_file);
  EXPECT_TRUE(std::filesystem::exists(test_file));

  hid_t file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  EXPECT_GE(file_id, 0);
  EXPECT_GT(H5Lexists(file_id, "x", H5P_DEFAULT), 0);
  EXPECT_GT(H5Lexists(file_id, "y", H5P_DEFAULT), 0);
  H5Fclose(file_id);
}

TEST_F(GridIOTest, Write2DGridDatasetShapes) {
  const std::size_t nx = 5;
  const std::size_t ny = 8;
  UniformCartesianGrid<2> grid(0.0, 1.0, nx, 0.0, 2.0, ny);
  WriteHDF5(grid, test_file);

  hid_t file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);

  hid_t dset_x  = H5Dopen2(file_id, "x", H5P_DEFAULT);
  hid_t space_x = H5Dget_space(dset_x);
  hsize_t dims_x[1] = {0};
  H5Sget_simple_extent_dims(space_x, dims_x, nullptr);
  EXPECT_EQ(dims_x[0], nx + 1);
  H5Sclose(space_x);
  H5Dclose(dset_x);

  hid_t dset_y  = H5Dopen2(file_id, "y", H5P_DEFAULT);
  hid_t space_y = H5Dget_space(dset_y);
  hsize_t dims_y[1] = {0};
  H5Sget_simple_extent_dims(space_y, dims_y, nullptr);
  EXPECT_EQ(dims_y[0], ny + 1);
  H5Sclose(space_y);
  H5Dclose(dset_y);

  H5Fclose(file_id);
}

TEST_F(GridIOTest, Write2DGridDataRoundTrips) {
  const std::size_t nx = 4;
  const std::size_t ny = 3;
  const double x_min = 0.0, x_max = 2.0;
  const double y_min = 1.0, y_max = 4.0;
  UniformCartesianGrid<2> grid(x_min, x_max, nx, y_min, y_max, ny);
  WriteHDF5(grid, test_file);

  std::vector<double> read_x(nx + 1);
  std::vector<double> read_y(ny + 1);

  hid_t file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);

  hid_t dset_x = H5Dopen2(file_id, "x", H5P_DEFAULT);
  H5Dread(dset_x, H5T_NATIVE_DOUBLE, H5S_ALL, H5S_ALL, H5P_DEFAULT, read_x.data());
  H5Dclose(dset_x);

  hid_t dset_y = H5Dopen2(file_id, "y", H5P_DEFAULT);
  H5Dread(dset_y, H5T_NATIVE_DOUBLE, H5S_ALL, H5S_ALL, H5P_DEFAULT, read_y.data());
  H5Dclose(dset_y);

  H5Fclose(file_id);

  const double dx = (x_max - x_min) / static_cast<double>(nx);
  for (std::size_t i = 0; i <= nx; ++i) {
    EXPECT_DOUBLE_EQ(read_x[i], x_min + i * dx);
  }

  const double dy = (y_max - y_min) / static_cast<double>(ny);
  for (std::size_t j = 0; j <= ny; ++j) {
    EXPECT_DOUBLE_EQ(read_y[j], y_min + j * dy);
  }
}

TEST_F(GridIOTest, Write3DGridDataRoundTrips) {
  const std::size_t nx = 3;
  const std::size_t ny = 4;
  const std::size_t nz = 2;
  const double x_min = 0.0, x_max = 1.5;
  const double y_min = 1.0, y_max = 5.0;
  const double z_min = -1.0, z_max = 1.0;
  UniformCartesianGrid<3> grid(std::array<UniformAxis, 3>{
      UniformAxis(x_min, x_max, nx),
      UniformAxis(y_min, y_max, ny),
      UniformAxis(z_min, z_max, nz)});
  WriteHDF5(grid, test_file);

  hid_t file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  EXPECT_GT(H5Lexists(file_id, "x", H5P_DEFAULT), 0);
  EXPECT_GT(H5Lexists(file_id, "y", H5P_DEFAULT), 0);
  EXPECT_GT(H5Lexists(file_id, "z", H5P_DEFAULT), 0);

  const auto read_axis = [&](const std::string& name, std::size_t expected_len) {
    std::vector<double> out(expected_len);
    hid_t dset_id = H5Dopen2(file_id, name.c_str(), H5P_DEFAULT);
    hid_t space_id = H5Dget_space(dset_id);
    hsize_t dims[1] = {0};
    H5Sget_simple_extent_dims(space_id, dims, nullptr);
    EXPECT_EQ(dims[0], expected_len);
    H5Dread(dset_id, H5T_NATIVE_DOUBLE, H5S_ALL, H5S_ALL, H5P_DEFAULT, out.data());
    H5Sclose(space_id);
    H5Dclose(dset_id);
    return out;
  };

  const std::vector<double> read_x = read_axis("x", nx + 1);
  const std::vector<double> read_y = read_axis("y", ny + 1);
  const std::vector<double> read_z = read_axis("z", nz + 1);
  H5Fclose(file_id);

  const double dx = (x_max - x_min) / static_cast<double>(nx);
  const double dy = (y_max - y_min) / static_cast<double>(ny);
  const double dz = (z_max - z_min) / static_cast<double>(nz);
  for (std::size_t i = 0; i <= nx; ++i) EXPECT_DOUBLE_EQ(read_x[i], x_min + i * dx);
  for (std::size_t j = 0; j <= ny; ++j) EXPECT_DOUBLE_EQ(read_y[j], y_min + j * dy);
  for (std::size_t k = 0; k <= nz; ++k) EXPECT_DOUBLE_EQ(read_z[k], z_min + k * dz);
}

TEST_F(GridIOTest, Write2DGridToGroup) {
  UniformCartesianGrid<2> grid(0.0, 1.0, 3, 0.0, 1.0, 4);

  hid_t file_id = CreateHDF5File(test_file);
  hid_t group_id = CreateHDF5Group(file_id, "grid");
  WriteHDF5(grid, group_id);
  CloseHDF5Group(group_id);
  CloseHDF5File(file_id);

  file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  EXPECT_GT(H5Lexists(file_id, "grid", H5P_DEFAULT), 0);
  EXPECT_GT(H5Lexists(file_id, "grid/x", H5P_DEFAULT), 0);
  EXPECT_GT(H5Lexists(file_id, "grid/y", H5P_DEFAULT), 0);
  H5Fclose(file_id);
}

// Topology is written onto each axis dataset because a reader cannot infer it:
// a periodic axis drops its duplicate seam point, leaving coordinates that
// look exactly like a bounded axis one point short.
namespace {
std::string ReadTopology(hid_t parent_id, const std::string& axis) {
  hid_t dataset_id = H5Dopen2(parent_id, axis.c_str(), H5P_DEFAULT);
  EXPECT_GE(dataset_id, 0);
  hid_t attr_id = H5Aopen(dataset_id, "topology", H5P_DEFAULT);
  EXPECT_GE(attr_id, 0);
  hid_t type_id = H5Aget_type(attr_id);
  std::string value(H5Tget_size(type_id), '\0');
  EXPECT_GE(H5Aread(attr_id, type_id, value.data()), 0);
  H5Tclose(type_id);
  H5Aclose(attr_id);
  H5Dclose(dataset_id);
  value.resize(value.find('\0'));
  return value;
}
}  // namespace

TEST_F(GridIOTest, BoundedAxisWritesBoundedTopology) {
  UniformCartesianGrid<1> grid(0.0, 1.0, 10);
  WriteHDF5(grid, test_file);

  hid_t file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  EXPECT_EQ(ReadTopology(file_id, "x"), "bounded");
  H5Fclose(file_id);
}

TEST_F(GridIOTest, PeriodicAxisWritesPeriodicTopology) {
  UniformCartesianGrid<1> grid(
      std::array<UniformAxis, 1>{UniformAxis(0.0, 1.0, 10)},
      std::array<AxisTopology, 1>{AxisTopology::Periodic});
  WriteHDF5(grid, test_file);

  hid_t file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  EXPECT_EQ(ReadTopology(file_id, "x"), "periodic");
  H5Fclose(file_id);
}

TEST_F(GridIOTest, TopologyIsPerAxis) {
  UniformCartesianGrid<3> grid(
      std::array<UniformAxis, 3>{UniformAxis(0.0, 1.0, 3),
                                 UniformAxis(0.0, 2.0, 4),
                                 UniformAxis(0.0, 3.0, 5)},
      std::array<AxisTopology, 3>{AxisTopology::Periodic, AxisTopology::Bounded,
                                  AxisTopology::Periodic});
  WriteHDF5(grid, test_file);

  hid_t file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  EXPECT_EQ(ReadTopology(file_id, "x"), "periodic");
  EXPECT_EQ(ReadTopology(file_id, "y"), "bounded");
  EXPECT_EQ(ReadTopology(file_id, "z"), "periodic");
  H5Fclose(file_id);
}

TEST_F(GridIOTest, TopologyTravelsIntoAGroup) {
  UniformCartesianGrid<2> grid(
      std::array<UniformAxis, 2>{UniformAxis(0.0, 1.0, 3),
                                 UniformAxis(0.0, 1.0, 4)},
      std::array<AxisTopology, 2>{AxisTopology::Periodic,
                                  AxisTopology::Bounded});

  hid_t file_id = CreateHDF5File(test_file);
  hid_t group_id = CreateHDF5Group(file_id, "grid");
  WriteHDF5(grid, group_id);
  CloseHDF5Group(group_id);
  CloseHDF5File(file_id);

  file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  group_id = H5Gopen2(file_id, "grid", H5P_DEFAULT);
  EXPECT_EQ(ReadTopology(group_id, "x"), "periodic");
  EXPECT_EQ(ReadTopology(group_id, "y"), "bounded");
  H5Gclose(group_id);
  H5Fclose(file_id);
}
