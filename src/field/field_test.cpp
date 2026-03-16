import field;

#include <gtest/gtest.h>

#include <string>
#include <array>
#include <ranges>
#include <vector>
#include <numeric>

using namespace numerical_sandbox;

TEST(Field, Constructor) {

  const std::string field_name = "field_name";
  const std::array<std::size_t, 1> num_elements = {10};

  Field<1,double> field(field_name, num_elements);

  EXPECT_EQ(field.name, field_name);
  EXPECT_EQ(field.data.size(), num_elements[0]);
}

class Field1DTest : public ::testing::Test {
protected:
  const std::string field_name = "field_name";
  const std::array<std::size_t, 1> num_elements = {10};
  Field<1,double> field = Field<1,double>(field_name, num_elements);
};

TEST_F(Field1DTest, Equal) {
  const Field<1,double> same_as_field(field_name, num_elements);
  EXPECT_EQ(field, same_as_field);

  // Note: We cannot compare different types of fields, so we will not test that here.
  //Field<1,float>  different_type(field_name, num_data);
  //EXPECT_NE(field, different_type);

  const Field<1,double> field_with_different_name("some_different_name", num_elements);
  EXPECT_NE(field, field_with_different_name);

  const Field<1,double> field_with_different_number_of_elements(field_name, {num_elements[0] + 1});
  EXPECT_NE(field, field_with_different_number_of_elements);
}

TEST_F(Field1DTest, Size) {
  EXPECT_EQ(field.Size(), num_elements[0]);
}

TEST_F(Field1DTest, Indices) {
  // Test that the Indices() method returns the correct range of indices.

  //const std::vector<std::size_t> expected_indices = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
  std::vector<std::size_t> expected_indices(num_elements[0]);
  std::iota(expected_indices.begin(), expected_indices.end(), 0);

  const std::vector<std::size_t> actual_indices = std::vector<std::size_t>(std::from_range, field.Indices());

  EXPECT_EQ(expected_indices, actual_indices);

}

TEST_F(Field1DTest, AccessOperator) {
  // Test that we can set and get values using the operator().
  for (std::size_t i : field.Indices()) {
    field(i) = static_cast<double>(i);  // Set value at index i to i.
  }

  for (std::size_t i : field.Indices()) {
    EXPECT_EQ(field(i), static_cast<double>(i));  // Check that the value at index i is correct.
  }
}

TEST_F(Field1DTest, At) {
  // Test that we can set and get values using the at() method.
  for (std::size_t i : field.Indices()) {
    field.At(i) = static_cast<double>(i);  // Set value at index i to i.
  }

  for (std::size_t i : field.Indices()) {
    EXPECT_EQ(field.At(i), static_cast<double>(i));  // Check that the value at index i is correct.
  }

  // Test that out-of-range access throws an exception.
  EXPECT_THROW(field.At(field.Size()), std::out_of_range);
}

//TEST_F(Field1DTest, SetLocation) {
//  // Example of setting a location function that returns the value at a given index.
//  field.SetLocation([&field](std::size_t index) -> double {
//    if (index >= field.data.size()) {
//      throw std::out_of_range("Index out of range in Location function.");
//    }
//    const double x_min = 0.0;
//    const double x_max = 1.0;
//    const std::size_t n_points = field.data.size();
//    return x_min + index * (x_max - x_min) / (n_points - 1);  // Example: returns the x-coordinate corresponding to the index.
//  });
//
//  // Test that the Location function returns the correct value.
//  for (std::size_t i = 0; i < field.data.size(); ++i) {
//    EXPECT_EQ(field.Location(i), field.data[i]);
//  }
//
//  // Test that the Location function throws an exception for out-of-range index.
//  EXPECT_THROW(field.Location(field.data.size()), std::out_of_range);
//}