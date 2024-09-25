#include "field.h"

#include <memory>
#include <gtest/gtest.h>

#include "structured_mesh.h"

using namespace numerical_sandbox;

TEST(FieldTest, Field) {
  std::shared_ptr<StructuredMesh> mesh = std::make_shared<StructuredMesh>(0,1,2);

  Field<double> f("name", mesh, FieldLocation::CellCentered);
  EXPECT_EQ(f.name, "name");
  EXPECT_EQ(f.location, FieldLocation::CellCentered);
  EXPECT_EQ(f.data.size(), mesh->NCells());
}

//TEST(FieldTest, FieldEqual) {
//  std::shared_ptr<StructuredMesh> mesh = std::make_shared<StructuredMesh>(0,1,2);
//  Field<double> f("name", mesh, FieldLocation::CellCentered);
//  Field<double> same_as_f("name", mesh, FieldLocation::CellCentered);
//  Field<double> different_from_f("some_different_name", mesh,
//                                 FieldLocation::CellCentered);
//  EXPECT_EQ(f, same_as_f);
//  EXPECT_NE(f, different_from_f);
//
//  std::shared_ptr<StructuredMesh> mesh2 = std::make_shared<StructuredMesh>(0,1,2);
//  Field<double> f_on_different_mesh("name", mesh2,
//                                    FieldLocation::CellCentered);
//  EXPECT_NE(f, f_on_different_mesh);
//}