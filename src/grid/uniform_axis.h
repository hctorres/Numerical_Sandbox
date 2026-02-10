#pragma once

#include <cstddef>
#include <stdexcept>

namespace numerical_sandbox {

// UniformAxis should be defined before UniformCartesianMesh and outside any class or template
class UniformAxis {
public:
    UniformAxis(double min, double max, std::size_t n_steps) : min_(min), max_(max), n_steps_(n_steps) {
        if (max <= min) {
            throw std::invalid_argument("max must be greater than min.");
        }
        if (n_steps == 0) {
            throw std::invalid_argument("n_steps must be greater than 0."); 
        }
    } 

    std::size_t NumPoints() const { return n_steps_ + 1; }

    double Point(std::size_t i) const {
        if (!ValidIndex(i)) {
            throw std::out_of_range("Index out of range.");
        }
        return min_ + i * StepSize();
    }

    double StepSize() const { return (max_ - min_) / n_steps_; }

    bool ValidIndex(std::size_t i) const { return i <= n_steps_; }

private:
    double min_, max_;
    std::size_t n_steps_;
};

}