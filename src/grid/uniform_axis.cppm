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

}  // namespace numerical_sandbox
