#pragma once
#include "QT_OpenGLWidget.h"
#include "geometry/scene.h"
#include "qcolor.h"
#include "scene_drawer.h"
#include <vector>

namespace s21 {

class QTSceneDrawer : public SceneDrawerBase {
private:
  GLWidget *_widget = nullptr;
  std::vector<float> CompileToLines(const Scene &scene) const;
  std::vector<float> CompileToPoints(const Scene &scene) const;
  std::vector<float> CompileToTriangles(const Scene &scene) const;

public:
  explicit QTSceneDrawer(GLWidget *widget) : _widget(widget) {}
  void DrawScene(const Scene &scene) override;

  void SetLineColor(QColor color);
  void SetLineWidth(float w);
};
} // namespace s21