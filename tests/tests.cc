#include <gtest/gtest.h>
#include <unistd.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "facade/facade.h"
#include "geometry/scene.h"
#include "io/file_reader.h"
#include "normalization.h"

namespace {

using s21::Edge;
using s21::Figure;
using s21::Point3D;
using s21::Scene;
using s21::TransformMatrix;
using s21::TransformMatrixBuilder;
using s21::Vertex;

void ExpectPoint(Point3D actual, Point3D expected, float tolerance = 1e-5f) {
  EXPECT_NEAR(actual.X, expected.X, tolerance);
  EXPECT_NEAR(actual.Y, expected.Y, tolerance);
  EXPECT_NEAR(actual.Z, expected.Z, tolerance);
}

Figure MakeFigure() {
  Figure figure;
  figure.GetVertices() = {Vertex(1, 2, 3), Vertex(4, 5, 6), Vertex(7, 8, 9)};
  figure.GetEdges() = {Edge(0, 1), Edge(1, 2), Edge(2, 0)};
  return figure;
}

Scene MakeScene() {
  Scene scene;
  scene.GetFigures().push_back(MakeFigure());
  return scene;
}

TEST(TransformMatrix, IdentityPreservesPoints) {
  TransformMatrix identity;
  for (const Point3D point :
       {Point3D{}, Point3D{1, -2, 3}, Point3D{-100, 0.125f, -7}}) {
    ExpectPoint(identity.TransformPoint(point), point);
    ExpectPoint((identity * identity).TransformPoint(point), point);
  }
}

TEST(TransformMatrix, MovesPointAlongEachAxis) {
  const auto move = TransformMatrixBuilder::CreateMoveMatrix(10, -1, 4);
  ExpectPoint(move.TransformPoint({1, 2, 3}), {11, 1, 7});
  ExpectPoint(move.TransformPoint({}), {10, -1, 4});
}

TEST(TransformMatrix, ScalesPointAlongEachAxis) {
  const auto scale = TransformMatrixBuilder::CreateScaleMatrix(2, 0.5f, -1);
  ExpectPoint(scale.TransformPoint({1, 2, 3}), {2, 1, -3});
  ExpectPoint(scale.TransformPoint({}), {});
  ExpectPoint(TransformMatrixBuilder::CreateScaleMatrix(0, 0, 0).TransformPoint(
                  {1, 2, 3}),
              {});
}

TEST(TransformMatrix, TranslationPreservesNormals) {
  std::vector<Point3D> normals{{1, -2, 3}, {}};
  TransformMatrixBuilder::CreateMoveMatrix(4, -7, 2).TransformNormals(normals);
  ExpectPoint(normals[0], {1, -2, 3});
  ExpectPoint(normals[1], {});
}

TEST(TransformMatrix, TransformsNormalsWithRotationAndNonUniformScale) {
  const auto scale = TransformMatrixBuilder::CreateScaleMatrix(-2, 1, 4);
  const auto rotate = TransformMatrixBuilder::CreateRotationMatrix(0, 0, 90);
  const auto move = TransformMatrixBuilder::CreateMoveMatrix(5, 6, 7);
  std::vector<Point3D> normals{{1, 1, 0}, {}};
  (move * rotate * scale).TransformNormals(normals);
  const float unit = 1.0f / std::sqrt(5.0f);
  ExpectPoint(normals[0], {-2 * unit, -unit, 0});
  ExpectPoint(normals[1], {});
}

TEST(TransformMatrix, CollapsedAxisPreservesOnlySurvivingSurfaceNormals) {
  std::vector<Point3D> normals{{0, 0, 1}, {1, 0, 0}};
  TransformMatrixBuilder::CreateScaleMatrix(2, 3, 0).TransformNormals(normals);
  ExpectPoint(normals[0], {0, 0, 1});
  ExpectPoint(normals[1], {});
}

struct RotationCase {
  Point3D angles;
  Point3D expected;
};

class RotationTest : public ::testing::TestWithParam<RotationCase> {};

TEST_P(RotationTest, RotatesInDegreesWithRightHandedAxes) {
  const auto [angles, expected] = GetParam();
  const auto rotation = TransformMatrixBuilder::CreateRotationMatrix(
      angles.X, angles.Y, angles.Z);
  ExpectPoint(rotation.TransformPoint({1, 2, 3}), expected);
  ExpectPoint(rotation.TransformPoint({}), {});
}

INSTANTIATE_TEST_SUITE_P(
    Axes, RotationTest,
    ::testing::Values(RotationCase{{0, 0, 0}, {1, 2, 3}},
                      RotationCase{{90, 0, 0}, {1, -3, 2}},
                      RotationCase{{0, 90, 0}, {3, 2, -1}},
                      RotationCase{{0, 0, 90}, {-2, 1, 3}},
                      RotationCase{{-90, 0, 0}, {1, 3, -2}},
                      RotationCase{{0, -90, 0}, {-3, 2, 1}},
                      RotationCase{{0, 0, -90}, {2, -1, 3}},
                      RotationCase{{180, 0, 0}, {1, -2, -3}},
                      RotationCase{{0, 180, 0}, {-1, 2, -3}},
                      RotationCase{{0, 0, 180}, {-1, -2, 3}},
                      RotationCase{{360, 360, 360}, {1, 2, 3}},
                      RotationCase{{90, 90, 90}, {3, 2, -1}}));

TEST(TransformMatrix, ArbitraryRotationPreservesLengthAndHasInverse) {
  const Point3D point{2, -3, 5};
  const auto rotation =
      TransformMatrixBuilder::CreateRotationMatrix(13, -47, 29);
  const auto rotated = rotation.TransformPoint(point);
  EXPECT_NEAR(rotated.X * rotated.X + rotated.Y * rotated.Y +
                  rotated.Z * rotated.Z,
              38, 1e-4);
  const auto inverse = TransformMatrixBuilder::CreateRotationMatrix(-13, 0, 0) *
                       TransformMatrixBuilder::CreateRotationMatrix(0, 47, 0) *
                       TransformMatrixBuilder::CreateRotationMatrix(0, 0, -29);
  ExpectPoint((inverse * rotation).TransformPoint(point), point);
}

TEST(TransformMatrix, AppliesRightOperandFirstWithoutChangingOperands) {
  const auto move = TransformMatrixBuilder::CreateMoveMatrix(10, -1, 4);
  const auto scale = TransformMatrixBuilder::CreateScaleMatrix(2, 3, 4);
  ExpectPoint((scale * move).TransformPoint({1, 2, 3}), {22, 3, 28});
  ExpectPoint((move * scale).TransformPoint({1, 2, 3}), {12, 5, 16});
  ExpectPoint(move.TransformPoint({1, 2, 3}), {11, 1, 7});
  ExpectPoint(scale.TransformPoint({1, 2, 3}), {2, 6, 12});
  ExpectPoint((move * TransformMatrix()).TransformPoint({1, 2, 3}), {11, 1, 7});
  ExpectPoint((TransformMatrix() * move).TransformPoint({1, 2, 3}), {11, 1, 7});
}

TEST(TransformMatrix, CompositeMatchesSequentialApplication) {
  const auto move = TransformMatrixBuilder::CreateMoveMatrix(3, -2, 1);
  const auto rotate = TransformMatrixBuilder::CreateRotationMatrix(17, 29, -41);
  const auto scale = TransformMatrixBuilder::CreateScaleMatrix(2, -3, 0.5f);
  const Point3D point{-1, 4, 2};
  const auto expected =
      move.TransformPoint(rotate.TransformPoint(scale.TransformPoint(point)));
  ExpectPoint(((move * rotate) * scale).TransformPoint(point), expected);
  ExpectPoint((move * (rotate * scale)).TransformPoint(point), expected);
}

TEST(Geometry, VertexDefaultsToOriginAndTransformsThroughBaseInterface) {
  Vertex vertex;
  ExpectPoint(vertex.GetPosition(), {});
  s21::SceneObject &object = vertex;
  object.Transform(TransformMatrixBuilder::CreateMoveMatrix(1, -2, 3));
  ExpectPoint(vertex.GetPosition(), {1, -2, 3});
}

TEST(Geometry, FigureTransformsSharedVerticesOnlyOnce) {
  auto figure = MakeFigure();
  figure.Transform(TransformMatrixBuilder::CreateMoveMatrix(10, 0, -1));
  const Figure &view = figure;
  ASSERT_EQ(view.GetVertices().size(), 3u);
  ASSERT_EQ(view.GetEdges().size(), 3u);
  ExpectPoint(view.GetVertices()[0].GetPosition(), {11, 2, 2});
  ExpectPoint(view.GetVertices()[1].GetPosition(), {14, 5, 5});
  EXPECT_EQ(view.GetEdges()[0].GetBegin(), 0u);
  EXPECT_EQ(view.GetEdges()[0].GetEnd(), 1u);
  EXPECT_EQ(view.GetEdges()[2].GetEnd(), 0u);
}

TEST(Geometry, EdgeIndicesSurviveVertexVectorReallocation) {
  auto figure = MakeFigure();
  const auto old_capacity = figure.GetVertices().capacity();
  figure.GetVertices().reserve(old_capacity + 100);
  for (int i = 0; i < 100; ++i) {
    figure.GetVertices().emplace_back(i, -i, 0);
  }
  figure.Transform(TransformMatrixBuilder::CreateMoveMatrix(1, 0, 0));
  const auto &edge = figure.GetEdges()[0];
  ExpectPoint(figure.GetVertices()[edge.GetBegin()].GetPosition(), {2, 2, 3});
  ExpectPoint(figure.GetVertices()[edge.GetEnd()].GetPosition(), {5, 5, 6});
}

TEST(Geometry, CopiedAndMovedFiguresHaveIndependentVerticesAndValidEdges) {
  auto original = MakeFigure();
  auto copy = original;
  copy.Transform(TransformMatrixBuilder::CreateMoveMatrix(10, 0, 0));
  Figure moved = std::move(copy);
  Figure assigned;
  assigned = moved;
  moved = Figure();
  const auto &edge = assigned.GetEdges()[0];
  ExpectPoint(assigned.GetVertices()[edge.GetBegin()].GetPosition(),
              {11, 2, 3});
  ExpectPoint(original.GetVertices()[edge.GetBegin()].GetPosition(), {1, 2, 3});
}

TEST(Geometry, SceneTransformsAllFiguresAndHandlesEmptyScene) {
  Scene scene;
  scene.TransformFigures(TransformMatrix());
  EXPECT_TRUE(scene.GetFigures().empty());
  scene.GetFigures().push_back(MakeFigure());
  scene.GetFigures().push_back(MakeFigure());
  scene.TransformFigures(TransformMatrixBuilder::CreateScaleMatrix(2, 3, -1));
  const Scene &view = scene;
  ASSERT_EQ(view.GetFigures().size(), 2u);
  for (const auto &figure : view.GetFigures()) {
    ExpectPoint(figure.GetVertices()[0].GetPosition(), {2, 6, -3});
    EXPECT_EQ(figure.GetEdges()[2].GetBegin(), 2u);
  }
}

TEST(Normalization, HandlesEmptyFigure) {
  Figure figure;
  s21::Normalize(figure);
  EXPECT_TRUE(figure.GetVertices().empty());
  EXPECT_TRUE(figure.GetEdges().empty());
}

TEST(Normalization, CentersBoundsAndPreservesAspectRatioAndTopology) {
  Figure figure;
  figure.GetVertices() = {Vertex(10, 20, 30), Vertex(20, 24, 32),
                          Vertex(12, 21, 31)};
  figure.GetEdges() = {Edge(0, 1), Edge(1, 2), Edge(2, 0)};
  s21::Normalize(figure);
  ExpectPoint(figure.GetVertices()[0].GetPosition(), {-1, -0.4f, -0.2f});
  ExpectPoint(figure.GetVertices()[1].GetPosition(), {1, 0.4f, 0.2f});
  ExpectPoint(figure.GetVertices()[2].GetPosition(), {-0.6f, -0.2f, 0});
  EXPECT_EQ(figure.GetEdges()[0].GetBegin(), 0u);
  EXPECT_EQ(figure.GetEdges()[0].GetEnd(), 1u);
  s21::Normalize(figure);
  ExpectPoint(figure.GetVertices()[2].GetPosition(), {-0.6f, -0.2f, 0});
}

TEST(Normalization, HandlesCoincidentVertices) {
  Figure figure;
  figure.GetVertices() = {Vertex(10, -20, 30), Vertex(10, -20, 30)};
  figure.GetEdges().emplace_back(0, 1);
  s21::Normalize(figure);
  for (const auto &vertex : figure.GetVertices()) {
    ExpectPoint(vertex.GetPosition(), {});
  }
}

TEST(Normalization, ChoosesLongestAxisAndHandlesFlatModels) {
  for (const Point3D extent :
       {Point3D{4, 2, 0}, Point3D{0, 4, 2}, Point3D{2, 0, 4}}) {
    Figure figure;
    figure.GetVertices() = {Vertex(), Vertex(extent.X, extent.Y, extent.Z)};
    s21::Normalize(figure);
    ExpectPoint(figure.GetVertices()[0].GetPosition(),
                {-extent.X / 4, -extent.Y / 4, -extent.Z / 4});
    ExpectPoint(figure.GetVertices()[1].GetPosition(),
                {extent.X / 4, extent.Y / 4, extent.Z / 4});
  }
}

TEST(Normalization, AvoidsOverflowAndUnderflowForFiniteFloatExtremes) {
  for (const float extent :
       {std::numeric_limits<float>::max(), std::numeric_limits<float>::min(),
        std::numeric_limits<float>::denorm_min()}) {
    Figure figure;
    figure.GetVertices() = {Vertex(-extent, 0, 0), Vertex(extent, 0, 0)};
    s21::Normalize(figure);
    ExpectPoint(figure.GetVertices()[0].GetPosition(), {-1, 0, 0});
    ExpectPoint(figure.GetVertices()[1].GetPosition(), {1, 0, 0});
  }
}

class FileReaderTest : public ::testing::Test {
protected:
  void SetUp() override {
    std::string pattern =
        (std::filesystem::temp_directory_path() / "s21_obj_test_XXXXXX")
            .string();
    const int descriptor = mkstemp(pattern.data());
    ASSERT_NE(descriptor, -1);
    close(descriptor);
    path_ = pattern;
  }

  void TearDown() override {
    if (!path_.empty()) {
      std::remove(path_.c_str());
    }
  }

  Scene ReadText(const std::string &text) {
    {
      std::ofstream file(path_);
      file << text;
    }
    return reader_.ReadScene(path_);
  }

  Scene ReadFace(const std::string &face) {
    return ReadText("v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\n" + face + '\n');
  }

  std::string path_;
  s21::FileReader reader_;
};

TEST_F(FileReaderTest, RotatesSharedObjNormalWithFigure) {
  auto scene = ReadText("v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nvn 0 0 1\n"
                        "f 1//1 2//1 3//1 4//1\n");
  scene.TransformFigures(TransformMatrixBuilder::CreateRotationMatrix(0, 90, 0));
  const auto &figure = scene.GetFigures().at(0);
  ASSERT_EQ(figure.GetNormals().size(), 1u);
  ASSERT_EQ(figure.GetTriangle().size(), 2u);
  ExpectPoint(figure.GetNormals()[0], {1, 0, 0});
  ExpectPoint(figure.GetVertices()[0].GetPosition(), {0, -1, 1});
}

TEST_F(FileReaderTest, GeneratesSmoothNormalsAcrossSharedEdge) {
  auto scene = ReadText("v 0 0 0\nv 1 0 0\nv 0 2 0\nv 0 0 1\n"
                        "f 1 2 3\nf 2 1 4\n");
  const auto &figure = scene.GetFigures().at(0);
  const auto &normals = figure.GetNormals();
  const auto &triangles = figure.GetTriangle();
  ASSERT_EQ(triangles.size(), 2u);
  ASSERT_EQ(normals.size(), 4u);
  const auto &first = triangles[0];
  const auto &second = triangles[1];
  EXPECT_EQ(first.GetNA(), second.GetNB());
  EXPECT_EQ(first.GetNB(), second.GetNA());
  const float unit = 1.0f / std::sqrt(5.0f);
  ExpectPoint(normals.at(first.GetNA()), {0, unit, 2 * unit});
  ExpectPoint(normals.at(first.GetNB()), {0, unit, 2 * unit});
  ExpectPoint(normals.at(first.GetNC()), {0, 0, 1});
  ExpectPoint(normals.at(second.GetNC()), {0, 1, 0});
}

TEST_F(FileReaderTest, PreservesExplicitNormalsWhenFillingMissingCorners) {
  auto scene = ReadText("v 0 0 0\nv 1 0 0\nv 0 1 0\nv 0 0 1\nvn -2 0 0\n"
                        "f 1//1 2//1 3//1\nf 2 1//1 4\n");
  const auto &figure = scene.GetFigures().at(0);
  const auto &normals = figure.GetNormals();
  const auto &first = figure.GetTriangle().at(0);
  const auto &second = figure.GetTriangle().at(1);
  ASSERT_EQ(normals.size(), 3u);
  ExpectPoint(normals[0], {-2, 0, 0});
  EXPECT_EQ(first.GetNA(), 0u);
  EXPECT_EQ(first.GetNB(), 0u);
  EXPECT_EQ(first.GetNC(), 0u);
  EXPECT_EQ(second.GetNB(), 0u);
  const float unit = 1.0f / std::sqrt(2.0f);
  ExpectPoint(normals.at(second.GetNA()), {0, unit, unit});
  ExpectPoint(normals.at(second.GetNC()), {0, 1, 0});
}

TEST_F(FileReaderTest, DegenerateFaceProducesFiniteZeroNormal) {
  auto scene = ReadText("v 0 0 0\nv 1 0 0\nv 2 0 0\nf 1 2 3\n");
  const auto &figure = scene.GetFigures().at(0);
  const auto &tri = figure.GetTriangle().at(0);
  for (auto index : {tri.GetNA(), tri.GetNB(), tri.GetNC()}) {
    ExpectPoint(figure.GetNormals().at(index), {});
  }
}

TEST_F(FileReaderTest, ClosesPolygonForAllSupportedIndexForms) {
  for (const std::string face :
       {"f 1 2 3 4", "f 1/1 2/1 3/1 4/1", "f 1//1 2//1 3//1 4//1",
        "f 1/1/1 2/1/1 3/1/1 4/1/1", "f -4 -3 -2 -1 # square"}) {
    SCOPED_TRACE(face);
    auto scene = ReadFace("vt 0 0\nvn 0 0 1\n" + face);
    ASSERT_EQ(scene.GetFigures().size(), 1u);
    auto &figure = scene.GetFigures()[0];
    const auto &edges = figure.GetEdges();
    ASSERT_EQ(edges.size(), 4u);
    for (std::size_t i = 0; i < edges.size(); ++i) {
      EXPECT_EQ(edges[i].GetBegin(), i);
      EXPECT_EQ(edges[i].GetEnd(), (i + 1) % 4);
    }
    ExpectPoint(figure.GetVertices()[0].GetPosition(), {-1, -1, 0});
    ExpectPoint(figure.GetVertices()[2].GetPosition(), {1, 1, 0});
  }
}

TEST_F(FileReaderTest, RejectsReferenceToMissingNormal) {
  EXPECT_THROW(ReadFace("f 1//1 2//1 3//1"), std::runtime_error);
  EXPECT_THROW(ReadFace("vn 0 0 1\nf 1//1 2//2 3//1"), std::runtime_error);
}

TEST_F(FileReaderTest, RejectsInvalidFacesWithLineNumber) {
  for (const std::string face :
       {"f 0 2 3", "f 1 2 5", "f -5 2 3", "f 1 2", "f", "f 1abc 2 3",
        "f /2 2 3", "f 999999999999999999999999 2 3",
        "f -9223372036854775808 2 3", "f 9223372036854775807 2 3",
        "f 1 2 # missing third vertex"}) {
    SCOPED_TRACE(face);
    try {
      ReadFace(face);
      FAIL() << "Invalid face was accepted";
    } catch (const std::runtime_error &error) {
      EXPECT_NE(std::string(error.what()).find("line 5"), std::string::npos);
    }
  }
}

TEST_F(FileReaderTest, RejectsFacesWithoutVertices) {
  EXPECT_THROW(ReadText("f 1 2 3\n"), std::runtime_error);
}

TEST_F(FileReaderTest, RejectsInvalidVerticesWithLineNumber) {
  for (const std::string vertex :
       {"v", "v 1 2", "v 1 a 3", "v 1 2 text", "v 1 2 3abc", "v nan 0 0",
        "v 0 inf 0", "v 0 0 -inf", "v 1e100 0 0"}) {
    SCOPED_TRACE(vertex);
    try {
      ReadText("# header\n" + vertex + '\n');
      FAIL() << "Invalid vertex was accepted";
    } catch (const std::runtime_error &error) {
      EXPECT_NE(std::string(error.what()).find("line 2"), std::string::npos);
    }
  }
}

TEST_F(FileReaderTest, ReadsWhitespaceCommentsAndLastLineWithoutNewline) {
  auto scene =
      ReadText("\r\n# header\r\n  v\t0 0 0 # origin\r\n\tv 2 0 0\r\n"
               "v 0 2 0\r\nvt 0.5 0.5\r\nvn 0 0 1\r\n"
               "o Triangle\r\ng Group\r\ns off\r\nf\t1 2 3 # triangle");
  auto &figure = scene.GetFigures()[0];
  EXPECT_EQ(figure.GetVertices().size(), 3u);
  EXPECT_EQ(figure.GetEdges().size(), 3u);
  ExpectPoint(figure.GetVertices()[0].GetPosition(), {-1, -1, 0});
}

TEST_F(FileReaderTest, ReadsCommentImmediatelyAfterLastCoordinate) {
  auto scene = ReadText("v 0 0 0# origin\nv 2 0 0# x\nv 0 2 0# y\nf 1 2 3");
  const auto &figure = scene.GetFigures()[0];
  ASSERT_EQ(figure.GetVertices().size(), 3u);
  EXPECT_EQ(figure.GetEdges().size(), 3u);
  ExpectPoint(figure.GetVertices()[0].GetPosition(), {-1, -1, 0});
  ExpectPoint(figure.GetVertices()[1].GetPosition(), {1, -1, 0});
  ExpectPoint(figure.GetVertices()[2].GetPosition(), {-1, 1, 0});
}

TEST_F(FileReaderTest, HandlesEmptyAndVertexOnlyFiles) {
  auto empty = ReadText("");
  ASSERT_EQ(empty.GetFigures().size(), 1u);
  EXPECT_TRUE(empty.GetFigures()[0].GetVertices().empty());
  EXPECT_TRUE(empty.GetFigures()[0].GetEdges().empty());
  auto point = ReadText("v -10 20 30");
  ASSERT_EQ(point.GetFigures()[0].GetVertices().size(), 1u);
  ExpectPoint(point.GetFigures()[0].GetVertices()[0].GetPosition(), {});
  EXPECT_TRUE(point.GetFigures()[0].GetEdges().empty());
}

TEST_F(FileReaderTest, ReadsSeveralFacesAndResetsBetweenLoads) {
  auto first = ReadFace("f 1 2 3\nf 1 3 4");
  EXPECT_EQ(first.GetFigures()[0].GetEdges().size(), 6u);
  auto second = ReadText("v 5 5 5\n");
  EXPECT_EQ(second.GetFigures()[0].GetVertices().size(), 1u);
  EXPECT_TRUE(second.GetFigures()[0].GetEdges().empty());
  EXPECT_EQ(first.GetFigures()[0].GetEdges().size(), 6u);
}

TEST_F(FileReaderTest, NegativeIndicesUseVertexCountAtFaceDefinition) {
  auto scene = ReadText("v 0 0 0\nv 1 0 0\nv 0 1 0\nf -3 -2 -1\n"
                        "v 2 2 0\nf -1 -2 -3\n");
  auto &edges = scene.GetFigures()[0].GetEdges();
  ASSERT_EQ(edges.size(), 6u);
  EXPECT_EQ(edges[0].GetBegin(), 0u);
  EXPECT_EQ(edges[2].GetEnd(), 0u);
  EXPECT_EQ(edges[3].GetBegin(), 3u);
  EXPECT_EQ(edges[3].GetEnd(), 2u);
  EXPECT_EQ(edges[5].GetEnd(), 3u);
}

TEST_F(FileReaderTest, ReportsMissingFileAndReadFailure) {
  std::remove(path_.c_str());
  try {
    reader_.ReadScene(path_);
    FAIL() << "Missing file was accepted";
  } catch (const std::runtime_error &error) {
    EXPECT_NE(std::string(error.what()).find(path_), std::string::npos);
  }
  EXPECT_THROW(
      reader_.ReadScene(std::filesystem::temp_directory_path().string()),
      std::runtime_error);
}

class LargeModelTest : public FileReaderTest,
                       public ::testing::WithParamInterface<std::size_t> {};

TEST_P(LargeModelTest, LoadsAndTransformsIndexedMesh) {
  const auto count = GetParam();
  {
    std::ofstream file(path_);
    for (std::size_t i = 0; i < count; ++i) {
      file << "v " << i << " 0 0\n";
    }
    for (std::size_t i = 2; i < count; ++i) {
      file << "f 1 " << i << ' ' << i + 1 << '\n';
    }
  }
  auto scene = reader_.ReadScene(path_);
  auto &figure = scene.GetFigures()[0];
  ASSERT_EQ(figure.GetVertices().size(), count);
  ASSERT_EQ(figure.GetEdges().size(), 3 * (count - 2));
  scene.TransformFigures(TransformMatrixBuilder::CreateMoveMatrix(2, 0, 0));
  ExpectPoint(figure.GetVertices()[0].GetPosition(), {1, 0, 0});
  ExpectPoint(figure.GetVertices().back().GetPosition(), {3, 0, 0});
  const auto &closing_edge = figure.GetEdges().back();
  EXPECT_EQ(closing_edge.GetBegin(), count - 1);
  EXPECT_EQ(closing_edge.GetEnd(), 0u);
}

INSTANTIATE_TEST_SUITE_P(RequiredSizes, LargeModelTest,
                         ::testing::Values(100u, 1000u, 10000u, 100000u,
                                           1000000u));

class StubReader : public s21::BaseFileReader {
public:
  Scene scene = MakeScene();
  bool fail = false;
  std::string path;

  Scene ReadScene(const std::string &filename) override {
    path = filename;
    if (fail) {
      throw std::runtime_error("reader failed");
    }
    return scene;
  }
};

class RecordingDrawer : public s21::SceneDrawerBase {
public:
  int draws = 0;
  Scene last_scene;

  void DrawScene(const Scene &scene) override {
    ++draws;
    last_scene = scene;
  }
};

TEST(FacadeResult, StoresSuccessAndFailureMessages) {
  auto success = s21::FacadeOperationResult::Success();
  EXPECT_TRUE(success.IsSuccess());
  EXPECT_TRUE(success.GetErrorMessage().empty());
  auto failure = s21::FacadeOperationResult::Failure("error");
  EXPECT_FALSE(failure.IsSuccess());
  EXPECT_EQ(failure.GetErrorMessage(), "error");
}

TEST(Facade, ReportsMissingSceneAndMissingReader) {
  s21::Facade facade(nullptr, nullptr);
  EXPECT_FALSE(facade.HasScene());
  EXPECT_EQ(facade.GetVertexCount(), 0u);
  EXPECT_EQ(facade.GetEdgesCount(), 0u);
  EXPECT_FALSE(facade.LoadScene("model.obj").IsSuccess());
  EXPECT_FALSE(facade.DrawScene().IsSuccess());
  EXPECT_FALSE(facade.MoveScene(1, 2, 3).IsSuccess());
  EXPECT_FALSE(facade.RotateScene(1, 2, 3).IsSuccess());
  EXPECT_FALSE(facade.ScaleScene(1, 2, 3).IsSuccess());
  EXPECT_TRUE(facade.GetScene().GetFigures().empty());
}

TEST(Facade, LoadsReplacesCountsAndTransformsSceneWhileNotifyingDrawer) {
  auto reader = std::make_unique<StubReader>();
  auto *source = reader.get();
  auto drawer = std::make_unique<RecordingDrawer>();
  auto *recorder = drawer.get();
  s21::Facade facade(std::move(reader), std::move(drawer));
  EXPECT_TRUE(facade.LoadScene("model.obj").IsSuccess());
  EXPECT_TRUE(facade.HasScene());
  EXPECT_EQ(source->path, "model.obj");
  EXPECT_EQ(facade.GetVertexCount(), 3u);
  EXPECT_EQ(facade.GetEdgesCount(), 3u);
  EXPECT_EQ(recorder->draws, 1);
  EXPECT_TRUE(facade.MoveScene(1, 0, 0).IsSuccess());
  EXPECT_TRUE(facade.RotateScene(0, 0, 90).IsSuccess());
  EXPECT_TRUE(facade.ScaleScene(2, 3, 4).IsSuccess());
  ExpectPoint(facade.GetScene().GetFigures()[0].GetVertices()[0].GetPosition(),
              {-4, 6, 12});
  EXPECT_TRUE(facade.DrawScene().IsSuccess());
  EXPECT_EQ(recorder->draws, 5);
  const auto &drawn = recorder->last_scene.GetFigures()[0];
  ExpectPoint(drawn.GetVertices()[drawn.GetEdges()[0].GetBegin()].GetPosition(),
              {-4, 6, 12});
  source->scene.GetFigures().push_back(MakeFigure());
  EXPECT_TRUE(facade.LoadScene("replacement.obj").IsSuccess());
  EXPECT_EQ(facade.GetVertexCount(), 6u);
  EXPECT_EQ(facade.GetEdgesCount(), 6u);
}

TEST(Facade, FailedLoadPreservesPreviousSceneAndDoesNotNotifyDrawer) {
  auto reader = std::make_unique<StubReader>();
  auto *source = reader.get();
  auto drawer = std::make_unique<RecordingDrawer>();
  auto *recorder = drawer.get();
  s21::Facade facade(std::move(reader), std::move(drawer));
  source->fail = true;
  EXPECT_FALSE(facade.LoadScene("bad.obj").IsSuccess());
  EXPECT_FALSE(facade.HasScene());
  EXPECT_EQ(recorder->draws, 0);
  source->fail = false;
  ASSERT_TRUE(facade.LoadScene("good.obj").IsSuccess());
  source->fail = true;
  auto failure = facade.LoadScene("bad.obj");
  EXPECT_FALSE(failure.IsSuccess());
  EXPECT_EQ(failure.GetErrorMessage(), "reader failed");
  EXPECT_TRUE(facade.HasScene());
  EXPECT_EQ(facade.GetVertexCount(), 3u);
  EXPECT_EQ(recorder->draws, 1);
  ExpectPoint(facade.GetScene().GetFigures()[0].GetVertices()[0].GetPosition(),
              {1, 2, 3});
}

TEST(Facade, AttachesReplacesAndDetachesDrawer) {
  s21::Facade facade(std::make_unique<StubReader>(), nullptr);
  auto first = std::make_unique<RecordingDrawer>();
  auto *recorder = first.get();
  facade.SetSceneDrawer(std::move(first));
  EXPECT_EQ(recorder->draws, 0);
  ASSERT_TRUE(facade.LoadScene("model.obj").IsSuccess());
  EXPECT_EQ(recorder->draws, 1);
  auto second = std::make_unique<RecordingDrawer>();
  auto *replacement = second.get();
  facade.SetSceneDrawer(std::move(second));
  EXPECT_EQ(replacement->draws, 1);
  facade.SetSceneDrawer(nullptr);
  EXPECT_TRUE(facade.DrawScene().IsSuccess());
  EXPECT_TRUE(facade.MoveScene(1, 0, 0).IsSuccess());
}

TEST_F(FileReaderTest, FacadeLoadsAndTransformsActualObjData) {
  ReadFace("f 1 2 3 4");
  s21::Facade facade(std::make_unique<s21::FileReader>(), nullptr);
  ASSERT_TRUE(facade.LoadScene(path_).IsSuccess());
  EXPECT_EQ(facade.GetVertexCount(), 4u);
  EXPECT_EQ(facade.GetEdgesCount(), 4u);
  ASSERT_TRUE(facade.MoveScene(2, 0, 0).IsSuccess());
  const auto &figure = facade.GetScene().GetFigures()[0];
  const auto &edge = figure.GetEdges()[0];
  ExpectPoint(figure.GetVertices()[edge.GetBegin()].GetPosition(), {1, -1, 0});
}

} // namespace
