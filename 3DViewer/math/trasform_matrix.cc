#include "trasform_matrix.h"

#include <cmath>

namespace s21 {

TransformMatrix::TransformMatrix() {
  for (std::size_t i = 0; i < 4; ++i) {
    _matr[i][i] = 1.0f;
  }
}

TransformMatrix TransformMatrix::operator*(const TransformMatrix &other) const {
  TransformMatrix resultMatrix;
  float sum = 0.0f;

  for (int i = 0; i < 4; i++)
    for (int j = 0; j < 4; j++) {
      for (int k = 0; k < 4; k++)
        sum += _matr[i][k] * other._matr[k][j];
      resultMatrix._matr[i][j] = sum;
      sum = 0.0f;
    }
  return resultMatrix;
}

Point3D TransformMatrix::TransformPoint(const Point3D &point) const {
  return {_matr[0][0] * point.X + _matr[0][1] * point.Y +
              _matr[0][2] * point.Z + _matr[0][3],
          _matr[1][0] * point.X + _matr[1][1] * point.Y +
              _matr[1][2] * point.Z + _matr[1][3],
          _matr[2][0] * point.X + _matr[2][1] * point.Y +
              _matr[2][2] * point.Z + _matr[2][3]};
}

void TransformMatrix::TransformNormals(std::span<Point3D> normals) const {
  if (normals.empty()) return;

  auto linear = _matr;
  for (int i = 0; i < 3; ++i) linear[i][3] = 0;
  if (linear == TransformMatrix()._matr) return;

  auto cross = [](const auto &a, const auto &b) -> std::array<double, 3> {
    const double x = a[0], y = a[1], z = a[2];
    return {y * b[2] - z * b[1], z * b[0] - x * b[2], x * b[1] - y * b[0]};
  };
  const auto row_x = cross(linear[1], linear[2]);
  const auto row_y = cross(linear[2], linear[0]);
  const auto row_z = cross(linear[0], linear[1]);
  const double determinant = linear[0][0] * row_x[0] + linear[0][1] * row_x[1] +
                             linear[0][2] * row_x[2];
  const double sign = determinant < 0 ? -1.0 : 1.0;

  for (Point3D &normal : normals) {
    auto dot = [&](const auto &row) {
      return row[0] * normal.X + row[1] * normal.Y + row[2] * normal.Z;
    };
    const double x = dot(row_x), y = dot(row_y), z = dot(row_z);
    const double length = std::sqrt(x * x + y * y + z * z);
    if (length == 0) {
      normal = {};
    } else {
      const double scale = sign / length;
      normal = {static_cast<float>(x * scale), static_cast<float>(y * scale),
                static_cast<float>(z * scale)};
    }
  }
}

TransformMatrix TransformMatrixBuilder::CreateRotationMatrix(float x, float y,
                                                             float z) {
  const float pi = 3.14159265358979323846f;
  const float radians_per_degree = pi / 180.0f;
  const float x_radians = x * radians_per_degree;
  const float y_radians = y * radians_per_degree;
  const float z_radians = z * radians_per_degree;

  const float cos_x = std::cos(x_radians);
  const float sin_x = std::sin(x_radians);
  TransformMatrix rotation_x;
  rotation_x._matr[1][1] = cos_x;
  rotation_x._matr[1][2] = -sin_x;
  rotation_x._matr[2][1] = sin_x;
  rotation_x._matr[2][2] = cos_x;

  const float cos_y = std::cos(y_radians);
  const float sin_y = std::sin(y_radians);
  TransformMatrix rotation_y;
  rotation_y._matr[0][0] = cos_y;
  rotation_y._matr[0][2] = sin_y;
  rotation_y._matr[2][0] = -sin_y;
  rotation_y._matr[2][2] = cos_y;

  const float cos_z = std::cos(z_radians);
  const float sin_z = std::sin(z_radians);
  TransformMatrix rotation_z;
  rotation_z._matr[0][0] = cos_z;
  rotation_z._matr[0][1] = -sin_z;
  rotation_z._matr[1][0] = sin_z;
  rotation_z._matr[1][1] = cos_z;

  return rotation_z * rotation_y * rotation_x;
}

TransformMatrix TransformMatrixBuilder::CreateMoveMatrix(float x, float y,
                                                         float z) {
  TransformMatrix matrix;
  matrix._matr[0][3] = x;
  matrix._matr[1][3] = y;
  matrix._matr[2][3] = z;
  return matrix;
}

TransformMatrix TransformMatrixBuilder::CreateScaleMatrix(float x, float y,
                                                          float z) {
  TransformMatrix matrix;
  matrix._matr[0][0] = x;
  matrix._matr[1][1] = y;
  matrix._matr[2][2] = z;
  return matrix;
}

} // namespace s21
