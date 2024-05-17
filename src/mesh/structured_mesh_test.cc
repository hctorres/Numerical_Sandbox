#include "structured_mesh.h"

#include <gtest/gtest.h>

#include <vector>

#include "field.h"

using namespace numerical_sandbox;

TEST(MeshTest, StructuredMesh) {
  StructuredMesh({0, 1});
  StructuredMesh(0, 1, 2);
  SUCCEED();
}

TEST(MeshTest, StructuredMeshNVerts) {
  StructuredMesh mesh = StructuredMesh({0, 1});
  EXPECT_EQ(mesh.NVerts(), 2);
}

TEST(MeshTest, StructuredMeshNCells) {
  StructuredMesh mesh = StructuredMesh({0, 1});
  EXPECT_EQ(mesh.NCells(), 1);
}

TEST(MeshTest, StructuredMeshVertex) {
  StructuredMesh mesh = StructuredMesh({0, 1});
  EXPECT_EQ(mesh.Vertex(0), 0);
  EXPECT_EQ(mesh.Vertex(1), 1);
}

TEST(MeshTest, StructuredMeshCellCenter) {
  StructuredMesh mesh = StructuredMesh({0, 1});
  EXPECT_EQ(mesh.CellCenter(0), 0.5);
}

TEST(MeshTest, StructuredCreateField) {
  StructuredMesh mesh = StructuredMesh({0, 1});
  mesh.CreateField("a", FieldLocation::CellCentered);
  SUCCEED();
}