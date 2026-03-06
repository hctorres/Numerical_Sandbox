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