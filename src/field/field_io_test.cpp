import field_io;
import field;
import hdf5_helpers;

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

TEST_F(FieldIOTest, WriteToFreshFile) {
  Field<1, double> field("test_field", {std::size_t(5)});
  WriteHDF5(field, test_file);
  EXPECT_TRUE(std::filesystem::exists(test_file));

  hid_t file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  EXPECT_GE(file_id, 0);
  EXPECT_GT(H5Lexists(file_id, "test_field", H5P_DEFAULT), 0);
  H5Fclose(file_id);
}

TEST_F(FieldIOTest, DatasetShapeMatchesFieldSize) {
  const std::size_t n = 7;
  Field<1, double> field("test_field", {n});
  WriteHDF5(field, test_file);

  hid_t file_id  = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  hid_t dset_id  = H5Dopen2(file_id, "test_field", H5P_DEFAULT);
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
  WriteHDF5(field, test_file);

  std::vector<double> read_back(n);
  hid_t file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  hid_t dset_id = H5Dopen2(file_id, "temperature", H5P_DEFAULT);
  H5Dread(dset_id, H5T_NATIVE_DOUBLE, H5S_ALL, H5S_ALL, H5P_DEFAULT,
          read_back.data());
  H5Dclose(dset_id);
  H5Fclose(file_id);

  for (std::size_t i = 0; i < n; ++i) {
    EXPECT_EQ(read_back[i], field(i));
  }
}

TEST_F(FieldIOTest, CreateThrowsOnBadPath) {
  const auto bad_path = std::filesystem::temp_directory_path() / "definitely_nonexistent_dir_xyz123" / "out.h5";
  EXPECT_THROW(CreateHDF5File(bad_path), std::runtime_error);
}

TEST_F(FieldIOTest, ThrowsOnBadPath) {
  Field<1, double> field("test_field", {std::size_t(3)});
  const auto bad_path = std::filesystem::temp_directory_path() / "definitely_nonexistent_dir_xyz123" / "out.h5";
  EXPECT_THROW(WriteHDF5(field, bad_path), std::runtime_error);
}

TEST_F(FieldIOTest, WriteToGroup) {
  const std::size_t n = 5;
  Field<1, double> field("test_field", {n});
  for (std::size_t i = 0; i < n; ++i) {
    field(i) = static_cast<double>(i);
  }

  hid_t file_id = CreateHDF5File(test_file);
  hid_t group_id = CreateHDF5Group(file_id, "fields");
  WriteHDF5(field, group_id);
  CloseHDF5Group(group_id);
  CloseHDF5File(file_id);

  file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  EXPECT_GT(H5Lexists(file_id, "fields", H5P_DEFAULT), 0);
  EXPECT_GT(H5Lexists(file_id, "fields/test_field", H5P_DEFAULT), 0);
  H5Fclose(file_id);
}

TEST_F(FieldIOTest, WriteToFreshFile2D) {
  Field<2, double> field("test_field_2d", {std::size_t(3), std::size_t(4)});
  WriteHDF5(field, test_file);
  EXPECT_TRUE(std::filesystem::exists(test_file));

  hid_t file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  EXPECT_GE(file_id, 0);
  EXPECT_GT(H5Lexists(file_id, "test_field_2d", H5P_DEFAULT), 0);
  H5Fclose(file_id);
}

TEST_F(FieldIOTest, DatasetShapeMatchesFieldSize2D) {
  const std::size_t ni = 3;
  const std::size_t nj = 5;
  Field<2, double> field("test_field_2d", {ni, nj});
  WriteHDF5(field, test_file);

  hid_t file_id  = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  hid_t dset_id  = H5Dopen2(file_id, "test_field_2d", H5P_DEFAULT);
  hid_t space_id = H5Dget_space(dset_id);

  EXPECT_EQ(2, H5Sget_simple_extent_ndims(space_id));
  hsize_t dims[2] = {0, 0};
  H5Sget_simple_extent_dims(space_id, dims, nullptr);
  EXPECT_EQ(dims[0], ni);
  EXPECT_EQ(dims[1], nj);

  H5Sclose(space_id);
  H5Dclose(dset_id);
  H5Fclose(file_id);
}

TEST_F(FieldIOTest, DataRoundTrips2D) {
  const std::size_t ni = 3;
  const std::size_t nj = 4;
  Field<2, double> field("temperature_2d", {ni, nj});
  for (std::size_t i = 0; i < ni; ++i) {
    for (std::size_t j = 0; j < nj; ++j) {
      field(i, j) = static_cast<double>(i * 100 + j);
    }
  }
  WriteHDF5(field, test_file);

  std::vector<double> read_back(ni * nj);
  hid_t file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  hid_t dset_id = H5Dopen2(file_id, "temperature_2d", H5P_DEFAULT);
  H5Dread(dset_id, H5T_NATIVE_DOUBLE, H5S_ALL, H5S_ALL, H5P_DEFAULT,
          read_back.data());
  H5Dclose(dset_id);
  H5Fclose(file_id);

  // Row-major: last axis varies fastest.
  for (std::size_t i = 0; i < ni; ++i) {
    for (std::size_t j = 0; j < nj; ++j) {
      EXPECT_EQ(read_back[i * nj + j], field(i, j));
    }
  }
}

TEST_F(FieldIOTest, MultipleFieldsSameGroup) {
  const std::size_t n = 5;
  Field<1, double> field_a("test_field_1", {n});
  Field<1, double> field_b("test_field_2", {n});
  for (std::size_t i = 0; i < n; ++i) {
    field_a(i) = static_cast<double>(i) * 1.0;
    field_b(i) = static_cast<double>(i) * 2.0;
  }

  hid_t file_id = CreateHDF5File(test_file);
  hid_t group_id = CreateHDF5Group(file_id, "fields");
  WriteHDF5(field_a, group_id);
  WriteHDF5(field_b, group_id);
  CloseHDF5Group(group_id);
  CloseHDF5File(file_id);

  file_id = H5Fopen(test_file.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
  EXPECT_GT(H5Lexists(file_id, "fields/test_field_1", H5P_DEFAULT), 0);
  EXPECT_GT(H5Lexists(file_id, "fields/test_field_2", H5P_DEFAULT), 0);

  std::vector<double> read_a(n), read_b(n);
  hid_t dset_a = H5Dopen2(file_id, "fields/test_field_1", H5P_DEFAULT);
  H5Dread(dset_a, H5T_NATIVE_DOUBLE, H5S_ALL, H5S_ALL, H5P_DEFAULT, read_a.data());
  H5Dclose(dset_a);

  hid_t dset_b = H5Dopen2(file_id, "fields/test_field_2", H5P_DEFAULT);
  H5Dread(dset_b, H5T_NATIVE_DOUBLE, H5S_ALL, H5S_ALL, H5P_DEFAULT, read_b.data());
  H5Dclose(dset_b);
  H5Fclose(file_id);

  for (std::size_t i = 0; i < n; ++i) {
    EXPECT_EQ(read_a[i], field_a(i));
    EXPECT_EQ(read_b[i], field_b(i));
  }
}
