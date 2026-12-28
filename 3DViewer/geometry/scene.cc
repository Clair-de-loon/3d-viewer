#include "scene.h"

namespace s21 {

Vertex::Vertex(float x, float y, float z) : _position{x, y, z} {}
Point3D Vertex::GetPosition() const { return _position; }
void Vertex::Transform(const TransformMatrix &matrix) {
  _position = matrix.TransformPoint(_position);
}
const std::vector<Vertex> &Figure::GetVertices() const { return _vertices; }
std::vector<Vertex> &Figure::GetVertices() { return _vertices; }

Edge::Edge(std::size_t begin, std::size_t end) : _begin(begin), _end(end) {}
std::size_t Edge::GetBegin() const { return _begin; }
std::size_t Edge::GetEnd() const { return _end; }
const std::vector<Edge> &Figure::GetEdges() const { return _edges; }
std::vector<Edge> &Figure::GetEdges() { return _edges; }

Triangle::Triangle(std::size_t va, std::size_t vb, std::size_t vc,
                   std::size_t na, std::size_t nb, std::size_t nc)
    : _va(va), _vb(vb), _vc(vc), _na(na), _nb(nb), _nc(nc) {}
std::size_t Triangle::GetVA() const { return _va; }
std::size_t Triangle::GetVB() const { return _vb; }
std::size_t Triangle::GetVC() const { return _vc; }
std::size_t Triangle::GetNA() const { return _na; }
std::size_t Triangle::GetNB() const { return _nb; }
std::size_t Triangle::GetNC() const { return _nc; }

const std::vector<Triangle> &Figure::GetTriangle() const { return _tr; }
std::vector<Triangle> &Figure::GetTriangle() { return _tr; }

void Figure::Transform(const TransformMatrix &matrix) {
  for (Vertex &vertex : _vertices) {
    vertex.Transform(matrix);
  }
  matrix.TransformNormals(_norm);
}
const std::vector<Figure> &Scene::GetFigures() const { return _figures; }
std::vector<Figure> &Scene::GetFigures() { return _figures; }
void Scene::TransformFigures(const TransformMatrix &matrix) {
  for (Figure &figure : _figures) {
    figure.Transform(matrix);
  }
}
const std::vector<Point3D> &Figure::GetNormals() const { return _norm; }
std::vector<Point3D> &Figure::GetNormals() { return _norm; }

} // namespace s21
