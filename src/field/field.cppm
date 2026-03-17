module;
#include <cstddef>
#include <string>
#include <array>
#include <vector>
#include <memory>
#include <ranges>
#include <functional>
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

//  // Getter function for data access, can be bound to another object's method
//  std::function<T(std::size_t)> Location;
//
//  // Set the getter function
//  template <typename Callable>
//  void SetLocation(Callable&& func) {
//    Location = std::forward<Callable>(func);
//  }

  // Example usage: T value = Location(index);

  //bool operator==(const Field<SpatialDimension,T>&) const = default;
  
  bool operator==(const Field<1,T>& other) const {
      return name == other.name && data == other.data;
  }
};

// 1D specialization
template <typename T>
class Field<1, T> {
 public: 
  Field(const std::string field_name, const std::array<std::size_t, 1> num_data) : name(field_name), data(num_data[0]) {};

  const std::string name;
  std::vector<T> data;  

  auto Indices() const {
      return std::ranges::iota_view{std::size_t(0), data.size()};
  }

  std::function<T(std::size_t)> Location;

  template <typename Callable>
  void SetLocationFunction(Callable&& func) {
    Location = std::forward<Callable>(func);
  }

  std::size_t Size() const { return data.size(); }

  // Non-const version for setting values
  T& operator()(const size_t index) {
      return data[index];
  }
  
  // Const version for read-only access
  const T& operator()(const size_t index) const {
      return data[index];
  }

  // Non-const version for setting values
  T& At(const size_t index) {
      return data.at(index);
  }
  
  // Const version for read-only access
  const T& At(const size_t index) const {
      return data.at(index);
  }

  //bool operator==(const Field<1,T>&) const = default;
  bool operator==(const Field<1,T>& other) const {
      return name == other.name && data == other.data;
  }
};

}  // namespace numerical_sandbox