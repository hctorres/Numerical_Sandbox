module;
#include <cstddef>
#include <ranges>
#include <stdexcept>

export module uniform_axis;

namespace numerical_sandbox {

export class UniformAxis {
public:
    constexpr UniformAxis(double min, double max, std::size_t n_steps)
        : min_(min),
          max_(max),
          n_steps_(n_steps),
          step_size_(ValidateAndComputeStepSize(min, max, n_steps)) {}

    constexpr std::size_t NumPoints() const noexcept { return n_steps_ + 1; }

    constexpr double Coordinate(std::size_t i) const {
        if (!ValidIndex(i)) {
            throw std::out_of_range("Index out of range.");
        }
        return min_ + i * step_size_;
    }

    constexpr double StepSize() const noexcept { return step_size_; }
    constexpr double Min() const noexcept { return min_; }
    constexpr double Max() const noexcept { return max_; }

    constexpr bool ValidIndex(std::size_t i) const noexcept { return i <= n_steps_; }

    // Indices() and Coordinates() are constexpr but not noexcept: the view
    // constructors (iota_view, transform_view) are not specified noexcept and
    // implementations may vary. Iteration of Coordinates() can throw if
    // Coordinate(i) is called with an invalid index, though that cannot happen
    // here because Indices() yields only valid indices.
    constexpr auto Indices() const {
        return std::views::iota(std::size_t{0}, NumPoints());
    }

    constexpr auto Coordinates() const {
        return std::views::transform(Indices(), [this](std::size_t i) { return Coordinate(i); });
    }

private:
    static constexpr double ValidateAndComputeStepSize(double min, double max, std::size_t n_steps) {
        if (max <= min) {
            throw std::invalid_argument("max must be greater than min.");
        }
        if (n_steps == 0) {
            throw std::invalid_argument("n_steps must be greater than 0.");
        }
        return (max - min) / n_steps;
    }

    double min_;
    double max_;
    std::size_t n_steps_;
    double step_size_;
};

// n_points evenly spaced points covering the *half-open* interval [min, max):
// step h = (max - min) / n_points, first point at min, last point at max - h.
// Contrast the UniformAxis constructor, which spans the closed [min, max].
//
// This is the axis a periodic direction wants: its two ends are identified, so
// min and max name the same physical location and spanning the closed interval
// would store that seam point twice — two degrees of freedom for one point.
// Build such an axis by hand and nothing downstream can catch the mistake: the
// period is not recoverable from (min, max, n_steps), so the wrap gap from the
// last point back to the first would silently be wrong and every stencil
// crossing the seam would quietly produce garbage. This factory is the one
// place that arithmetic is written.
export constexpr UniformAxis MakePeriodicAxis(double min, double max,
                                              std::size_t n_points) {
    if (n_points < 2) {
        throw std::invalid_argument(
            "MakePeriodicAxis: need at least 2 points.");
    }
    const double step = (max - min) / static_cast<double>(n_points);
    return UniformAxis(min, max - step, n_points - 1);
}

}  // namespace numerical_sandbox
