#include "QT_scene_drawer.h"

#include <vector>

namespace s21 {
// not draw actually just prepare data. update() drawing
void QTSceneDrawer::DrawScene(const Scene &scene) {
  auto lines = CompileToLines(scene);
  auto points = CompileToPoints(scene);
  auto tr = CompileToTriangles(scene);
  _widget->SetLineData(std::move(lines));
  _widget->SetVertexData(std::move(points));
  _widget->SetTriangleData(std::move(tr));
}

std::vector<float> QTSceneDrawer::CompileToLines(const Scene &scene) const {
  std::vector<float> data;
  size_t total_edges = 0;
  for (const auto &f : scene.GetFigures())
    total_edges += f.GetEdges().size();
  // 6 = 2 coordinates(xyz)
  data.reserve(total_edges * 6);

  for (const auto &figure : scene.GetFigures()) {
    const auto &vertices = figure.GetVertices();
    for (const auto &edge : figure.GetEdges()) {
      const Point3D p1 = vertices[edge.GetBegin()].GetPosition();
      const Point3D p2 = vertices[edge.GetEnd()].GetPosition();
      data.insert(data.end(), {p1.X, p1.Y, p1.Z, p2.X, p2.Y, p2.Z});
    }
  }
  return data;
}

std::vector<float> QTSceneDrawer::CompileToPoints(const Scene &scene) const {
  std::vector<float> data;
  std::size_t total_vertices = 0;
  for (const auto &f : scene.GetFigures())
    total_vertices += f.GetVertices().size();
  data.reserve(total_vertices * 3);

  for (const auto &figure : scene.GetFigures()) {
    for (const auto &vertex : figure.GetVertices()) {
      const Point3D &p = vertex.GetPosition();
      data.insert(data.end(), {p.X, p.Y, p.Z});
    }
  }
  return data;
}

std::vector<float> QTSceneDrawer::CompileToTriangles(const Scene &scene) const {
  std::vector<float> data;
  std::size_t total = 0;
  for (const auto &f : scene.GetFigures())
    total += f.GetTriangle().size();
  data.reserve(total * 18); // 3coords *(3v + 3n)

  for (const auto &figure : scene.GetFigures()) {
    const auto &vertices = figure.GetVertices();
    const auto &normals = figure.GetNormals();

    for (const auto &tri : figure.GetTriangle()) {
      const Point3D p1 = vertices[tri.GetVA()].GetPosition();
      const Point3D p2 = vertices[tri.GetVB()].GetPosition();
      const Point3D p3 = vertices[tri.GetVC()].GetPosition();

      const Point3D n1 = (tri.GetNA() < normals.size())
                             ? normals[tri.GetNA()]
                             : Point3D{0.0f, 0.0f, 1.0f};
      const Point3D n2 = (tri.GetNB() < normals.size())
                             ? normals[tri.GetNB()]
                             : Point3D{0.0f, 0.0f, 1.0f};
      const Point3D n3 = (tri.GetNC() < normals.size())
                             ? normals[tri.GetNC()]
                             : Point3D{0.0f, 0.0f, 1.0f};

      data.insert(data.end(),
                  {p1.X, p1.Y, p1.Z, n1.X, n1.Y, n1.Z, p2.X, p2.Y, p2.Z, n2.X,
                   n2.Y, n2.Z, p3.X, p3.Y, p3.Z, n3.X, n3.Y, n3.Z});
    }
  }
  return data;
}

} // namespace s21
