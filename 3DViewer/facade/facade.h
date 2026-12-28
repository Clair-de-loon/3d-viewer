#pragma once

#include "../io/file_reader.h"
#include "../normalization.h"
#include "../scene_drawer.h"
#include "geometry/scene.h"

#include <cstddef>
#include <memory>

namespace s21 {

class FacadeOperationResult {
private:
  std::string _error_message;
  bool _isSuccess;

public:
  FacadeOperationResult(bool isSuccess, std::string errorMesssage = {})
      : _error_message(std::move(errorMesssage)), _isSuccess(isSuccess) {}

  static FacadeOperationResult Success() { return {true, {}}; }
  static FacadeOperationResult Failure(std::string message) {
    return {false, std::move(message)};
  }

  const std::string &GetErrorMessage() const { return _error_message; }
  bool IsSuccess() { return _isSuccess; }
};

class Facade {
private:
  std::unique_ptr<BaseFileReader> _fileReader;
  std::unique_ptr<SceneDrawerBase> _sceneDrawer;
  Scene _scene;

  void NotifyDrawer(); // drawscene()
  bool _hasScene = false;

public:
  Facade(std::unique_ptr<BaseFileReader> reader,
         std::unique_ptr<SceneDrawerBase> drawer);
  ~Facade() = default;

  Facade(const Facade &) = delete;
  Facade &operator=(const Facade &) = delete;

  FacadeOperationResult DrawScene();
  FacadeOperationResult LoadScene(const std::string &path);
  FacadeOperationResult MoveScene(float x, float y, float z);
  FacadeOperationResult RotateScene(float x, float y, float z);
  FacadeOperationResult ScaleScene(float x, float y, float z);

  const Scene &GetScene() const { return _scene; }
  bool HasScene() const { return _hasScene; }
  std::size_t GetVertexCount() const;
  std::size_t GetEdgesCount() const;

  void SetSceneDrawer(std::unique_ptr<SceneDrawerBase> drawer);
};

} // namespace s21