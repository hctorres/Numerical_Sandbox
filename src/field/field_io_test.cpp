import field_io;
import field;

#include <hdf5.h>
#include <gtest/gtest.h>

#include <array>
#include <filesystem>
#include <string>
#include <vector>

using namespace numerical_sandbox;

class FieldIOTest : public ::testing::Test {
 protected:
  std::filesystem::path test_file =
      std::filesystem::temp_directory_path() / "field_io_test.h5";

  void TearDown() override {
    if (std::filesystem::exists(test_file)) {
      std::filesystem::remove(test_file);
    }
  }
};

TEST_F(FieldIOTest, CreatesFile) {
  Field<1, double> field("test_field", {std::size_t(5)});
  WriteHDF5(field, test_file.string());
  EXPECT_TRUE(std::filesystem::exists(test_file));
}

TEST_F(FieldIOTest, FileIsValidHDF5) {
  Field<1, double> field("test_field", {std::size_t(5)});
  WriteHDF5(field, test_file.string());

  hid_t file_id = H5Fopen(test_file.string().c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  EXPECT_GE(file_id, 0);
  H5Fclose(file_id);
}

TEST_F(FieldIOTest, DatasetExists) {
  Field<1, double> field("test_field", {std::size_t(5)});
  WriteHDF5(field, test_file.string());

  hid_t file_id = H5Fopen(test_file.string().c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  EXPECT_GT(H5Lexists(file_id, field.name.c_str(), H5P_DEFAULT), 0);
  H5Fclose(file_id);
}

TEST_F(FieldIOTest, DatasetShapeMatchesFieldSize) {
  const std::size_t n = 7;
  Field<1, double> field("test_field", {n});
  WriteHDF5(field, test_file.string());

  hid_t file_id  = H5Fopen(test_file.string().c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  hid_t dset_id  = H5Dopen2(file_id, field.name.c_str(), H5P_DEFAULT);
  hid_t space_id = H5Dget_space(dset_id);

  hsize_t dims[1] = {0};
  H5Sget_simple_extent_dims(space_id, dims, nullptr);
  EXPECT_EQ(dims[0], n);

  H5Sclose(space_id);
  H5Dclose(dset_id);
  H5Fclose(file_id);
}

TEST_F(FieldIOTest, DataRoundTrips) {
  const std::size_t n = 5;
  Field<1, double> field("temperature", {n});
  for (std::size_t i = 0; i < n; ++i) {
    field(i) = static_cast<double>(i) * 1.5;
  }
  WriteHDF5(field, test_file.string());

  std::vector<double> read_back(n);
  hid_t file_id = H5Fopen(test_file.string().c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  hid_t dset_id = H5Dopen2(file_id, field.name.c_str(), H5P_DEFAULT);
  H5Dread(dset_id, H5T_NATIVE_DOUBLE, H5S_ALL, H5S_ALL, H5P_DEFAULT,
          read_back.data());
  H5Dclose(dset_id);
  H5Fclose(file_id);

  for (std::size_t i = 0; i < n; ++i) {
    EXPECT_EQ(read_back[i], field(i));
  }
}

TEST_F(FieldIOTest, ThrowsOnBadPath) {
  Field<1, double> field("test_field", {std::size_t(3)});
  const auto bad_path = std::filesystem::temp_directory_path() / "definitely_nonexistent_dir_xyz123" / "out.h5";
  EXPECT_THROW(WriteHDF5(field, bad_path), std::runtime_error);
}
