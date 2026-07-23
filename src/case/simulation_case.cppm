module;
#include <hdf5.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

// The module (and file) are named simulation_case because `case` is a C++
// keyword; the directory keeps the short name.
export module simulation_case;

import structured_domain;
import field;
import field_io;
import grid_io;
import grid_point;
import hdf5_helpers;
import structured_grid;
import uniform_cartesian_grid;

namespace numerical_sandbox {

// --- Boundary conditions ----------------------------------------------------

// Prescribed constant value on the face.
export struct Dirichlet {
  double value;
};

// The set of condition kinds a face can carry.
//
// Deliberately one alternative for now. Periodic is not in here and never will
// be — it is axis topology, not a condition, and a periodic axis has no face to
// condition. The remaining kinds (Neumann, Robin, callable/time-dependent
// payloads) are a decided *not yet*, not an oversight: enforcing a derivative
// condition well wants a ghost layer, which in turn wants Field to grow an
// interior-vs-allocated extents distinction. That is its own slice.
//
// This is the extension point, and it is additive: add the alternative here,
// add a matching ApplyCondition overload below, and Case::ApplyBoundaryConditions
// picks it up through std::visit with no other change. Keeping the variant even
// at size one is what holds SetBoundaryCondition's signature stable across that
// change.
export using BoundaryConditionSpec = std::variant<Dirichlet>;

// --- Case -------------------------------------------------------------------

// Thin orchestrator over the declarative pipeline: it owns the grid it is built
// on, the named fields living on that grid, and the per-field boundary condition
// bindings. The time loop and the operator calls stay in the user program — the
// Case does wiring, validation, BC application, and IO.
//
// Discretization is *not* baked in: the caller picks it explicitly and hands the
// finished grid to the Case (`StructuredDomain::DiscretizeUniform(cells)` today;
// other discretizers later). The grid carries the per-axis topology it was built
// with, so the Case derives its boundary inventory straight from the grid and
// never needs the domain again.
//
// Boundary conditions bind per *field*, not per domain: the same wall can be a
// fixed temperature for T and a no-slip wall for velocity.
export template <std::size_t SpatialDimension>
  requires(SpatialDimension >= 1 && SpatialDimension <= 3)
class Case {
 public:
  // Takes ownership of a fully-built grid — the discretization is the caller's
  // explicit choice, made before the Case exists.
  explicit Case(UniformCartesianGrid<SpatialDimension> grid)
      : grid_(std::move(grid)) {}

  // Non-copyable and non-movable on purpose: every field's location function
  // captures &grid_, so the Case must keep its address once a field exists.
  // Deleting the operations makes that a compile error instead of a dangling
  // reference discovered at run time.
  Case(const Case&) = delete;
  Case& operator=(const Case&) = delete;
  Case(Case&&) = delete;
  Case& operator=(Case&&) = delete;

  // Closing can throw, and a throwing destructor terminates. Releasing the
  // handles is best-effort here; a user who needs to see the failure calls
  // CloseOutput() explicitly.
  ~Case() {
    try {
      CloseOutput();
    } catch (...) {  // NOLINT: nothing useful to do during destruction.
    }
  }

  // Exposed as the coordinate-agnostic structured base, not the concrete
  // uniform leaf: everything the Case's own logic needs (per-axis NumPoints,
  // MultiIndex / FlatIndex, IsPeriodic, flat Point) lives on StructuredGrid,
  // and operators already take a StructuredGrid<N>&. Handing back the base
  // keeps callers off the uniform-only surface, so the day a stretched
  // discretizer produces a different structured leaf, nothing downstream is
  // pinned to this one. (The uniform-only conveniences — Point(i, j),
  // StructuredIndices, no-arg Spacing — are deliberately not reachable here.)
  const StructuredGrid<SpatialDimension>& Grid() const { return grid_; }

  // Physical faces of the discretized problem, derived from the grid's per-axis
  // topology: each bounded axis contributes its Lower and Upper face, a periodic
  // axis contributes none. So a fully periodic case has nothing to bind and
  // nothing to apply. Same inventory StructuredDomain::Boundaries() produces —
  // the grid carries the topology, so the domain is not needed to recover it.
  std::vector<Boundary> Boundaries() const {
    std::vector<Boundary> boundaries;
    [&]<std::size_t... Axis>(std::index_sequence<Axis...>) {
      (AppendAxisBoundaries<Axis>(boundaries), ...);
    }(std::make_index_sequence<SpatialDimension>{});
    return boundaries;
  }

  // Registry-owned field, sized and located from the grid. The returned
  // reference stays valid for the lifetime of the Case (std::map does not
  // invalidate references on later inserts).
  Field<SpatialDimension, double>& CreateField(std::string name) {
    if (fields_.contains(name)) {
      throw std::invalid_argument("Case::CreateField: duplicate field name '" +
                                  name + "'.");
    }
    const auto insertion = fields_.emplace(name, MakeField(name, grid_));
    bindings_.emplace(std::move(name), FaceBindings{});
    return insertion.first->second;
  }

  Field<SpatialDimension, double>& GetField(std::string_view name) {
    return const_cast<Field<SpatialDimension, double>&>(
        std::as_const(*this).GetField(name));
  }

  const Field<SpatialDimension, double>& GetField(std::string_view name) const {
    const auto it = fields_.find(name);
    if (it == fields_.end()) {
      throw std::invalid_argument("Case::GetField: unknown field '" +
                                  std::string(name) + "'.");
    }
    return it->second;
  }

  // Binds one condition to one face of one field. Throws if the axis is
  // periodic (its ends are identified, so there is no boundary there) or the
  // field is unknown.
  template <std::size_t Axis>
    requires(Axis < SpatialDimension)
  void SetBoundaryCondition(std::string_view field_name, Side side,
                            BoundaryConditionSpec bc) {
    if (grid_.template IsPeriodic<Axis>()) {
      throw std::invalid_argument(
          "Case::SetBoundaryCondition: axis is periodic — its ends are "
          "identified, so it has no boundary to condition.");
    }
    const auto it = bindings_.find(field_name);
    if (it == bindings_.end()) {
      throw std::invalid_argument(
          "Case::SetBoundaryCondition: unknown field '" +
          std::string(field_name) + "'.");
    }
    it->second[FaceIndex(Axis, side)] = bc;
  }

  // Completeness check: a field that binds *any* face must bind *every*
  // physical face. Partial coverage is the bug this catches — an unbound wall
  // silently keeps whatever the operators last left there. Fields with zero
  // bindings are exempt: diagnostic and output fields need none, and on a fully
  // periodic domain no field has anything to bind.
  void Validate() const {
    const std::vector<Boundary> faces = Boundaries();
    for (const auto& [name, binding] : bindings_) {
      if (AnyBound(binding)) {
        for (const Boundary& face : faces) {
          if (!binding[FaceIndex(face.axis, face.side)].has_value()) {
            throw std::invalid_argument(
                "Case::Validate: field '" + name +
                "' binds some but not all of its physical faces.");
          }
        }
      }
    }
  }

  // Explicit step in the user's time loop — operators stay pure functions of
  // field x grid, so nothing enforces boundary data implicitly. This is also
  // the slot a future parallel slice fills with halo exchange, since periodic
  // ghost fill is ordinary neighbour communication rather than a condition.
  //
  // Corner/edge policy: a point lying on two faces is written by each in axis
  // order, so the later axis wins. With prescribed values that only matters
  // when two faces disagree at a shared corner, which is over-determined data.
  // (When derivative conditions land, this becomes two passes — values first,
  // then derivative relations skipping already-pinned points — so a prescribed
  // value can never be clobbered by a derivative relation.)
  void ApplyBoundaryConditions() {
    for (auto& [name, field] : fields_) {
      const FaceBindings& binding = bindings_.at(name);
      if (AnyBound(binding)) {
        [&]<std::size_t... Axis>(std::index_sequence<Axis...>) {
          (ApplyAxis<Axis>(field, binding), ...);
        }(std::make_index_sequence<SpatialDimension>{});
      }
    }
  }

  // --- Output ---------------------------------------------------------------
  // Layout matches 0_grid_with_field's, so postprocess/animate_field.py keeps
  // working: grid/<axis> datasets plus a time_step/<n>/ group per written step
  // holding every registered field.

  void OpenOutput(const std::filesystem::path& path) {
    if (file_id_ >= 0) {
      throw std::logic_error("Case::OpenOutput: output is already open.");
    }
    file_id_ = CreateHDF5File(path);
    const hid_t grid_group = CreateHDF5Group(file_id_, "grid");
    WriteHDF5(grid_, grid_group);
    CloseHDF5Group(grid_group);
    time_steps_group_ = CreateHDF5Group(file_id_, "time_step");
  }

  void WriteTimeStep(std::size_t time_step, double time) {
    if (file_id_ < 0) {
      throw std::logic_error(
          "Case::WriteTimeStep: no output open — call OpenOutput first.");
    }
    const hid_t step_group =
        CreateHDF5Group(time_steps_group_, std::to_string(time_step));
    for (const auto& [name, field] : fields_) {
      WriteHDF5(field, step_group);
    }
    WriteHDF5Attribute(step_group, "time_step", time_step);
    WriteHDF5Attribute(step_group, "time", time);
    CloseHDF5Group(step_group);
  }

  // Idempotent, and run by the destructor, so the user program does not have to
  // close explicitly on the happy path.
  void CloseOutput() {
    if (file_id_ >= 0) {
      CloseHDF5Group(time_steps_group_);
      CloseHDF5File(file_id_);
      file_id_ = -1;
      time_steps_group_ = -1;
    }
  }

 private:
  // 2N slots indexed by face: axis-major, Lower then Upper. An empty slot is an
  // unbound face. This shape makes "every physical face covered" a scan rather
  // than a set comparison.
  using FaceBindings =
      std::array<std::optional<BoundaryConditionSpec>, 2 * SpatialDimension>;

  static constexpr std::size_t FaceIndex(std::size_t axis, Side side) {
    return axis * 2 + (side == Side::Upper ? 1 : 0);
  }

  // Appends Axis's two physical faces unless the axis is periodic. IsPeriodic is
  // a compile-time-axis query, so the fold in Boundaries() drives this per axis.
  template <std::size_t Axis>
  void AppendAxisBoundaries(std::vector<Boundary>& boundaries) const {
    if (!grid_.template IsPeriodic<Axis>()) {
      boundaries.push_back(Boundary{Axis, Side::Lower});
      boundaries.push_back(Boundary{Axis, Side::Upper});
    }
  }

  // Field construction wired to the grid: extents stamped from the grid's
  // per-axis point counts, location pulled from grid.Point(). Private on
  // purpose — the returned field borrows the grid through its location closure,
  // so only the Case, which owns grid_ and outlives every field it holds, can
  // set that borrow up safely. (Was slice 1's exported free MakeField;
  // CreateField superseded it once the Case owned the grid.)
  static Field<SpatialDimension, double> MakeField(
      std::string name, const StructuredGrid<SpatialDimension>& grid) {
    const auto extents =
        [&grid]<std::size_t... Axis>(std::index_sequence<Axis...>) {
          return std::array<std::size_t, SpatialDimension>{
              grid.template NumPoints<Axis>()...};
        }(std::make_index_sequence<SpatialDimension>{});

    Field<SpatialDimension, double> field(std::move(name), extents);
    field.SetLocationFunction(
        [&grid](std::array<std::size_t, SpatialDimension> idx) {
          return grid.Point(grid.FlatIndex(idx)).coords();
        });
    return field;
  }

  static bool AnyBound(const FaceBindings& binding) {
    return std::ranges::any_of(
        binding, [](const auto& slot) { return slot.has_value(); });
  }

  // Index of the boundary point along Axis for the given side.
  template <std::size_t Axis>
  std::size_t BoundaryIndex(Side side) const {
    return side == Side::Lower ? 0 : grid_.template NumPoints<Axis>() - 1;
  }

  template <std::size_t Axis>
  void ApplyAxis(Field<SpatialDimension, double>& field,
                 const FaceBindings& binding) {
    for (const Side side : {Side::Lower, Side::Upper}) {
      const auto& slot = binding[FaceIndex(Axis, side)];
      if (slot.has_value()) {
        // Dispatch on the condition kind. New kinds arrive as new
        // ApplyCondition overloads; nothing here changes.
        std::visit(
            [&](const auto& condition) {
              ApplyCondition<Axis>(field, side, condition);
            },
            slot.value());
      }
    }
  }

  // Prescribed value: the boundary points are grid points, so the condition is
  // enforced exactly by writing them. No stencil, no accuracy order.
  template <std::size_t Axis>
  void ApplyCondition(Field<SpatialDimension, double>& field, Side side,
                      const Dirichlet& dirichlet) {
    const std::size_t boundary_i = BoundaryIndex<Axis>(side);
    for (const std::size_t flat : field.Indices()) {
      if (grid_.MultiIndex(flat)[Axis] == boundary_i) {
        field.Data()[flat] = dirichlet.value;
      }
    }
  }

  UniformCartesianGrid<SpatialDimension> grid_;
  // Transparent comparators so string_view lookups do not allocate.
  std::map<std::string, Field<SpatialDimension, double>, std::less<>> fields_;
  std::map<std::string, FaceBindings, std::less<>> bindings_;
  hid_t file_id_ = -1;
  hid_t time_steps_group_ = -1;
};

}  // namespace numerical_sandbox
