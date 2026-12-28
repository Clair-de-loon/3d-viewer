#pragma once
#include <array>
#include <span>

namespace s21 {

struct Point3D {
  float X{0.0f};
  float Y{0.0f};
  float Z{0.0f};
};

class TransformMatrix {
public:
  TransformMatrix();
  TransformMatrix operator*(const TransformMatrix &other) const;
  Point3D TransformPoint(const Point3D &point) const;
  void TransformNormals(std::span<Point3D> normals) const;

private:
  friend class TransformMatrixBuilder;

  std::array<std::array<float, 4>, 4> _matr{};
};

class TransformMatrixBuilder {
public:
  static TransformMatrix CreateRotationMatrix(float x, float y, float z);
  static TransformMatrix CreateMoveMatrix(float x, float y, float z);
  static TransformMatrix CreateScaleMatrix(float x, float y, float z);
};

} // namespace s21
