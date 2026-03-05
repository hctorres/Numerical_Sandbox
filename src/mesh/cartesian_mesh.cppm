module;
#include <cstddef>

export module cartesian_mesh;

import structured_mesh;

namespace numerical_sandbox {

export template <std::size_t SpatialDimension>
class CartesianMesh : public StructuredMesh<SpatialDimension> {
public:
    virtual ~CartesianMesh() = default;
};

// 1D specialization
export template <>
class CartesianMesh<1> : public StructuredMesh<1> {
public:
    CartesianMesh(std::size_t num_points_i) : StructuredMesh<1>(num_points_i) {}
    virtual ~CartesianMesh() = default;

    // CartesianMesh specific methods
    std::size_t NCellX() const { return NCellsI(); }
    std::size_t NVertX() const { return NVertsI(); }
    std::size_t NFaceX() const { return NFacesI(); }

};

}  // namespace numerical_sandbox   