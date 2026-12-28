#include "file_reader.h"

#include <array>
#include <cctype>
#include <cmath>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "../normalization.h"

namespace s21 {
namespace {

using Index = std::size_t;
using IndexList = std::vector<Index>;
constexpr Index kNoNormal = std::numeric_limits<Index>::max();

std::vector<std::string> SplitBySlash(const std::string &token) {
  std::vector<std::string> parts;
  std::size_t start = 0;
  while (true) {
    const std::size_t slash = token.find('/', start);
    if (slash == std::string::npos) {
      parts.push_back(token.substr(start));
      break;
    }
    parts.push_back(token.substr(start, slash - start));
    start = slash + 1;
  }
  return parts;
}

Index ParseIndex(const std::string &text, long long count,
                 const std::string &error) {
  if (text.empty()) {
    throw std::runtime_error(error);
  }

  std::size_t processed = 0;
  long long value = 0;
  try {
    value = std::stoll(text, &processed);
  } catch (const std::exception &) {
    throw std::runtime_error(error);
  }

  if (processed != text.size() || value == 0 || value > count ||
      value < -count) {
    throw std::runtime_error(error);
  }

  return static_cast<Index>(value > 0 ? value - 1 : count + value);
}

void ParseVertex(std::istringstream &stream, std::size_t line_number,
                 Figure &figure) {
  float x, y, z;
  if ((stream >> x >> y >> z) && std::isfinite(x) && std::isfinite(y) &&
      std::isfinite(z) &&
      (stream.eof() || std::isspace(stream.peek()) || stream.peek() == '#')) {
    figure.GetVertices().emplace_back(x, y, z);
  } else {
    throw std::runtime_error("Invalid vertex at line " +
                             std::to_string(line_number));
  }
}

void ParseNormal(std::istringstream &stream, Figure &figure) {
  float x, y, z;
  if (stream >> x >> y >> z) {
    figure.GetNormals().push_back({x, y, z});
  }
}

void BuildEdges(Figure &figure, const IndexList &v_idx) {
  auto &edges = figure.GetEdges();
  for (std::size_t i = 0; i < v_idx.size(); ++i) {
    edges.emplace_back(v_idx[i], v_idx[(i + 1) % v_idx.size()]);
  }
}

void BuildTriangles(Figure &figure, const IndexList &v_idx,
                    const IndexList &vn_idx) {
  auto &tri = figure.GetTriangle();
  for (std::size_t i = 1; i + 1 < v_idx.size(); ++i) {
    tri.emplace_back(v_idx[0], v_idx[i], v_idx[i + 1], vn_idx[0], vn_idx[i],
                     vn_idx[i + 1]);
  }
}

using AreaVector = std::array<double, 3>;

AreaVector TriangleAreaVector(Point3D a, Point3D b, Point3D c) {
  const double ux = double{b.X} - a.X, uy = double{b.Y} - a.Y,
               uz = double{b.Z} - a.Z;
  const double vx = double{c.X} - a.X, vy = double{c.Y} - a.Y,
               vz = double{c.Z} - a.Z;
  return {uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx};
}

void FillMissingNormals(Figure &figure) {
  const auto &vertices = figure.GetVertices();
  auto &triangles = figure.GetTriangle();
  auto &normals = figure.GetNormals();
  IndexList slot_by_vertex;
  Index slot_count = 0;

  auto normal_index = [&](Index vertex, Index normal) {
    if (normal != kNoNormal) return normal;
    auto &slot = slot_by_vertex[vertex];
    if (slot == kNoNormal) slot = slot_count++;
    return normals.size() + slot;
  };

  for (auto &tri : triangles) {
    if (tri.GetNA() != kNoNormal && tri.GetNB() != kNoNormal &&
        tri.GetNC() != kNoNormal) {
      continue;
    }
    if (slot_by_vertex.empty()) {
      slot_by_vertex.resize(vertices.size(), kNoNormal);
    }
    const auto a = tri.GetVA(), b = tri.GetVB(), c = tri.GetVC();
    const Index na = normal_index(a, tri.GetNA());
    const Index nb = normal_index(b, tri.GetNB());
    const Index nc = normal_index(c, tri.GetNC());
    tri = Triangle(a, b, c, na, nb, nc);
  }

  if (slot_count == 0) return;
  std::vector<AreaVector> sums(slot_count, AreaVector{});
  for (const auto &tri : triangles) {
    const auto a = tri.GetVA(), b = tri.GetVB(), c = tri.GetVC();
    if (slot_by_vertex[a] == kNoNormal && slot_by_vertex[b] == kNoNormal &&
        slot_by_vertex[c] == kNoNormal) {
      continue;
    }
    const auto area = TriangleAreaVector(vertices[a].GetPosition(),
                                         vertices[b].GetPosition(),
                                         vertices[c].GetPosition());
    for (Index vertex : {a, b, c}) {
      const Index slot = slot_by_vertex[vertex];
      if (slot == kNoNormal) continue;
      for (Index axis = 0; axis < 3; ++axis) sums[slot][axis] += area[axis];
    }
  }

  normals.reserve(normals.size() + slot_count);
  for (const auto &[x, y, z] : sums) {
    const double length = std::sqrt(x * x + y * y + z * z);
    if (length == 0) {
      normals.push_back({});
    } else {
      normals.push_back({static_cast<float>(x / length),
                         static_cast<float>(y / length),
                         static_cast<float>(z / length)});
    }
  }
}

void ParseFace(std::istringstream &stream, std::size_t line_number,
               Figure &figure) {
  const std::string error =
      "Invalid face at line " + std::to_string(line_number);

  const long long v_count = static_cast<long long>(figure.GetVertices().size());
  const long long vn_count = static_cast<long long>(figure.GetNormals().size());

  IndexList v_idx;
  IndexList vn_idx;

  std::string token;
  while (stream >> token) {
    if (token.front() == '#')
      break;

    const auto parts = SplitBySlash(token);
    v_idx.push_back(ParseIndex(parts[0], v_count, error));

    if (parts.size() >= 3 && !parts[2].empty()) {
      vn_idx.push_back(ParseIndex(parts[2], vn_count, error));
    } else {
      vn_idx.push_back(kNoNormal);
    }
  }

  if (v_idx.size() < 3) {
    throw std::runtime_error(error);
  }

  BuildEdges(figure, v_idx);
  BuildTriangles(figure, v_idx, vn_idx);
}

} // namespace

Scene FileReader::ReadScene(const std::string &path) {
  std::ifstream file(path);
  if (!file.is_open()) {
    throw std::runtime_error("Cannot open file: " + path);
  }

  Figure figure;
  std::size_t line_number = 0;
  std::string line;

  while (std::getline(file, line)) {
    ++line_number;
    std::istringstream stream(line);
    std::string type;
    stream >> type;

    if (type == "v") {
      ParseVertex(stream, line_number, figure);
    } else if (type == "vn") {
      ParseNormal(stream, figure);
    } else if (type == "f") {
      ParseFace(stream, line_number, figure);
    }
  }

  if (file.bad() || (file.fail() && !file.eof())) {
    throw std::runtime_error("Error reading file: " + path);
  }

  FillMissingNormals(figure);
  Normalize(figure);

  Scene scene;
  scene.GetFigures().push_back(std::move(figure));
  return scene;
}

} // namespace s21