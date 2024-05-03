#include <gtest/gtest.h>

#include "field.h"
#include "structured_mesh.h"

using namespace numerical_sandbox;

TEST(FieldTest, FieldTest) {
  StructuredMesh mesh(0,1,2);
  Field f("name", mesh, FieldLocation::CellCentered);
  EXPECT_EQ(f.name, "name");
  EXPECT_EQ(f.location, FieldLocation::CellCentered);
  EXPECT_EQ(f.data.size(), mesh.NCells());
}