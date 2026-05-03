import hdf5_helpers;

#include <hdf5.h>
#include <gtest/gtest.h>

#include <filesystem>
#include <string>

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
