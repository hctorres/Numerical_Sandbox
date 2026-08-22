import hdf5_helpers;

#include <hdf5.h>
#include <gtest/gtest.h>

#include <array>
#include <cstring>
#include <filesystem>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

using namespace numerical_sandbox;

class HDF5HelpersTest : public ::testing::Test {
 protected:
  std::filesystem::path test_file =
      std::filesystem::temp_directory_path() / "hdf5_helpers_test.h5";

  void TearDown() override {
    if (std::filesystem::exists(test_file)) {
      std::filesystem::remove(test_file);
    }
  }
};

TEST_F(HDF5HelpersTest, CreateNestedGroups) {
  hid_t file_id = CreateHDF5File(test_file);
  hid_t outer = CreateHDF5Group(file_id, "timesteps");
  hid_t inner = CreateHDF5Group(outer, "0");
  CloseHDF5Group(inner);
  CloseHDF5Group(outer);
  CloseHDF5File(file_id);

  file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  EXPECT_GT(H5Lexists(file_id, "timesteps", H5P_DEFAULT), 0);
  EXPECT_GT(H5Lexists(file_id, "timesteps/0", H5P_DEFAULT), 0);
  H5Fclose(file_id);
}

TEST_F(HDF5HelpersTest, WriteHDF5AttributeToGroup) {
  hid_t file_id = CreateHDF5File(test_file);
  hid_t group_id = CreateHDF5Group(file_id, "step");
  WriteHDF5Attribute(group_id, "time", 0.5);
  CloseHDF5Group(group_id);
  CloseHDF5File(file_id);

  file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  hid_t grp = H5Gopen2(file_id, "step", H5P_DEFAULT);
  hid_t attr_id = H5Aopen(grp, "time", H5P_DEFAULT);
  double value = 0.0;
  H5Aread(attr_id, H5T_NATIVE_DOUBLE, &value);
  EXPECT_DOUBLE_EQ(value, 0.5);
  H5Aclose(attr_id);
  H5Gclose(grp);
  H5Fclose(file_id);
}

TEST_F(HDF5HelpersTest, WriteHDF5AttributeToNestedGroup) {
  hid_t file_id = CreateHDF5File(test_file);
  hid_t ts = CreateHDF5Group(file_id, "timesteps");
  hid_t step = CreateHDF5Group(ts, "0");
  WriteHDF5Attribute(step, "time", 1.25);
  CloseHDF5Group(step);
  CloseHDF5Group(ts);
  CloseHDF5File(file_id);

  file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  hid_t grp = H5Gopen2(file_id, "timesteps/0", H5P_DEFAULT);
  hid_t attr_id = H5Aopen(grp, "time", H5P_DEFAULT);
  double value = 0.0;
  H5Aread(attr_id, H5T_NATIVE_DOUBLE, &value);
  EXPECT_DOUBLE_EQ(value, 1.25);
  H5Aclose(attr_id);
  H5Gclose(grp);
  H5Fclose(file_id);
}

TEST_F(HDF5HelpersTest, WriteHDF5Dataset1DConvenience) {
  const std::vector<double> data = {1.0, 2.0, 3.0, 4.0};

  hid_t file_id = CreateHDF5File(test_file);
  WriteHDF5Dataset<double>(file_id, "values", std::span<const double>(data));
  CloseHDF5File(file_id);

  file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  hid_t dset_id = H5Dopen2(file_id, "values", H5P_DEFAULT);
  hid_t space_id = H5Dget_space(dset_id);
  EXPECT_EQ(H5Sget_simple_extent_ndims(space_id), 1);
  hsize_t dims[1] = {0};
  H5Sget_simple_extent_dims(space_id, dims, nullptr);
  EXPECT_EQ(dims[0], data.size());

  std::vector<double> readback(data.size());
  H5Dread(dset_id, H5T_NATIVE_DOUBLE, H5S_ALL, H5S_ALL, H5P_DEFAULT,
          readback.data());
  EXPECT_EQ(readback, data);

  H5Sclose(space_id);
  H5Dclose(dset_id);
  H5Fclose(file_id);
}

TEST_F(HDF5HelpersTest, WriteHDF5Dataset2DExtents) {
  // 2x3 row-major: row 0 = {1,2,3}, row 1 = {4,5,6}
  const std::vector<double> data = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
  const std::array<hsize_t, 2> extents = {2, 3};

  hid_t file_id = CreateHDF5File(test_file);
  WriteHDF5Dataset<double>(file_id, "grid", std::span<const double>(data),
                           std::span<const hsize_t>(extents));
  CloseHDF5File(file_id);

  file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  hid_t dset_id = H5Dopen2(file_id, "grid", H5P_DEFAULT);
  hid_t space_id = H5Dget_space(dset_id);
  EXPECT_EQ(H5Sget_simple_extent_ndims(space_id), 2);
  hsize_t dims[2] = {0, 0};
  H5Sget_simple_extent_dims(space_id, dims, nullptr);
  EXPECT_EQ(dims[0], 2u);
  EXPECT_EQ(dims[1], 3u);

  std::vector<double> readback(data.size());
  H5Dread(dset_id, H5T_NATIVE_DOUBLE, H5S_ALL, H5S_ALL, H5P_DEFAULT,
          readback.data());
  EXPECT_EQ(readback, data);

  H5Sclose(space_id);
  H5Dclose(dset_id);
  H5Fclose(file_id);
}

TEST_F(HDF5HelpersTest, WriteHDF5Dataset3DExtents) {
  // 2x2x2 row-major; values are flat index so we can check ordering.
  const std::vector<double> data = {0, 1, 2, 3, 4, 5, 6, 7};
  const std::array<hsize_t, 3> extents = {2, 2, 2};

  hid_t file_id = CreateHDF5File(test_file);
  WriteHDF5Dataset<double>(file_id, "cube", std::span<const double>(data),
                           std::span<const hsize_t>(extents));
  CloseHDF5File(file_id);

  file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  hid_t dset_id = H5Dopen2(file_id, "cube", H5P_DEFAULT);
  hid_t space_id = H5Dget_space(dset_id);
  EXPECT_EQ(H5Sget_simple_extent_ndims(space_id), 3);
  hsize_t dims[3] = {0, 0, 0};
  H5Sget_simple_extent_dims(space_id, dims, nullptr);
  EXPECT_EQ(dims[0], 2u);
  EXPECT_EQ(dims[1], 2u);
  EXPECT_EQ(dims[2], 2u);

  H5Sclose(space_id);
  H5Dclose(dset_id);
  H5Fclose(file_id);
}

TEST_F(HDF5HelpersTest, WriteHDF5DatasetExtentsMismatchThrows) {
  const std::vector<double> data = {1.0, 2.0, 3.0};
  const std::array<hsize_t, 2> bad_extents = {2, 2};  // product 4, data is 3

  hid_t file_id = CreateHDF5File(test_file);
  EXPECT_THROW(
      WriteHDF5Dataset<double>(file_id, "bad",
                               std::span<const double>(data),
                               std::span<const hsize_t>(bad_extents)),
      std::runtime_error);
  CloseHDF5File(file_id);
}

TEST_F(HDF5HelpersTest, WriteIntAttribute) {
  hid_t file_id = CreateHDF5File(test_file);
  WriteHDF5Attribute(file_id, "step", 42);
  CloseHDF5File(file_id);

  file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  hid_t attr_id = H5Aopen(file_id, "step", H5P_DEFAULT);
  int value = 0;
  H5Aread(attr_id, H5T_NATIVE_INT, &value);
  EXPECT_EQ(value, 42);
  H5Aclose(attr_id);
  H5Fclose(file_id);
}

// Reads a fixed-length string attribute back, trimming at the terminator the
// type stores inside the field.
namespace {
std::string ReadStringAttribute(hid_t location_id, const char* name) {
  hid_t attr_id = H5Aopen(location_id, name, H5P_DEFAULT);
  EXPECT_GE(attr_id, 0);
  hid_t type_id = H5Aget_type(attr_id);
  std::string value(H5Tget_size(type_id), '\0');
  EXPECT_GE(H5Aread(attr_id, type_id, value.data()), 0);
  H5Tclose(type_id);
  H5Aclose(attr_id);
  value.resize(std::strlen(value.c_str()));
  return value;
}
}  // namespace

TEST_F(HDF5HelpersTest, WriteStringAttributeRoundTrips) {
  hid_t file_id = CreateHDF5File(test_file);
  hid_t group_id = CreateHDF5Group(file_id, "grid");
  WriteHDF5Attribute(group_id, "coordinate_family", std::string("cartesian"));
  CloseHDF5Group(group_id);
  CloseHDF5File(file_id);

  file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  group_id = H5Gopen2(file_id, "grid", H5P_DEFAULT);
  EXPECT_EQ(ReadStringAttribute(group_id, "coordinate_family"), "cartesian");
  H5Gclose(group_id);
  H5Fclose(file_id);
}

// A string literal must reach the string overload rather than deducing
// const char* on the scalar template, which would not compile.
TEST_F(HDF5HelpersTest, WriteStringLiteralAttribute) {
  hid_t file_id = CreateHDF5File(test_file);
  WriteHDF5Attribute(file_id, "written_by", "numerical_sandbox");
  CloseHDF5File(file_id);

  file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  EXPECT_EQ(ReadStringAttribute(file_id, "written_by"), "numerical_sandbox");
  H5Fclose(file_id);
}

TEST_F(HDF5HelpersTest, WriteEmptyStringAttribute) {
  hid_t file_id = CreateHDF5File(test_file);
  WriteHDF5Attribute(file_id, "empty", std::string(""));
  CloseHDF5File(file_id);

  file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  EXPECT_EQ(ReadStringAttribute(file_id, "empty"), "");
  H5Fclose(file_id);
}

TEST_F(HDF5HelpersTest, OpenDatasetAndAttachAttribute) {
  const std::vector<double> data{1.0, 2.0, 3.0};

  hid_t file_id = CreateHDF5File(test_file);
  WriteHDF5Dataset<double>(file_id, "x", std::span<const double>(data));
  hid_t dataset_id = OpenHDF5Dataset(file_id, "x");
  WriteHDF5Attribute(dataset_id, "topology", std::string("periodic"));
  CloseHDF5Dataset(dataset_id);
  CloseHDF5File(file_id);

  file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  dataset_id = H5Dopen2(file_id, "x", H5P_DEFAULT);
  EXPECT_EQ(ReadStringAttribute(dataset_id, "topology"), "periodic");
  H5Dclose(dataset_id);
  H5Fclose(file_id);
}

TEST_F(HDF5HelpersTest, OpenMissingDatasetThrows) {
  hid_t file_id = CreateHDF5File(test_file);

  // HDF5 prints its own error stack to stderr on a failed open. The throw is
  // what is under test, so silence the library for this one call rather than
  // letting a passing test look like a failing one.
  H5E_auto2_t previous_handler = nullptr;
  void* previous_client_data = nullptr;
  H5Eget_auto2(H5E_DEFAULT, &previous_handler, &previous_client_data);
  H5Eset_auto2(H5E_DEFAULT, nullptr, nullptr);

  EXPECT_THROW(OpenHDF5Dataset(file_id, "not_there"), std::runtime_error);

  H5Eset_auto2(H5E_DEFAULT, previous_handler, previous_client_data);
  CloseHDF5File(file_id);
}
