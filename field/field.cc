#include <stdexcept>

#include "field.h"
#include "structured_mesh.h"

using namespace numerical_sandbox;

//Field::Field(const std::string field_name, StructuredMesh* m, const FieldLocation field_location) : name(field_name), mesh(m), location(field_location) {
Field::Field(const std::string field_name, StructuredMesh* mesh, const FieldLocation field_location) : name(field_name), location(field_location) {
    if (field_location == FieldLocation::CellCentered) {
        data = std::vector<double>(mesh->NCells());
    }
    else {
        throw std::invalid_argument("Invalid Input");
    }
}

//bool Field::operator == (const Field &f){ 
//    return (name == f.name && location == f.location) false; 
//} 
