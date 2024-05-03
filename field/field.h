#ifndef NUMERICAL_SANDBOX_FIELD_FIELD_H
#define NUMERICAL_SANDBOX_FIELD_FIELD_H

#include <vector>
#include <string>
//#include <iostream> 
//#include <fstream>

#include "structured_mesh.h"

namespace numerical_sandbox {

enum class FieldLocation {CellCentered, FaceCentered};

class Field {
public:

  Field(const std::string field_name, StructuredMesh& mesh, const FieldLocation field_location);

  //Write(const std::string filename);

  const std::string name;
  const FieldLocation location;
  std::vector<double> data;

private:


};

}

#endif  // NUMERICAL_SANDBOX_FIELD_FIELD_H