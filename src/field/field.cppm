module;
#include <array>
#include <concepts>
#include <cstddef>
#include <functional>
#include <ranges>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

export module field;

namespace numerical_sandbox {

// Non-owning row-major view over a flat buffer — equivalent to
// std::mdspan<T, std::dextents<std::size_t, SpatialDimension>> with
// layout_right. Used now because libstdc++ 15 (every CI image) ships no
// <mdspan> header. Master plan step F2 swaps this
// for std::mdspan once the spack mdspan package lands; the variadic
// operator() surface is chosen so the swap is mechanical (view(i, j) →
// view[i, j]).
//
// T may be const-qualified for read-only views; operator() returns T& which
// becomes const T& in that case. The view is shallow-const: a const view
// still grants T& to the underlying buffer (mirrors std::span / mdspan).
export template <std::size_t SpatialDimension, typename T>
  requires (SpatialDimension >= 1 && SpatialDimension <= 3)
class FlatView {
 public:
  constexpr FlatView(T* data, std::array<std::size_t, SpatialDimension> extents) noexcept
      : data_(data), extents_(extents) {}

  // Fold-based row-major offset: ((i0 * e1 + i1) * e2 + i2) * ... + i_{N-1}.
  // Last axis varies fastest, matching HDF5 / numpy / std::mdspan
  // layout_right. e0 deliberately does not appear in the product.
  template <std::convertible_to<std::size_t>... Idx>
    requires (sizeof...(Idx) == SpatialDimension)
  constexpr T& operator()(Idx... idx) const {
    const std::array<std::size_t, SpatialDimension> indices{static_cast<std::size_t>(idx)...};
    std::size_t flat = 0;
    for (std::size_t k = 0; k < SpatialDimension; ++k) {
      flat = flat * extents_[k] + indices[k];
    }
    return data_[flat];
  }

  constexpr const std::array<std::size_t, SpatialDimension>& extents() const noexcept {
    return extents_;
  }
  constexpr T* data() const noexcept { return data_; }

 private:
  T* data_;
  std::array<std::size_t, SpatialDimension> extents_;
};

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
  constexpr std::size_t Extent(std::size_t axis) const noexcept { return extents_[axis]; }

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

  // Row-major views over the flat buffer. To swaps the return type to
  // std::mdspan; the variadic operator() surface stays the same.
  auto View() {
    return FlatView<SpatialDimension, T>(data_.data(), extents_);
  }

  auto View() const {
    return FlatView<SpatialDimension, const T>(data_.data(), extents_);
  }

  // Element access — forwards to the view's variadic operator().
  template <std::convertible_to<std::size_t>... Idx>
    requires (sizeof...(Idx) == SpatialDimension)
  T& operator()(Idx... idx) {
    return View()(idx...);
  }

  template <std::convertible_to<std::size_t>... Idx>
    requires (sizeof...(Idx) == SpatialDimension)
  const T& operator()(Idx... idx) const {
    return View()(idx...);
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

  static std::size_t Product(const std::array<std::size_t, SpatialDimension>& a) {
    std::size_t total = 1;
    for (std::size_t e : a) {
      total *= e;
    }
    return total;
  }

  std::string name_;
  std::vector<T> data_;
  std::function<std::array<double, SpatialDimension>(std::array<std::size_t, SpatialDimension>)> location_;
  std::array<std::size_t, SpatialDimension> extents_;
};

}  // namespace numerical_sandbox
