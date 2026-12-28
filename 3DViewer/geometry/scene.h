#pragma once

#include <cstddef>
#include <vector>

#include "../math/trasform_matrix.h"

namespace s21 {

class SceneObject {
public:
  virtual ~SceneObject() = default;
  virtual void Transform(const TransformMatrix &matrix) = 0;
};

class Vertex : public SceneObject {
public:
  Vertex() = default;
  Vertex(float x, float y, float z);
  Point3D GetPosition() const;
  void Transform(const TransformMatrix &matrix) override;

private:
  Point3D _position{};
};

class Edge {
public:
  Edge(std::size_t begin, std::size_t end);
  std::size_t GetBegin() const;
  std::size_t GetEnd() const;

private:
  std::size_t _begin;
  std::size_t _end;
};

class Triangle {
public:
  Triangle(std::size_t va, std::size_t vb, std::size_t vc, std::size_t na,
           std::size_t nb, std::size_t nc);
  // vertocles coords
  std::size_t GetVA() const;
  std::size_t GetVB() const;
  std::size_t GetVC() const;
  // normals coords
  std::size_t GetNA() const;
  std::size_t GetNB() const;
  std::size_t GetNC() const;

private:
  std::size_t _va, _vb, _vc;
  std::size_t _na, _nb, _nc;
};

class Figure : public SceneObject {
public:
  const std::vector<Vertex> &GetVertices() const;
  std::vector<Vertex> &GetVertices();

  const std::vector<Edge> &GetEdges() const;
  std::vector<Edge> &GetEdges();

  const std::vector<Triangle> &GetTriangle() const;
  std::vector<Triangle> &GetTriangle();

  const std::vector<Point3D> &GetNormals() const;
  std::vector<Point3D> &GetNormals();
  void Transform(const TransformMatrix &matrix) override;

private:
  std::vector<Vertex> _vertices;
  std::vector<Edge> _edges;
  std::vector<Triangle> _tr;
  std::vector<Point3D> _norm;
};

class Scene {
public:
  const std::vector<Figure> &GetFigures() const;
  std::vector<Figure> &GetFigures();
  void TransformFigures(const TransformMatrix &matrix);

private:
  std::vector<Figure> _figures;
};

} // namespace s21
