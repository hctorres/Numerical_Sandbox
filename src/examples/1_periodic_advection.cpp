// Linear advection on a fully periodic 1D domain, built through the domain /
// case layer: StructuredDomain -> Case -> field -> operators. The Case owns the grid, the
// field registry, the boundary condition bindings and the HDF5 layout; the time
// loop and the operator calls stay here in the user program.
//
// The domain is periodic, so its boundary inventory is empty — there are no
// boundary conditions to bind, ApplyBoundaryConditions has no work to do, and
// the derivative stencils are centered at every point (they wrap the seam).
//
// Standard headers are included before the module imports: with Clang + the
// libstdc++ global module fragment, textual #includes of glibc-backed headers
// (via <chrono>/<cstdio>) after an import trip an asm-label redeclaration bug.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <numbers>

import structured_domain;
import field;
import differential_operators;
import finite_difference;
import simulation_case;
import structured_grid;
import uniform_cartesian_grid;

int main() {
  namespace nsb = numerical_sandbox;

  // StructuredDomain:
  const double x_min = 0.0;
  const double x_max = 2.0 * std::numbers::pi;

  // Uniform Grid:
  const std::size_t n_points = 100;

  // advection speed
  const double c = 1.0;  

  // Time stepping: forward Euler on du/dt = -c du/dx.
  const double t_final = (x_max - x_min) / c;  // one full period
  const double dt = t_final / 1000;  // small enough for stability and accuracy

  // IO
  const std::size_t write_interval = 50;

  /////////////////////////////////////////////////////////////////////////////
  // Domain -> discretization -> case -> field. Each step is explicit: the
  // domain is continuous geometry + topology; discretizing it is a separate,
  // named choice (a uniform Cartesian grid here); the Case orchestrates over
  // whatever grid it is handed.
  /////////////////////////////////////////////////////////////////////////////
  const nsb::StructuredDomain<1> domain(x_min, x_max,
                                        nsb::AxisTopology::Periodic);

  // Discretize explicitly: a uniform Cartesian grid with n_points
  // (periodic drops the duplicate seam point). Swapping this line is how
  // you'd choose a different discretization later. e.g nonuniform grid or mesh with cells etc.
  auto grid = domain.DiscretizeUniform({n_points});

  // The Case takes its own copy of the grid — it is a small value type, so no
  // std::move is needed (and `grid` stays usable afterward).
  nsb::Case<1> simulation(grid);

  // Extents and the location function are stamped from the grid; the Case owns
  // the field, so nothing has to be kept alive by hand.
  auto& u = simulation.CreateField("u");

  // Nothing to bind on a fully periodic domain — Validate() confirms that
  // rather than leaving it assumed.
  simulation.Validate();

  for (const std::size_t i : u.Indices()) {
    u(i) = std::sin(u.Location({i})[0]);
  }

  // 2nd-order central differences everywhere; on this grid the stencil wraps
  // the seam instead of falling back to one-sided boundary windows.
  const nsb::FiniteDifference fd{2};

  /////////////////////////////////////////////////////////////////////////////
  // Time stepping + HDF5 output (grid/x plus time_step/<n>/, the layout
  // postprocess/animate_field.py consumes)
  /////////////////////////////////////////////////////////////////////////////
  simulation.OpenOutput("periodic_advection.h5");

  double t = 0.0;
  std::size_t time_step = 0;
  simulation.WriteTimeStep(time_step, t);

  while (t < t_final) {
    t += dt;
    ++time_step;

    const auto du_dx = nsb::Partial<0>(u, simulation.Grid(), fd);
    // Forward Euler update.
    for (const std::size_t i : u.Indices()) {
      u(i) += -c * du_dx(i) * dt;
    }

    // A no-op here (no physical faces), but this is the slot every bounded case
    // needs, and the one a future parallel slice fills with halo exchange.
    simulation.ApplyBoundaryConditions();

    if (time_step % write_interval == 0) {
      simulation.WriteTimeStep(time_step, t);
    }
  }

  simulation.CloseOutput();

  /////////////////////////////////////////////////////////////////////////////
  // Error against the exact solution, which just translates: sin(x - c t).
  // With periodic wrap there is no inflow boundary to pollute the solution,
  // so the error stays at truncation level (forward Euler's O(dt) dominates).
  /////////////////////////////////////////////////////////////////////////////
  double max_error = 0.0;
  for (const std::size_t i : u.Indices()) {
    const double x = u.Location({i})[0];
    max_error = std::max(max_error, std::abs(u(i) - std::sin(x - c * t)));
  }
  std::cout << "max |u - u_exact| at t = " << t << ": " << max_error << "\n";

  return 0;
}
