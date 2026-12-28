#pragma once
// общее апи для рисования сцены
#include "geometry/scene.h"

namespace s21 {

class SceneDrawerBase {
public:
  virtual ~SceneDrawerBase() = default;
  virtual void DrawScene(const Scene &scene) = 0;

  SceneDrawerBase(const SceneDrawerBase &) = delete;
  SceneDrawerBase &operator=(const SceneDrawerBase &) = delete;

protected:
  SceneDrawerBase() = default;
};

} // namespace s21