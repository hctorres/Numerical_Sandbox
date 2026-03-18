module;
#include <array>
#include <stdexcept>
#include <ranges>

export module uniform_cartesian_grid;

import grid_point;
import uniform_axis;
import cartesian_grid;

namespace numerical_sandbox {

export template <std::size_t SpatialDimension>
class UniformCartesianGrid : public CartesianGrid<SpatialDimension> {
public:
    virtual ~UniformCartesianGrid() = default;
private:
    std::array<UniformAxis, SpatialDimension> uniform_axes_;
};

template <>
class UniformCartesianGrid<1> : public CartesianGrid<1> {
public:
    UniformCartesianGrid(const double x_min, const double x_max, const std::size_t n_steps_x)
        : CartesianGrid<1>(n_steps_x+1), uniform_axes_({UniformAxis(x_min, x_max, n_steps_x)}) {}

    // Grid interface methods
    GridPoint<1> Point(std::size_t i) const override final{
        if ( !ValidIndex(i) ) {
            throw std::out_of_range("Index out of range.");
        }
        return GridPoint<1>(uniform_axes_[0].Point(i));
    }

    // CartesianGrid interface methods
    // Find the distance between the point at index i and the next point (i+1). 
    double Dx(std::size_t i) const override final { 
        if ( !ValidIndex(i) || !ValidIndex(i+1)) {
            throw std::out_of_range("Index out of range.");
        }
        return Dx(); 
    }

    // UniformCartesianGrid specific methods
    double Dx() const { return uniform_axes_[0].StepSize(); }

    auto Indices() const {
        return uniform_axes_[0].Indices();
    }

    // Problem to be solved with point functor but maybe for later
    //auto Points() const {
    //    return std::views::transform(Indices(), [this](std::size_t i) { return Point(i); });
    //}

//    void WriteToFile(const std::string& filename) const {
//        // Placeholder for a method that writes the grid points to a file.
//        // This is just an example and does not perform any actual file I/O.
//        std::vector<GridPoint<1>> points(std::from_range, Points());
//    }

private:
    std::array<UniformAxis, 1> uniform_axes_;
};

// 2D specialization
template <>
class UniformCartesianGrid<2> : public CartesianGrid<2> {
public:
    UniformCartesianGrid(const double x_min, const double x_max, const std::size_t n_steps_x,
                         const double y_min, const double y_max, const std::size_t n_steps_y)
        : CartesianGrid<2>(n_steps_x+1, n_steps_y+1), uniform_axes_({UniformAxis(x_min, x_max, n_steps_x), UniformAxis(y_min, y_max, n_steps_y)}) {}

    // Grid interface methods
    GridPoint<2> Point(std::size_t i, std::size_t j) const override final{
        return GridPoint<2>(uniform_axes_[0].Point(i), uniform_axes_[1].Point(j));
    }

    // CartesianGrid interface methods
    double Dx(std::size_t i) const override final { 
        if ( !ValidIndex(i, 0) || !ValidIndex(i+1, 0)) {
            throw std::out_of_range("Index out of range.");
        }
        return Dx(); 
    }

    double Dy(std::size_t j) const override final { 
        if ( !ValidIndex(0, j) || !ValidIndex(0, j+1)) {
            throw std::out_of_range("Index out of range.");
        }
        return Dy(); 
    }

    // UniformCartesianGrid specific methods
    double Dx() const { return uniform_axes_[0].StepSize(); }
    double Dy() const { return uniform_axes_[1].StepSize(); }

    auto IndicesX() const {
        return uniform_axes_[0].Indices();
    }

    auto IndicesY() const {
        return uniform_axes_[1].Indices();
    }

    auto Indices() const {
        return std::views::cartesian_product(IndicesX(), IndicesY());
    }

private:
    std::array<UniformAxis, 2> uniform_axes_;
};

}  // namespace numerical_sandbox   