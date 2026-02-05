#pragma once

#include <array>
#include <stdexcept>
#include <numeric>

#include "vertex.h"
#include "line.h"

namespace numerical_sandbox {

namespace nsb = numerical_sandbox;

template <std::size_t N>
class Rectangle {
  static_assert(N == 2 || N == 3, "Rectangle only supports 2D or 3D for this constructor.");
public:

  // Assumes vertices are given in order: a->b->c->d so that ab and bc are adjacent perpendicular sides
  Rectangle(const nsb::Vertex<N>& a, const nsb::Vertex<N>& b, const nsb::Vertex<N>& c, const nsb::Vertex<N>& d)
      : a(a), b(b), c(c), d(d) {
    // ab and ac must be perpendicular
    const Line line_ab(a,b);
    const Line line_bc(b,c);
    const Line line_cd(c,d);
    const Line line_da(d,a);

    // Error checking
    // Check that opposite sides be parallel
    if (!(line_ab.Direction() == Line(d,c).Direction())) {
      throw std::invalid_argument("Line ab and cd are not parallel; cannot form a rectangle");
    }
    if (!(line_bc.Direction() == Line(a,d).Direction())) {
      throw std::invalid_argument("Line bc and da are not parallel; cannot form a rectangle");
    }

    // Check that opposite sides are equal in Length
    if ( (line_ab.Length() != line_cd.Length()) || (line_bc.Length() != line_da.Length())) {
      throw std::invalid_argument("Opposite sides of rectangle must be equal in length");
    }

    // Check that the sides have non-zero length
    if (line_ab.Length() == 0 || line_bc.Length() == 0 || line_cd.Length() == 0 || line_da.Length() == 0 ) {
      throw std::invalid_argument("Cannot form rectangle with zero-length side");
    }

    // Check that adjacent sides are perpendicular
    const std::array<double, N> ab_direction = line_ab.Direction();
    const std::array<double, N> bc_direction = line_bc.Direction();
    const double dot_product = std::inner_product(ab_direction.begin(), ab_direction.end(), bc_direction.begin(), 0.0);
    if (std::abs(dot_product) > 1e-12) {
      throw std::invalid_argument("Adjacent sides ab and bc are not perpendicular; cannot form a rectangle");
    }
  }

  double Width() const {
    return Line(a,b).Length();
  }

  double Height() const {
    return Line(b,c).Length();
  }

  double Area() const {
    return Width() * Height();
  }

  // Returns the unit normal vector as an array
  // Normal is computed using right-hand rule from ab x ad
  std::array<double, 3> UnitNormal() const {

    // find the normal using cross product of ab and ad
    const std::array<double, N> ab = Line(a,b).Direction();
    const std::array<double, N> ad = Line(a,d).Direction();

    // lambda function to compute cross product
    auto cross_product = [](const std::array<double, 3>& u, const std::array<double, 3>& v) {
      return std::array<double, 3>{
        u[1]*v[2] - u[2]*v[1],
        u[2]*v[0] - u[0]*v[2],
        u[0]*v[1] - u[1]*v[0]
      };
    };

    // Compute the non-normalized normal vector
    std::array<double, 3> normal;
    if constexpr (N == 3) {
      normal = cross_product(ab, ad);
    } else {
      std::array<double, 3> u = {ab[0], ab[1], 0.0};
      std::array<double, 3> v = {ad[0], ad[1], 0.0};
      normal = cross_product(u, v);
    }

    // Normalize so that we can return a unit normal
    const double magnitude = std::sqrt(std::inner_product(normal.begin(), normal.end(), normal.begin(), 0.0));
    
    const std::array<double, 3> unit_normal = {normal.at(0)/magnitude, normal.at(1)/magnitude, normal.at(2)/magnitude};

    return unit_normal;
  }

  std::set<Vertex<N>> Vertices() const {
    return {a, b, c, d};
  }

private:
  Vertex<N> a,b,c,d;
};

}  // namespace numerical_sandbox
