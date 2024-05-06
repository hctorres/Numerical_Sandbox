#include <gtest/gtest.h>

#include "field.h"
#include "structured_mesh.h"

using namespace numerical_sandbox;

TEST(FieldTest, Field) {
  StructuredMesh mesh(0,1,2);
  Field f("name", &mesh, FieldLocation::CellCentered);
  EXPECT_EQ(f.name, "name");
  EXPECT_EQ(f.location, FieldLocation::CellCentered);
  EXPECT_EQ(f.data.size(), mesh.NCells());
}

TEST(FieldTest, FieldEqual) {
  StructuredMesh mesh(0,1,2);
  Field f("name", &mesh, FieldLocation::CellCentered);
  Field same_as_f("name", &mesh, FieldLocation::CellCentered);
  Field different_from_f("some_different_name", &mesh, FieldLocation::CellCentered);
  EXPECT_EQ(f, same_as_f);
  EXPECT_NE(f, different_from_f);
}