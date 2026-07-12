module;
#include <array>
#include <concepts>
#include <cstddef>
#include <experimental/mdspan>
#include <functional>
#include <ranges>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

export module field;

namespace numerical_sandbox {

export template <std::size_t SpatialDimension, typename T>
  requires (SpatialDimension >= 1 && SpatialDimension <= 3)
class Field {
 public:
  Field(std::string field_name, std::array<std::size_t, SpatialDimension> extents)
      : name_(std::move(field_name)),
        data_(Product(extents)),
        extents_(extents) {}

  const std::string& Name() const noexcept { return name_; }

  constexpr std::size_t Size() const noexcept { return data_.size(); }
  constexpr std::size_t Extent(std::size_t axis_index) const noexcept { return extents_[axis_index]; }
  constexpr std::array<std::size_t, SpatialDimension> Extents() const noexcept { return extents_; }

  // Spanned view of the flat buffer. Span has no resize op, so handing one
  // out cannot break the invariant data_.size() == Product(extents_).
  std::span<T> Data() noexcept { return std::span<T>(data_); }
  std::span<const T> Data() const noexcept { return std::span<const T>(data_); }

  // Flat linear range over the whole field. Mirrors Grid<SD>::Indices().
  auto Indices() const {
    return std::views::iota(std::size_t{0}, Size());
  }

  // Per-axis index range.
  template <std::size_t Axis>
    requires (Axis < SpatialDimension)
  auto IndicesAlong() const {
    return std::views::iota(std::size_t{0}, extents_[Axis]);
  }

  // Multi-index structured iteration — distinct from flat Indices(). At
  // SpatialDimension == 1 this yields 1-tuples; 1D call sites use the flat
  // Indices() instead.
  auto StructuredIndices() const {
    return [this]<std::size_t... Axis>(std::index_sequence<Axis...>) {
      return std::views::cartesian_product(this->template IndicesAlong<Axis>()...);
    }(std::make_index_sequence<SpatialDimension>{});
  }

  // Row-major (layout_right) mdspan views over the flat buffer — the same
  // element order as HDF5 / numpy. operator() forwards element access here.
  auto View() {
    return std::mdspan<T, std::dextents<std::size_t, SpatialDimension>>(
        data_.data(), extents_);
  }

  auto View() const {
    return std::mdspan<const T, std::dextents<std::size_t, SpatialDimension>>(
        data_.data(), extents_);
  }

  // Element access — forwards to the mdspan view's multidimensional subscript.
  template <std::convertible_to<std::size_t>... Idx>
    requires (sizeof...(Idx) == SpatialDimension)
  T& operator()(Idx... idx) {
    return View()[idx...];
  }

  template <std::convertible_to<std::size_t>... Idx>
    requires (sizeof...(Idx) == SpatialDimension)
  const T& operator()(Idx... idx) const {
    return View()[idx...];
  }

  // Bounds-checked element access.
  template <std::convertible_to<std::size_t>... Idx>
    requires (sizeof...(Idx) == SpatialDimension)
  T& At(Idx... idx) {
    CheckBounds(static_cast<std::size_t>(idx)...);
    return (*this)(idx...);
  }

  template <std::convertible_to<std::size_t>... Idx>
    requires (sizeof...(Idx) == SpatialDimension)
  const T& At(Idx... idx) const {
    CheckBounds(static_cast<std::size_t>(idx)...);
    return (*this)(idx...);
  }

  // Location: setter takes any callable; the calling form is a member
  // function that forwards to the stored std::function. Calling Location()
  // before any setter has been run throws std::bad_function_call (same as
  // invoking an empty std::function).
  template <typename Callable>
  void SetLocationFunction(Callable&& func) {
    location_ = std::forward<Callable>(func);
  }

  std::array<double, SpatialDimension> Location(std::array<std::size_t, SpatialDimension> idx) const {
    return location_(idx);
  }

  // Hand-written because std::function is not equality-comparable, so a
  // defaulted operator== would be ill-formed. Compares the value-bearing
  // members only (location_ is intentionally excluded).
  bool operator==(const Field& other) const {
    return name_ == other.name_ &&
           extents_ == other.extents_ &&
           data_ == other.data_;
  }

 private:
  template <std::convertible_to<std::size_t>... Idx>
    requires (sizeof...(Idx) == SpatialDimension)
  void CheckBounds(Idx... idx) const {
    const std::array<std::size_t, SpatialDimension> indices{static_cast<std::size_t>(idx)...};
    for (std::size_t k = 0; k < SpatialDimension; ++k) {
      if (indices[k] >= extents_[k]) {
        throw std::out_of_range("Field index out of range.");
      }
    }
  }

  static std::size_t Product(const std::array<std::size_t, SpatialDimension>& extents_along_each_axis) {
    std::size_t total = 1;
    for (std::size_t e : extents_along_each_axis) {
      total *= e;
    }
    return total;
  }

  std::string name_;
  std::vector<T> data_;
  std::function<std::array<double, SpatialDimension>(std::array<std::size_t, SpatialDimension>)> location_;
  std::array<std::size_t, SpatialDimension> extents_; // number of points along each axis. Called "extent" to match the mdspan terminology.
};

}  // namespace numerical_sandbox
