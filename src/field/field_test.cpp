import field;

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <numeric>
#include <ranges>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

using namespace numerical_sandbox;

namespace {

void ExpectIotaContents(std::size_t expected_size,
                        std::ranges::range auto range) {
  std::vector<std::size_t> expected(expected_size);
  std::iota(expected.begin(), expected.end(), 0);
  EXPECT_EQ(expected,
            std::vector<std::size_t>(std::from_range, range));
}

}  // namespace

TEST(Field, Constructor) {
  const std::string field_name = "field_name";
  const std::array<std::size_t, 1> num_elements = {10};

  Field<1, double> field(field_name, num_elements);

  EXPECT_EQ(field.Name(), field_name);
  EXPECT_EQ(field.Size(), num_elements[0]);
}

class Field1DTest : public ::testing::Test {
 protected:
  const std::string field_name = "field_name";
  const std::array<std::size_t, 1> num_elements = {10};
  Field<1, double> field = Field<1, double>(field_name, num_elements);
};

TEST_F(Field1DTest, Equal) {
  const Field<1, double> same_as_field(field_name, num_elements);
  EXPECT_EQ(field, same_as_field);

  const Field<1, double> field_with_different_name("some_different_name", num_elements);
  EXPECT_NE(field, field_with_different_name);

  const Field<1, double> field_with_different_number_of_elements(
      field_name, {num_elements[0] + 1});
  EXPECT_NE(field, field_with_different_number_of_elements);
}

TEST_F(Field1DTest, Size) {
  EXPECT_EQ(field.Size(), num_elements[0]);
  EXPECT_EQ(field.Extent(0), num_elements[0]);
}

TEST_F(Field1DTest, Extents) {
  EXPECT_EQ(field.Extents(), num_elements);
}

TEST_F(Field1DTest, Indices) {
  // Flat Indices() yields std::size_t — 1D iteration sites stay verbatim.
  std::vector<std::size_t> expected_indices(num_elements[0]);
  std::iota(expected_indices.begin(), expected_indices.end(), 0);

  const std::vector<std::size_t> actual_indices(std::from_range, field.Indices());
  EXPECT_EQ(expected_indices, actual_indices);
}

TEST_F(Field1DTest, AccessOperator) {
  for (std::size_t i : field.Indices()) {
    field(i) = static_cast<double>(i);
  }

  for (std::size_t i : field.Indices()) {
    EXPECT_EQ(field(i), static_cast<double>(i));
  }
}

TEST_F(Field1DTest, At) {
  for (std::size_t i : field.Indices()) {
    field.At(i) = static_cast<double>(i);
  }

  for (std::size_t i : field.Indices()) {
    EXPECT_EQ(field.At(i), static_cast<double>(i));
  }

  EXPECT_THROW(field.At(field.Size()), std::out_of_range);
}

TEST_F(Field1DTest, Location) {
  field.SetLocationFunction([](std::array<std::size_t, 1> idx) {
    return std::array<double, 1>{static_cast<double>(idx[0]) * 0.5};
  });
  for (std::size_t i : field.Indices()) {
    EXPECT_DOUBLE_EQ(static_cast<double>(i) * 0.5,
                     field.Location({i})[0]);
  }
}

TEST(Field, Constructor2D) {
  const std::string field_name = "field_name";
  const std::array<std::size_t, 2> num_elements = {4, 5};

  Field<2, double> field(field_name, num_elements);

  EXPECT_EQ(field.Name(), field_name);
  EXPECT_EQ(field.Size(), num_elements[0] * num_elements[1]);
}

class Field2DTest : public ::testing::Test {
 protected:
  const std::string field_name = "field_name";
  const std::array<std::size_t, 2> num_elements = {4, 5};
  Field<2, double> field = Field<2, double>(field_name, num_elements);
};

TEST_F(Field2DTest, Equal) {
  const Field<2, double> same_as_field(field_name, num_elements);
  EXPECT_EQ(field, same_as_field);

  const Field<2, double> field_with_different_name("other", num_elements);
  EXPECT_NE(field, field_with_different_name);

  const Field<2, double> field_with_different_ni(field_name, {num_elements[0] + 1, num_elements[1]});
  EXPECT_NE(field, field_with_different_ni);

  const Field<2, double> field_with_different_nj(field_name, {num_elements[0], num_elements[1] + 1});
  EXPECT_NE(field, field_with_different_nj);
}

TEST_F(Field2DTest, Size) {
  EXPECT_EQ(field.Size(), num_elements[0] * num_elements[1]);
  EXPECT_EQ(field.Extent(0), num_elements[0]);
  EXPECT_EQ(field.Extent(1), num_elements[1]);
}

TEST_F(Field2DTest, Extents) {
  EXPECT_EQ(field.Extents(), num_elements);
}

TEST_F(Field2DTest, FlatIndices) {
  ExpectIotaContents(num_elements[0] * num_elements[1], field.Indices());
}

TEST_F(Field2DTest, StructuredIndices) {
  std::vector<std::pair<std::size_t, std::size_t>> expected;
  for (std::size_t i = 0; i < num_elements[0]; ++i) {
    for (std::size_t j = 0; j < num_elements[1]; ++j) {
      expected.emplace_back(i, j);
    }
  }

  std::vector<std::pair<std::size_t, std::size_t>> actual;
  for (auto [i, j] : field.StructuredIndices()) {
    actual.emplace_back(i, j);
  }
  EXPECT_EQ(expected, actual);
}

TEST_F(Field2DTest, AccessOperator) {
  for (auto [i, j] : field.StructuredIndices()) {
    field(i, j) = static_cast<double>(i * 100 + j);
  }

  for (auto [i, j] : field.StructuredIndices()) {
    EXPECT_EQ(field(i, j), static_cast<double>(i * 100 + j));
  }
}

TEST_F(Field2DTest, At) {
  for (auto [i, j] : field.StructuredIndices()) {
    field.At(i, j) = static_cast<double>(i * 100 + j);
  }

  for (auto [i, j] : field.StructuredIndices()) {
    EXPECT_EQ(field.At(i, j), static_cast<double>(i * 100 + j));
  }

  EXPECT_THROW(field.At(num_elements[0], std::size_t{0}), std::out_of_range);
  EXPECT_THROW(field.At(std::size_t{0}, num_elements[1]), std::out_of_range);
}

// Confirms the field view is row-major (layout_right): &field(i, j) - &field(0, 0)
// must equal i * nj + j. Last axis varies fastest, matching the I1 HDF5
// no-transpose contract.
TEST_F(Field2DTest, LayoutInvariant) {
  const std::size_t nj = num_elements[1];
  EXPECT_EQ(0 * nj + 0, &field(0, 0) - &field(0, 0));
  EXPECT_EQ(0 * nj + 1, &field(0, 1) - &field(0, 0));
  EXPECT_EQ(1 * nj + 0, &field(1, 0) - &field(0, 0));
  EXPECT_EQ(2 * nj + 3, &field(2, 3) - &field(0, 0));
  EXPECT_EQ(static_cast<std::ptrdiff_t>(field.Size() - 1),
            &field(num_elements[0] - 1, num_elements[1] - 1) - &field(0, 0));
}

TEST_F(Field2DTest, Location) {
  field.SetLocationFunction([](std::array<std::size_t, 2> idx) {
    return std::array<double, 2>{
        static_cast<double>(idx[0]) * 0.5,
        static_cast<double>(idx[1]) * 0.25};
  });
  for (auto [i, j] : field.StructuredIndices()) {
    const auto loc = field.Location({i, j});
    EXPECT_DOUBLE_EQ(static_cast<double>(i) * 0.5, loc[0]);
    EXPECT_DOUBLE_EQ(static_cast<double>(j) * 0.25, loc[1]);
  }
}
