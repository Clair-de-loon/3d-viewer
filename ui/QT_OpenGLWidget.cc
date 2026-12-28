#include "QT_OpenGLWidget.h"
#include "QtOpenGL/qopenglshaderprogram.h"
#include "QtOpenGLWidgets/qopenglwidget.h"
// #include "QtOpenGL/"
#include "geometry/scene.h"
#include "qlogging.h"
#include "qopenglfunctions.h"
#include "qwidget.h"
#include <GL/gl.h>

namespace s21 {

GLWidget::GLWidget(QWidget *parent) : QOpenGLWidget(parent) {
  setMinimumSize(600, 400);
}
GLWidget::~GLWidget() {
  makeCurrent(); // gl context
  _line_vbo.destroy();
  _line_vao.destroy();
  _point_vbo.destroy();
  _point_vao.destroy();
  doneCurrent();
}
void GLWidget::SetTriangleData(std::vector<float> tr) {
  _tr_data = std::move(tr);
  _tr_data_dirty = true;
  update();
}

void GLWidget::SetLineData(std::vector<float> lines) {
  _line_data = std::move(lines);
  _line_data_dirty = true;
  update();
}

void GLWidget::SetBackgroundColor(const QColor &color) {
  _bg_color = color;
  update();
}
void GLWidget::SetLineColor(const QColor &color) {
  _line_color = color;
  update();
}
void GLWidget::SetLineWidth(float width) {
  _line_width = width;
  update();
}
void GLWidget::SetLineStyle(LineStyle style) {
  _line_style = style;
  update();
}
void GLWidget::SetVertexData(std::vector<float> points) {
  _point_data = std::move(points);
  _point_data_dirty = true;
  update();
}
void GLWidget::SetVertexColor(const QColor &color) {
  _vertex_color = color;
  update();
}
void GLWidget::SetVertexSize(float size) {
  _vertex_size = size;
  update();
}
void GLWidget::SetVertexStyle(VertexStyle style) {
  _vertex_style = style;
  update();
}

void GLWidget::SetProjectionType(ProjectionType type) {
  _projection_type = type;
  UpdateProjection();
  update();
}
void GLWidget::SetViewMode(const ViewMode mode) {
  _mode = mode;
  update();
}

void GLWidget::SetLightPosition(const QVector3D &position) {
  _light_pos = position;
  update();
}

void GLWidget::SetLightColor(const QColor &color) {
  _light_color = {color.redF(), color.greenF(), color.blueF()};
  update();
}

void GLWidget::UpdateProjection() {
  const float aspect = (height() > 0) ? static_cast<float>(width()) /
                                            static_cast<float>(height())
                                      : 1.0f;
  _projection.setToIdentity();

  const QVector3D eye{0.0f, 0.0f, 3.0f};
  const QVector3D center{0.0f, 0.0f, 0.0f};
  const QVector3D up{0.0f, 1.0f, 0.0f};

  if (_projection_type == ProjectionType::kCentral) {

    _projection.perspective(45.0f, aspect, 0.1f, 100.0f);
  } else {
    const float half_h = 1.5f;
    const float half_w = half_h * aspect;
    _projection.ortho(-half_w, half_w, -half_h, half_h, 0.1f, 100.0f);
  }
  _projection.lookAt(eye, center, up);
}

void GLWidget::initializeGL() {
  initializeOpenGLFunctions();
  glEnable(GL_DEPTH_TEST);
  glEnable(GL_PROGRAM_POINT_SIZE);

  InitLineResources();
  InitPointResources();
  InitTriangleResources();
  InitSmoothResources();
  UpdateProjection();
}

void GLWidget::resizeGL(int w, int h) {
  glViewport(0, 0, w, h);
  UpdateProjection();
}

void GLWidget::paintGL() {
  glClearColor(static_cast<float>(_bg_color.redF()),
               static_cast<float>(_bg_color.greenF()),
               static_cast<float>(_bg_color.blueF()), 1.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  if (_mode == ViewMode::kLine) {
    PaintLineShader();
    PaintPointShader();
  } else if (_mode == ViewMode::kFlat) {
    PaintFlatShader();
  } else if (_mode == ViewMode::kSmooth) {
    // PaintFlatShader();
    PaintSmoothShader();
  }
}

void GLWidget::PaintLineShader() {
  if (!_line_shader_ok || _line_data.empty())
    return;

  _line_program->bind();
  _line_vao.bind();
  _line_vbo.bind();

  if (_line_data_dirty) {
    _line_vbo.allocate(_line_data.data(),
                       static_cast<int>(_line_data.size() * sizeof(float)));
    _line_data_dirty = false;
  }
  _line_program->setUniformValue("uMVP", _projection);
  _line_program->setUniformValue("uColor", _line_color);
  if (_line_style == LineStyle::kDashed) {
    _line_program->setUniformValue("uDashPeriod", 8.0f);
    _line_program->setUniformValue("uDashLength", 4.0f);
  } else {
    _line_program->setUniformValue("uDashPeriod", 0.0f);
    _line_program->setUniformValue("uDashLength", 0.0f);
  }
  glLineWidth(_line_width);
  // glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
  glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(_line_data.size() / 3));

  _line_vbo.release();
  _line_vao.release();
  _line_program->release();
}

void GLWidget::PaintPointShader() {
  if (!_point_shader_ok || _point_data.empty() ||
      _vertex_style == VertexStyle::kNone)
    return;
  glDisable(GL_DEPTH_TEST); // to see vertex

  _point_program->bind();
  _point_vao.bind();
  _point_vbo.bind();

  if (_point_data_dirty) {
    _point_vbo.allocate(_point_data.data(),
                        static_cast<int>(_point_data.size() * sizeof(float)));
    _point_data_dirty = false;
  }
  _point_program->setUniformValue("uMVP", _projection);
  _point_program->setUniformValue("uColor", _vertex_color);
  _point_program->setUniformValue("uPointSize", _vertex_size);
  _point_program->setUniformValue(
      "uStyle", _vertex_style == VertexStyle::kCircle ? 1 : 2);
  glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(_point_data.size() / 3));

  _point_vbo.release();
  _point_vao.release();
  _point_program->release();

  glEnable(GL_DEPTH_TEST);
}
void GLWidget::PaintSmoothShader() {
  if (!_tr_smooth_ok || _tr_data.empty())
    return;

  _tr_program_smooth->bind();
  _tr_vao.bind();
  _tr_vbo.bind();

  if (_tr_data_dirty) {
    _tr_vbo.allocate(_tr_data.data(),
                     static_cast<int>(_tr_data.size() * sizeof(float)));
    _tr_data_dirty = false;
  }

  _tr_program_smooth->setUniformValue("uMVP", _projection);
  _tr_program_smooth->setUniformValue("uColor", _tri_color);
  _tr_program_smooth->setUniformValue("uLightPos", _light_pos);
  _tr_program_smooth->setUniformValue("uLightColor", _light_color);
  _tr_program_smooth->setUniformValue("uAmbient",
                                      QVector3D(0.35f, 0.35f, 0.35f));

  glEnable(GL_POLYGON_OFFSET_FILL);
  glPolygonOffset(1.0f, 1.0f);
  glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(_tr_data.size() / 6));
  glDisable(GL_POLYGON_OFFSET_FILL);

  _tr_vbo.release();
  _tr_vao.release();
  _tr_program_smooth->release();
}

void GLWidget::PaintFlatShader() {
  if (!_tr_shader_ok || _tr_data.empty())
    return;

  _tr_program->bind();
  _tr_vao.bind();
  _tr_vbo.bind();

  if (_tr_data_dirty) {
    _tr_vbo.allocate(_tr_data.data(),
                     static_cast<int>(_tr_data.size() * sizeof(float)));
    _tr_data_dirty = false;
  }

  _tr_program->setUniformValue("uMVP", _projection);
  _tr_program->setUniformValue("uColor", _tri_color);
  _tr_program->setUniformValue("uLightPos", _light_pos);
  _tr_program->setUniformValue("uLightColor", _light_color);
  _tr_program->setUniformValue("uAmbient", QVector3D(0.35f, 0.35f, 0.35f));

  glEnable(GL_POLYGON_OFFSET_FILL);
  glPolygonOffset(1.0f, 1.0f);
  glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(_tr_data.size() / 6));
  glDisable(GL_POLYGON_OFFSET_FILL);

  _tr_vbo.release();
  _tr_vao.release();
  _tr_program->release();
}
} // namespace s21