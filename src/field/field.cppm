module;
#include <string>
#include <array>
#include <vector>
#include <memory>
// #include <iostream>
// #include <fstream>

export module field;

namespace numerical_sandbox {

enum class FieldLocation { CellCentered, FaceCentered };

export template <std::size_t SpatialDimension, typename T>
class Field {
  static_assert(SpatialDimension == 1 || SpatialDimension == 2 || SpatialDimension == 3, "Field only supports dimensions 1, 2, or 3.");
 public:
  Field(const std::string field_name, const std::array<std::size_t, SpatialDimension> num_data);

  const std::string name;
  std::vector<T> data;

  bool operator==(const Field<SpatialDimension,T>&) const = default;
};

// 1D specialization
export template <typename T>
class Field<1, T> {
 public: 
  Field(const std::string field_name, const std::array<std::size_t, 1> num_data) : name(field_name), data(num_data[0]) {};

  const std::string name;
  std::vector<T> data;  

  bool operator==(const Field<1,T>&) const = default;
};

}  // namespace numerical_sandbox