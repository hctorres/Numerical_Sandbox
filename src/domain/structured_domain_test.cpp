#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <numbers>
#include <stdexcept>
#include <vector>

import structured_domain;
import structured_grid;
import uniform_cartesian_grid;

using namespace numerical_sandbox;

// --- Construction and accessors ----------------------------------------------

TEST(StructuredDomain, ConstructorValidatesIntervals) {
  EXPECT_THROW(StructuredDomain<1>(1.0, 0.0), std::invalid_argument);
  EXPECT_THROW(StructuredDomain<1>(1.0, 1.0), std::invalid_argument);
  EXPECT_THROW((StructuredDomain<2>(0.0, 1.0, 5.0, 2.0)), std::invalid_argument);
}

TEST(StructuredDomain, TopologyDefaultsToBounded) {
  const StructuredDomain<1> domain(0.0, 1.0);
  EXPECT_EQ(AxisTopology::Bounded, domain.Topology<0>());
}

TEST(StructuredDomain, AccessorsReturnAxisData) {
  const StructuredDomain<2> domain({Interval{0.0, 2.0}, Interval{-1.0, 1.0}},
                         {AxisTopology::Periodic, AxisTopology::Bounded});
  EXPECT_DOUBLE_EQ(0.0, domain.AxisInterval<0>().min);
  EXPECT_DOUBLE_EQ(2.0, domain.AxisInterval<0>().max);
  EXPECT_DOUBLE_EQ(-1.0, domain.AxisInterval<1>().min);
  EXPECT_DOUBLE_EQ(1.0, domain.AxisInterval<1>().max);
  EXPECT_EQ(AxisTopology::Periodic, domain.Topology<0>());
  EXPECT_EQ(AxisTopology::Bounded, domain.Topology<1>());
  EXPECT_DOUBLE_EQ(2.0, domain.Length<0>());
  EXPECT_DOUBLE_EQ(2.0, domain.Length<1>());
}

// --- Boundary inventory ------------------------------------------------------

TEST(StructuredDomain, FullyPeriodicHasNoBoundaries) {
  const StructuredDomain<1> domain(0.0, 1.0, AxisTopology::Periodic);
  EXPECT_TRUE(domain.Boundaries().empty());
}

TEST(StructuredDomain, BoundedAxisContributesTwoFaces) {
  const StructuredDomain<1> domain(0.0, 1.0);
  const std::vector<Boundary> expected = {Boundary{0, Side::Lower},
                                          Boundary{0, Side::Upper}};
  EXPECT_EQ(expected, domain.Boundaries());
}

TEST(StructuredDomain, MixedTopologyListsOnlyBoundedFaces) {
  const StructuredDomain<2> domain({Interval{0.0, 1.0}, Interval{0.0, 1.0}},
                         {AxisTopology::Periodic, AxisTopology::Bounded});
  const std::vector<Boundary> expected = {Boundary{1, Side::Lower},
                                          Boundary{1, Side::Upper}};
  EXPECT_EQ(expected, domain.Boundaries());
}

TEST(StructuredDomain, FullyBounded3DHasSixFaces) {
  const StructuredDomain<3> domain(
      {Interval{0.0, 1.0}, Interval{0.0, 1.0}, Interval{0.0, 1.0}});
  EXPECT_EQ(6u, domain.Boundaries().size());
}

// --- DiscretizeUniform -------------------------------------------------------

TEST(StructuredDomain, DiscretizeBoundedAxisKeepsBothEndpoints) {
  const StructuredDomain<1> domain(0.0, 1.0);
  const auto grid = domain.DiscretizeUniform({10});

  EXPECT_FALSE(grid.IsPeriodic<0>());
  EXPECT_EQ(11u, grid.NumPoints());  // n + 1 points.
  EXPECT_DOUBLE_EQ(0.0, grid.Point(0).x());
  EXPECT_DOUBLE_EQ(1.0, grid.Point(10).x());
  EXPECT_DOUBLE_EQ(0.1, grid.Spacing<0>());
}

TEST(StructuredDomain, DiscretizePeriodicAxisDropsDuplicateEndpoint) {
  const double two_pi = 2.0 * std::numbers::pi;
  const std::size_t n_cells = 16;
  const double h = two_pi / static_cast<double>(n_cells);

  const StructuredDomain<1> domain(0.0, two_pi, AxisTopology::Periodic);
  const auto grid = domain.DiscretizeUniform({n_cells});

  EXPECT_TRUE(grid.IsPeriodic<0>());
  EXPECT_EQ(n_cells, grid.NumPoints());  // n points, not n + 1.
  EXPECT_DOUBLE_EQ(0.0, grid.Point(0).x());
  EXPECT_NEAR(two_pi - h, grid.Point(n_cells - 1).x(),
              1e-12);                                   // last point: max - h.
  EXPECT_NEAR(h, grid.Spacing<0>(n_cells - 1), 1e-12);  // wrap cell is valid.
}

TEST(StructuredDomain, DiscretizeMixed2D) {
  const StructuredDomain<2> domain({Interval{0.0, 1.0}, Interval{0.0, 2.0}},
                         {AxisTopology::Periodic, AxisTopology::Bounded});
  const auto grid = domain.DiscretizeUniform({8, 4});

  EXPECT_TRUE(grid.IsPeriodic<0>());
  EXPECT_FALSE(grid.IsPeriodic<1>());
  EXPECT_EQ(8u, grid.NumPoints<0>());  // periodic: n.
  EXPECT_EQ(5u, grid.NumPoints<1>());  // bounded: n + 1.
  EXPECT_DOUBLE_EQ(0.125, grid.Spacing<0>());
  EXPECT_DOUBLE_EQ(0.5, grid.Spacing<1>());
}

TEST(StructuredDomain, DiscretizePeriodicNeedsAtLeastTwoCells) {
  const StructuredDomain<1> domain(0.0, 1.0, AxisTopology::Periodic);
  EXPECT_THROW(domain.DiscretizeUniform({1}), std::invalid_argument);
}

TEST(StructuredDomain, DiscretizeBoundedRejectsZeroCells) {
  const StructuredDomain<1> domain(0.0, 1.0);
  EXPECT_THROW(domain.DiscretizeUniform({0}), std::invalid_argument);
}
