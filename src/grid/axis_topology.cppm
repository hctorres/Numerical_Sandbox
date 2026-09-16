module;
#include <string_view>

export module axis_topology;

namespace numerical_sandbox {

// Per-axis topology of a structured grid. Bounded is the zero/default state so
// a value-initialized array ({}) means "all axes bounded". A Periodic axis has
// its two ends identified rather than bounded: the grid stores n unique points
// (no duplicate endpoint), and the spacing at index n - 1 is the wrap cell
// (last point back around to the first).
export enum class AxisTopology { Bounded, Periodic };

// The canonical spelling of a topology, for anything that has to name one
// (HDF5 attributes, diagnostics). It lives next to the enum so every writer
// spells it the same way. The switch deliberately has no default: a new
// enumerator must then be named here or -Wswitch fails the build, rather than
// silently reaching a file as the wrong label.
export constexpr std::string_view AxisTopologyName(AxisTopology topology) {
  std::string_view name;
  switch (topology) {
    case AxisTopology::Bounded:
      name = "bounded";
      break;
    case AxisTopology::Periodic:
      name = "periodic";
      break;
  }
  return name;
}

}  // namespace numerical_sandbox
