#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <stdexcept>

import structured_domain;
import field;
import simulation_case;
import structured_grid;
import uniform_cartesian_grid;

using namespace numerical_sandbox;

// --- Case: grid + field registry --------------------------------------------

TEST(Case, ExposesTheDiscretizedGrid) {
  const StructuredDomain<2> domain(
      std::array<Interval, 2>{Interval{0.0, 1.0}, Interval{0.0, 1.0}},
      std::array<AxisTopology, 2>{AxisTopology::Periodic,
                                  AxisTopology::Bounded});
  const Case<2> sim(domain.DiscretizeUniform({4, 4}));

  // Periodic axis: 4 cells -> 4 points. Bounded axis: 4 cells -> 5 points.
  EXPECT_EQ(4u, sim.Grid().NumPoints<0>());
  EXPECT_EQ(5u, sim.Grid().NumPoints<1>());
  EXPECT_TRUE(sim.Grid().IsPeriodic<0>());
  EXPECT_FALSE(sim.Grid().IsPeriodic<1>());
}

TEST(Case, CreateFieldStampsExtentsFromTheGrid) {
  const StructuredDomain<1> domain(0.0, 1.0);
  Case<1> sim(domain.DiscretizeUniform({10}));
  const auto& f = sim.CreateField("u");

  EXPECT_EQ("u", f.Name());
  EXPECT_EQ(11u, f.Size());
  EXPECT_DOUBLE_EQ(sim.Grid().Point(5).x(), f.Location({5})[0]);
}

// 2D coverage of the extent stamping and location wiring CreateField inherits
// from the (now private) MakeField helper: per-axis extents and the location
// of every point track the grid.
TEST(Case, CreateFieldStampsExtentsAndLocationIn2D) {
  const StructuredDomain<2> domain(
      std::array<Interval, 2>{Interval{0.0, 1.0}, Interval{0.0, 2.0}});
  Case<2> sim(domain.DiscretizeUniform({3, 6}));  // 4 x 7 points.
  const auto& f = sim.CreateField("u");

  EXPECT_EQ(4u, f.Extent(0));
  EXPECT_EQ(7u, f.Extent(1));
  EXPECT_EQ(28u, f.Size());

  // Iterate the field's own multi-index range and reach grid points through
  // the base StructuredGrid surface (FlatIndex + flat Point), since Grid()
  // hands back the base rather than the uniform leaf.
  for (const auto [i, j] : f.StructuredIndices()) {
    const auto location = f.Location({i, j});
    const auto point = sim.Grid().Point(sim.Grid().FlatIndex({i, j}));
    EXPECT_DOUBLE_EQ(point.x(), location[0]);
    EXPECT_DOUBLE_EQ(point.y(), location[1]);
  }
}

TEST(Case, CreateFieldRejectsDuplicateNames) {
  const StructuredDomain<1> domain(0.0, 1.0);
  Case<1> sim(domain.DiscretizeUniform({4}));
  sim.CreateField("u");
  EXPECT_THROW(sim.CreateField("u"), std::invalid_argument);
}

TEST(Case, GetFieldReturnsTheRegisteredField) {
  const StructuredDomain<1> domain(0.0, 1.0);
  Case<1> sim(domain.DiscretizeUniform({4}));
  auto& created = sim.CreateField("u");
  created(0) = 7.0;

  EXPECT_DOUBLE_EQ(7.0, sim.GetField("u")(0));
  EXPECT_EQ(&created, &sim.GetField("u"));
  EXPECT_THROW(sim.GetField("nope"), std::invalid_argument);
}

// --- Case: boundary inventory + binding rules -------------------------------

TEST(Case, FullyPeriodicDomainHasNoBoundaries) {
  const StructuredDomain<1> domain(0.0, 1.0, AxisTopology::Periodic);
  const Case<1> sim(domain.DiscretizeUniform({8}));
  EXPECT_TRUE(sim.Boundaries().empty());
}

TEST(Case, BoundedDomainListsTwoFacesPerAxis) {
  const StructuredDomain<2> domain(0.0, 1.0, 0.0, 1.0);
  const Case<2> sim(domain.DiscretizeUniform({4, 4}));
  EXPECT_EQ(4u, sim.Boundaries().size());
}

TEST(Case, SettingAConditionOnAPeriodicAxisThrows) {
  const StructuredDomain<1> domain(0.0, 1.0, AxisTopology::Periodic);
  Case<1> sim(domain.DiscretizeUniform({8}));
  sim.CreateField("u");
  EXPECT_THROW(
      sim.SetBoundaryCondition<0>("u", Side::Lower, Dirichlet{0.0}),
      std::invalid_argument);
}

TEST(Case, SettingAConditionOnAnUnknownFieldThrows) {
  const StructuredDomain<1> domain(0.0, 1.0);
  Case<1> sim(domain.DiscretizeUniform({4}));
  EXPECT_THROW(
      sim.SetBoundaryCondition<0>("nope", Side::Lower, Dirichlet{0.0}),
      std::invalid_argument);
}

// --- Case: Validate ---------------------------------------------------------

// A field that binds nothing is exempt — diagnostic/output fields need no
// conditions, and on a periodic domain nothing can be bound at all.
TEST(Case, ValidateAcceptsAFieldWithNoBindings) {
  const StructuredDomain<1> domain(0.0, 1.0);
  Case<1> sim(domain.DiscretizeUniform({4}));
  sim.CreateField("diagnostic");
  EXPECT_NO_THROW(sim.Validate());
}

TEST(Case, ValidateAcceptsFullFaceCoverage) {
  const StructuredDomain<1> domain(0.0, 1.0);
  Case<1> sim(domain.DiscretizeUniform({4}));
  sim.CreateField("u");
  sim.SetBoundaryCondition<0>("u", Side::Lower, Dirichlet{0.0});
  sim.SetBoundaryCondition<0>("u", Side::Upper, Dirichlet{1.0});
  EXPECT_NO_THROW(sim.Validate());
}

// Binding one end but not the other is the bug Validate exists to catch.
TEST(Case, ValidateRejectsPartialFaceCoverage) {
  const StructuredDomain<1> domain(0.0, 1.0);
  Case<1> sim(domain.DiscretizeUniform({4}));
  sim.CreateField("u");
  sim.SetBoundaryCondition<0>("u", Side::Lower, Dirichlet{0.0});
  EXPECT_THROW(sim.Validate(), std::invalid_argument);
}

TEST(Case, ValidateIgnoresUnboundAxesOnMixedTopology) {
  const StructuredDomain<2> domain(
      std::array<Interval, 2>{Interval{0.0, 1.0}, Interval{0.0, 1.0}},
      std::array<AxisTopology, 2>{AxisTopology::Periodic,
                                  AxisTopology::Bounded});
  Case<2> sim(domain.DiscretizeUniform({4, 4}));
  sim.CreateField("u");
  // Only the bounded axis has faces, and both are bound.
  sim.SetBoundaryCondition<1>("u", Side::Lower, Dirichlet{0.0});
  sim.SetBoundaryCondition<1>("u", Side::Upper, Dirichlet{1.0});
  EXPECT_NO_THROW(sim.Validate());
}

// --- Case: ApplyBoundaryConditions ------------------------------------------

TEST(Case, DirichletWritesBoundaryPointsAndLeavesTheInterior) {
  const StructuredDomain<1> domain(0.0, 1.0);
  Case<1> sim(domain.DiscretizeUniform({4}));  // 5 points.
  auto& f = sim.CreateField("f");
  for (const std::size_t i : f.Indices()) {
    f(i) = -1.0;
  }

  sim.SetBoundaryCondition<0>("f", Side::Lower, Dirichlet{2.0});
  sim.SetBoundaryCondition<0>("f", Side::Upper, Dirichlet{3.0});
  sim.Validate();
  sim.ApplyBoundaryConditions();

  EXPECT_DOUBLE_EQ(2.0, f(0));
  EXPECT_DOUBLE_EQ(3.0, f(4));
  for (std::size_t i = 1; i < 4; ++i) {
    EXPECT_DOUBLE_EQ(-1.0, f(i));
  }
}

// The condition must be written along the whole face, and only on the bounded
// axis — the periodic axis has no face to write.
TEST(Case, DirichletCoversTheWholeFaceOnMixedTopology) {
  const StructuredDomain<2> domain(
      std::array<Interval, 2>{Interval{0.0, 1.0}, Interval{0.0, 1.0}},
      std::array<AxisTopology, 2>{AxisTopology::Periodic,
                                  AxisTopology::Bounded});
  Case<2> sim(domain.DiscretizeUniform({4, 4}));  // 4 x 5 points.
  auto& f = sim.CreateField("f");
  for (const std::size_t i : f.Indices()) {
    f.Data()[i] = -1.0;
  }

  sim.SetBoundaryCondition<1>("f", Side::Lower, Dirichlet{1.0});
  sim.SetBoundaryCondition<1>("f", Side::Upper, Dirichlet{5.0});
  sim.Validate();
  sim.ApplyBoundaryConditions();

  for (std::size_t i = 0; i < 4; ++i) {
    EXPECT_DOUBLE_EQ(1.0, f(i, 0));
    EXPECT_DOUBLE_EQ(5.0, f(i, 4));
    EXPECT_DOUBLE_EQ(-1.0, f(i, 2));  // interior row untouched.
  }
}

// A corner lies on two faces at once. With prescribed values the faces are
// written in axis order, so the later axis wins; a non-corner point on the
// earlier face keeps that face's value.
TEST(Case, CornerPointGoesToTheLaterAxis) {
  const StructuredDomain<2> domain(0.0, 1.0, 0.0, 1.0);
  Case<2> sim(domain.DiscretizeUniform({3, 3}));  // 4 x 4 points.
  auto& f = sim.CreateField("f");

  sim.SetBoundaryCondition<0>("f", Side::Lower, Dirichlet{1.0});
  sim.SetBoundaryCondition<0>("f", Side::Upper, Dirichlet{1.0});
  sim.SetBoundaryCondition<1>("f", Side::Lower, Dirichlet{2.0});
  sim.SetBoundaryCondition<1>("f", Side::Upper, Dirichlet{2.0});
  sim.Validate();
  sim.ApplyBoundaryConditions();

  EXPECT_DOUBLE_EQ(2.0, f(0, 0));  // corner: axis 1 applied last.
  EXPECT_DOUBLE_EQ(1.0, f(0, 1));  // x-lower face, not a corner.
  EXPECT_DOUBLE_EQ(2.0, f(1, 0));  // y-lower face, not a corner.
}

// Bindings are per field: the same face carries different data for each, and a
// field that binds nothing is left alone entirely.
TEST(Case, BindingsArePerField) {
  const StructuredDomain<1> domain(0.0, 1.0);
  Case<1> sim(domain.DiscretizeUniform({4}));
  auto& hot = sim.CreateField("hot");
  auto& cold = sim.CreateField("cold");
  auto& untouched = sim.CreateField("untouched");
  for (const std::size_t i : hot.Indices()) {
    hot(i) = 0.0;
    cold(i) = 0.0;
    untouched(i) = 9.0;
  }

  sim.SetBoundaryCondition<0>("hot", Side::Lower, Dirichlet{100.0});
  sim.SetBoundaryCondition<0>("hot", Side::Upper, Dirichlet{100.0});
  sim.SetBoundaryCondition<0>("cold", Side::Lower, Dirichlet{-100.0});
  sim.SetBoundaryCondition<0>("cold", Side::Upper, Dirichlet{-100.0});
  sim.Validate();
  sim.ApplyBoundaryConditions();

  EXPECT_DOUBLE_EQ(100.0, hot(0));
  EXPECT_DOUBLE_EQ(-100.0, cold(0));
  EXPECT_DOUBLE_EQ(9.0, untouched(0));
}

// A fully periodic case has nothing to apply — the call must be a well-defined
// no-op, since the time loop makes it unconditionally.
TEST(Case, ApplyIsANoOpOnAFullyPeriodicDomain) {
  const StructuredDomain<1> domain(0.0, 1.0, AxisTopology::Periodic);
  Case<1> sim(domain.DiscretizeUniform({8}));
  auto& f = sim.CreateField("f");
  for (const std::size_t i : f.Indices()) {
    f(i) = static_cast<double>(i);
  }

  sim.Validate();
  sim.ApplyBoundaryConditions();

  for (const std::size_t i : f.Indices()) {
    EXPECT_DOUBLE_EQ(static_cast<double>(i), f(i));
  }
}
