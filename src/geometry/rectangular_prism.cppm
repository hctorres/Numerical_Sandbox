module;

export module rectangular_prism;

namespace numerical_sandbox {

export class RectangularPrism {
public:
    RectangularPrism(double length, double width, double height)
        : length_(length), width_(width), height_(height) {}

    double length() const { return length_; }
    double width() const { return width_; }
    double height() const { return height_; }

    double volume() const {
        return length_ * width_ * height_;
    }

    double surfaceArea() const {
        return 2 * (length_ * width_ + width_ * height_ + height_ * length_);
    }

private:
    double length_;
    double width_;
    double height_;
};

} // namespace numerical_sandbox
