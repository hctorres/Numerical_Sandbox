import grid_io;
import uniform_cartesian_grid;
import hdf5_helpers;

#include <hdf5.h>
#include <gtest/gtest.h>

#include <cmath>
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
