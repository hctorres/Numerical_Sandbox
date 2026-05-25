module;
#include <cstddef>
#include <ranges>

export module mesh;

namespace numerical_sandbox {

// Abstract mesh base. Flat-index virtual interface — the only signature
// uniform across every SpatialDimension AND across structured/unstructured
// meshes. Per-axis access and structured iteration live non-virtually on the
// StructuredMesh subtree (variadic templates and per-dim return types cannot
// be virtual).
//
// Faces in N-D have orientation (they are the (SpatialDimension-1)-dim
// entities at cell boundaries). NFaces() is the total face count across all
// orientations; the per-orientation decomposition lives on
// StructuredMesh<SpatialDimension>.
export template <std::size_t SpatialDimension>
  requires (SpatialDimension >= 1 && SpatialDimension <= 3)
class Mesh {
 public:
  virtual ~Mesh() = default;

  constexpr std::size_t GetSpatialDimension() const { return SpatialDimension; }

  virtual std::size_t NCells() const = 0;
  virtual std::size_t NFaces() const = 0;
  virtual std::size_t NVerts() const = 0;

  // Flat per-entity validity checks — non-virtual, uniform, depend only on
  // the virtual totals.
  bool ValidCellIndex(std::size_t flat_index) const {
    return flat_index < NCells();
  }
  bool ValidFaceIndex(std::size_t flat_index) const {
    return flat_index < NFaces();
  }
  bool ValidVertexIndex(std::size_t flat_index) const {
    return flat_index < NVerts();
  }

  // Flat per-entity linear ranges — non-virtual. Plain Indices() would be
  // ambiguous on a mesh; split by entity kind.
  auto CellIndices() const {
    return std::views::iota(std::size_t{0}, NCells());
  }
  auto FaceIndices() const {
    return std::views::iota(std::size_t{0}, NFaces());
  }
  auto VertIndices() const {
    return std::views::iota(std::size_t{0}, NVerts());
  }
};

}  // namespace numerical_sandbox
