#include "structured_mesh.h"

#include <gtest/gtest.h>

#include <vector>
#include <set>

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

  mesh = StructuredMesh({0, 1, 2, 3});
  EXPECT_EQ(mesh.NCells(), 3);

  mesh = StructuredMesh(0, 1, 1);
  EXPECT_EQ(mesh.NCells(), 1);

  mesh = StructuredMesh(0, 1, 2);
  EXPECT_EQ(mesh.NCells(), 2);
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

//TEST(MeshTest, StructuredCreateField) {
//  StructuredMesh mesh = StructuredMesh({0, 1});
//  mesh.CreateField("a", FieldLocation::CellCentered);
//  SUCCEED();
//}

TEST(MeshTest, StructuredValidCellIndex) {
  StructuredMesh mesh = StructuredMesh(0, 1, 2);
  EXPECT_FALSE(mesh.ValidCellIndex(-1)); 
  EXPECT_TRUE(mesh.ValidCellIndex(0)); 
  EXPECT_TRUE(mesh.ValidCellIndex(1)); 
  EXPECT_FALSE(mesh.ValidCellIndex(2)); 
}

TEST(MeshTest, StructuredCellNeighbors) {

  StructuredMesh mesh = StructuredMesh(0, 1, 3);

  using CellIndex = StructuredMesh::CellIndex;
  
  {
    std::set<CellIndex> truth_value = {CellIndex(1)};
    EXPECT_EQ(mesh.CellNeighbors(0), truth_value);
  }

  {
    std::set<CellIndex> truth_value = {CellIndex(0), CellIndex(2)};
    EXPECT_EQ(mesh.CellNeighbors(1), truth_value);
  }

  {
    std::set<CellIndex> truth_value = {CellIndex(1)};
    EXPECT_EQ(mesh.CellNeighbors(2), truth_value);
  }
  
}