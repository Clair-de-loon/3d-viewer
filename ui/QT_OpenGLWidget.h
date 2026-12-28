#pragma once
#include "QtOpenGL/qopenglbuffer.h"
#include "QtOpenGL/qopenglshaderprogram.h"
#include "QtOpenGL/qopenglvertexarrayobject.h"
#include "QtOpenGLWidgets/qopenglwidget.h"
#include "facade/facade.h"
#include "qcolor.h"
#include "qmatrix4x4.h"
#include "qtmetamacros.h"
#include "qwidget.h"
#include <qopenglfunctions.h>
#include <vector>

namespace s21 {

enum class ProjectionType { kCentral, kParallel };
enum class LineStyle { kSolid, kDashed };
enum class VertexStyle { kNone, kCircle, kSquare };
enum class ViewMode { kLine, kFlat, kSmooth };

class GLWidget : public QOpenGLWidget, protected QOpenGLFunctions {
  Q_OBJECT
public:
  explicit GLWidget(QWidget *parent = nullptr);
  ~GLWidget() override;
  void SetTriangleData(std::vector<float> tr);

  void SetLineData(std::vector<float> lines);
  void SetLineColor(const QColor &color);
  void SetLineWidth(float width);
  void SetLineStyle(LineStyle style);

  void SetVertexData(std::vector<float> points);
  void SetVertexColor(const QColor &color);
  void SetVertexSize(float size);
  void SetVertexStyle(VertexStyle style);

  void SetBackgroundColor(const QColor &color);
  void SetProjectionType(ProjectionType type);
  void SetViewMode(const ViewMode mode);
  void SetLightPosition(const QVector3D &position);
  void SetLightColor(const QColor &color);

protected:
  void initializeGL() override;
  void resizeGL(int w, int h) override;
  void paintGL() override;

private:
  void UpdateProjection();
  void InitLineResources();
  void InitPointResources();
  void InitTriangleResources();
  void InitSmoothResources();

  // triangle
  QOpenGLShaderProgram *_tr_program = nullptr; // flat
  QOpenGLShaderProgram *_tr_program_smooth = nullptr;
  QOpenGLBuffer _tr_vbo{QOpenGLBuffer::VertexBuffer};
  QOpenGLVertexArrayObject _tr_vao;
  std::vector<float> _tr_data; // triangle coords buff
  bool _tr_data_dirty = false;
  bool _tr_shader_ok = false;
  bool _tr_smooth_ok = false;
  QColor _tri_color{200, 200, 200};

  QVector3D _light_color{1, 1, 1};
  QVector3D _light_pos{0.5f, 0.5f, 0.5f};

  // line
  QOpenGLShaderProgram *_line_program = nullptr;
  QOpenGLBuffer _line_vbo{QOpenGLBuffer::VertexBuffer};
  QOpenGLVertexArrayObject _line_vao;
  std::vector<float> _line_data;
  bool _line_data_dirty = false;
  bool _line_shader_ok = false;
  QColor _line_color{255, 255, 255};
  float _line_width{1.0f};
  LineStyle _line_style = LineStyle::kSolid;

  // vertex
  QOpenGLShaderProgram *_point_program = nullptr;
  QOpenGLBuffer _point_vbo{QOpenGLBuffer::VertexBuffer};
  QOpenGLVertexArrayObject _point_vao;
  std::vector<float> _point_data;
  bool _point_data_dirty = false;
  bool _point_shader_ok = false;
  QColor _vertex_color{255, 220, 0};
  float _vertex_size{6.0f};
  VertexStyle _vertex_style = VertexStyle::kNone;

  QMatrix4x4 _projection;
  ProjectionType _projection_type = ProjectionType::kCentral;
  QColor _bg_color{30, 100, 255};
  ViewMode _mode = ViewMode::kSmooth;

  // paintGL helpers
  void PaintLineShader();
  void PaintPointShader();
  void PaintFlatShader();
  void PaintSmoothShader();
};

} // namespace s21