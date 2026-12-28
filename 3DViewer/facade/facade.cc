#include "facade.h"
#include "math/trasform_matrix.h"
#include <cstddef>
#include <exception>
#include <memory>

namespace s21 {

Facade::Facade(std::unique_ptr<BaseFileReader> reader,
               std::unique_ptr<SceneDrawerBase> drawer)
    : _fileReader(std::move(reader)), _sceneDrawer(std::move(drawer)) {}

FacadeOperationResult Facade::DrawScene() {
  if (!_hasScene) {
    return FacadeOperationResult::Failure("No scene loaded");
  }
  NotifyDrawer();
  return FacadeOperationResult::Success();
}

FacadeOperationResult Facade::LoadScene(const std::string &path) {
  if (!_fileReader) {
    return FacadeOperationResult::Failure("Fail reader not set");
  }
  try {
    _scene = _fileReader->ReadScene(path);
  } catch (std::exception &e) {
    return FacadeOperationResult::Failure(e.what());
  }
  _hasScene = true;
  NotifyDrawer();
  return FacadeOperationResult::Success();
};

FacadeOperationResult Facade::MoveScene(float x, float y, float z) {
  if (!_hasScene) {
    return FacadeOperationResult::Failure("No scene loaded");
  }
  _scene.TransformFigures(TransformMatrixBuilder::CreateMoveMatrix(x, y, z));
  NotifyDrawer();
  return FacadeOperationResult::Success();
}

FacadeOperationResult Facade::RotateScene(float x, float y, float z) {
  if (!_hasScene) {
    return FacadeOperationResult::Failure("No scene loaded");
  }
  _scene.TransformFigures(
      TransformMatrixBuilder::CreateRotationMatrix(x, y, z));
  NotifyDrawer();
  return FacadeOperationResult::Success();
}

FacadeOperationResult Facade::ScaleScene(float x, float y, float z) {
  if (!_hasScene) {
    return FacadeOperationResult::Failure("No scene loaded");
  }
  _scene.TransformFigures(TransformMatrixBuilder::CreateScaleMatrix(x, y, z));
  NotifyDrawer();
  return FacadeOperationResult::Success();
}

void Facade::NotifyDrawer() {
  if (_sceneDrawer) {
    _sceneDrawer->DrawScene(_scene); // add method
  }
}

std::size_t Facade::GetEdgesCount() const {
  size_t total = 0;
  for (const auto &figure : _scene.GetFigures()) {
    total += figure.GetEdges().size();
  }
  return total;
}

std::size_t Facade::GetVertexCount() const {
  size_t total = 0;
  for (const auto &figure : _scene.GetFigures()) {
    total += figure.GetVertices().size();
  }
  return total;
}

void Facade::SetSceneDrawer(std::unique_ptr<SceneDrawerBase> drawer) {
  _sceneDrawer = std::move(drawer);
  if (_hasScene)
    NotifyDrawer();
}
} // namespace s21