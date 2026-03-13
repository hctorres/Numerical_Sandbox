import field;

#include <gtest/gtest.h>

#include <string>
#include <array>

using namespace numerical_sandbox;

TEST(Field, Constructor) {

  const std::string field_name = "field_name";
  const std::array<std::size_t, 1> num_data = {10};

  Field<1,double> field(field_name, num_data);

  EXPECT_EQ(field.name, field_name);
  EXPECT_EQ(field.data.size(), num_data[0]);
}

class Field1DTest : public ::testing::Test {
protected:
  const std::string field_name = "field_name";
  const std::array<std::size_t, 1> num_data = {10};
  Field<1,double> field = Field<1,double>("field_name", {10});
};

TEST_F(Field1DTest, Equal) {
  Field<1,double> same_as_field(field_name, num_data);
  EXPECT_EQ(field, same_as_field);

  // Note: We cannot compare different types of fields, so we will not test that here.
  //Field<1,float>  different_type(field_name, num_data);
  //EXPECT_NE(field, different_type);

  Field<1,double> different_name("some_different_name", num_data);
  EXPECT_NE(field, different_name);

  Field<1,double> different_number_of_elements(field_name, {num_data[0] + 1});
  EXPECT_NE(field, different_number_of_elements);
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