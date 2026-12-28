#include "normalization.h"

#include <algorithm>

#include "geometry/scene.h"

namespace s21 {

struct Bounds {
  Point3D min;
  Point3D max;
};

static Bounds FindBounds(const std::vector<Vertex> &vertices) {
  const Point3D first = vertices.front().GetPosition();
  Bounds bounds{first, first};
  for (const Vertex &vertex : vertices) {
    const Point3D point = vertex.GetPosition();
    bounds.min.X = std::min(bounds.min.X, point.X);
    bounds.min.Y = std::min(bounds.min.Y, point.Y);
    bounds.min.Z = std::min(bounds.min.Z, point.Z);
    bounds.max.X = std::max(bounds.max.X, point.X);
    bounds.max.Y = std::max(bounds.max.Y, point.Y);
    bounds.max.Z = std::max(bounds.max.Z, point.Z);
  }
  return bounds;
}

static void NormalizeVertex(Vertex &vertex, double center_x, double center_y,
                            double center_z, double scale) {
  const Point3D point = vertex.GetPosition();
  vertex = Vertex(static_cast<float>((point.X - center_x) * scale),
                  static_cast<float>((point.Y - center_y) * scale),
                  static_cast<float>((point.Z - center_z) * scale));
}

void Normalize(Figure &figure) {
  auto &vertices = figure.GetVertices();
  if (vertices.empty()) {
    return;
  }

  const auto [min, max] = FindBounds(vertices);
  const double center_x = (double{min.X} + max.X) / 2.0;
  const double center_y = (double{min.Y} + max.Y) / 2.0;
  const double center_z = (double{min.Z} + max.Z) / 2.0;
  const double extent = std::max(
      {double{max.X} - min.X, double{max.Y} - min.Y, double{max.Z} - min.Z});
  const double scale = extent > 0.0 ? 2.0 / extent : 1.0;

  for (Vertex &vertex : vertices) {
    NormalizeVertex(vertex, center_x, center_y, center_z, scale);
  }
}

} // namespace s21
