#include "case.h"
#include "structured_mesh.h"

#include <memory>
#include <gtest/gtest.h>


using namespace numerical_sandbox;

TEST(CaseTest, Case) {
  std::shared_ptr<StructuredMesh> mesh = std::make_shared<StructuredMesh>(0,1,2);

  Case c = Case(mesh);
  Case c2(mesh);

  SUCCEED();
}

TEST(CaseTest, CaseCreateField) {
  std::shared_ptr<StructuredMesh> mesh = std::make_shared<StructuredMesh>(0,1,2);

  Case c = Case(mesh);
  std::shared_ptr< Field<double> > f = c.CreateField<double>("double_field", FieldLocation::CellCentered);
  std::shared_ptr< Field<std::size_t> > f2 = c.CreateField<std::size_t>("size_t_field", FieldLocation::CellCentered);

  SUCCEED();
}


TEST(CaseTest, CaseGetField) {
  std::shared_ptr<StructuredMesh> mesh = std::make_shared<StructuredMesh>(0,1,2);

  Case c = Case(mesh);

  c.CreateField<double>("double_field_name", FieldLocation::CellCentered);
  std::shared_ptr< Field<double> > f = c.GetField<double>("double_field_name");

  c.CreateField<std::size_t>("size_t_field_name", FieldLocation::CellCentered);
  std::shared_ptr< Field<std::size_t> > f2 = c.GetField<std::size_t>("size_t_field_name");

  SUCCEED();
}