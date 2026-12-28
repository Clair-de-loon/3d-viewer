#include "QT_OpenGLWidget.h"

namespace s21 {
void GLWidget::InitLineResources() {
  _line_program = new QOpenGLShaderProgram;
  const char *vs_src = R"(
        #version 330 core
        layout(location = 0) in vec3 aPos;
        uniform mat4 uMVP;

        void main() {
            gl_Position = uMVP * vec4(aPos, 1.0); 
        }
        )";
  const char *fs_src = R"(
        #version 330 core
        uniform vec4 uColor;
        uniform float uDashPeriod;
        uniform float uDashLength;
        out vec4 FragColor;

        void main() {
        if(uDashPeriod > 0.0) {
          float pos = gl_FragCoord.x + gl_FragCoord.y;
          if(mod(pos, uDashPeriod) > uDashLength) discard;
        }  
        FragColor = uColor;    

        }
        )";

  if (!_line_program->addShaderFromSourceCode(QOpenGLShader::Vertex, vs_src) ||
      !_line_program->addShaderFromSourceCode(QOpenGLShader::Fragment,
                                              fs_src) ||
      !_line_program->link()) {
    qWarning() << "Line program failed:" << _line_program->log();
    return;
  }

  _line_vao.create();
  _line_vao.bind();
  _line_vbo.create();
  _line_vbo.bind();
  _line_vbo.setUsagePattern(QOpenGLBuffer::DynamicDraw);
  _line_vbo.allocate(nullptr, 0);
  _line_program->bind();
  _line_program->enableAttributeArray(0);
  _line_program->setAttributeBuffer(0, GL_FLOAT, 0, 3, 3 * sizeof(float));
  _line_program->release();
  _line_vbo.release();
  _line_vao.release();

  _line_shader_ok = true;
}
void GLWidget::InitPointResources() {
  _point_program = new QOpenGLShaderProgram(this);
  const char *vs_src = R"(
      #version 330 core
      layout(location = 0) in vec3 aPos;
      uniform mat4  uMVP;
      uniform float uPointSize;
      void main() {
          gl_Position  = uMVP * vec4(aPos, 1.0);
          gl_PointSize = uPointSize;
      }
      )";
  const char *fs_src = R"(
      #version 330 core
      uniform vec4 uColor;
      uniform int  uStyle; 
      out vec4 FragColor;
      void main() {
          if (uStyle == 1) {
              vec2 c = gl_PointCoord - vec2(0.5);
              if (dot(c, c) > 0.25) discard;
          }
          FragColor = uColor;
      }
      )";

  if (!_point_program->addShaderFromSourceCode(QOpenGLShader::Vertex, vs_src) ||
      !_point_program->addShaderFromSourceCode(QOpenGLShader::Fragment,
                                               fs_src) ||
      !_point_program->link()) {
    qWarning() << "Point program failed:" << _point_program->log();
    return;
  }

  _point_vao.create();
  _point_vao.bind();
  _point_vbo.create();
  _point_vbo.bind();
  _point_vbo.setUsagePattern(QOpenGLBuffer::DynamicDraw);
  _point_vbo.allocate(nullptr, 0);
  _point_program->bind();

  _point_program->enableAttributeArray(0);
  _point_program->setAttributeBuffer(0, GL_FLOAT, 0, 3, 3 * sizeof(float));

  _point_program->release();
  _point_vbo.release();
  _point_vao.release();

  _point_shader_ok = true;
}

void GLWidget::InitTriangleResources() { // flat shading
  _tr_program = new QOpenGLShaderProgram;

  const char *vs_src = R"(
    #version 330 core
    layout(location = 0) in vec3 aPos;
    uniform mat4 uMVP;
    //uniform mat4 uModel;
    out vec3 vPos;

    void main() {
      //vec4 worldPos = uModel * vec4(aPos, 1.0);
      //vPos = worldPos.xyz;
      vPos = aPos;
      gl_Position = uMVP * vec4(aPos, 1.0);
    }
    )";

  const char *fs_src = R"(
    #version 330 core
    in vec3 vPos;
    uniform vec4 uColor;
    out vec4 FragColor;

    uniform vec3 uLightPos;
    uniform vec3 uLightColor;
    uniform vec3 uAmbient;

    void main() {
      vec3 L = normalize(uLightPos - vPos);
      vec3 n = normalize(cross(dFdx(vPos), dFdy(vPos)));
      if (!gl_FrontFacing) n = -n;

      float diff = max(dot(n, L), 0.0);
      vec3 ambient = uAmbient * uColor.rgb;
      vec3 diffuse = uLightColor * uColor.rgb * diff;

      FragColor = vec4(ambient + diffuse, uColor.a);
      //FragColor = vec4(n * 0.5 + 0.5, 1.0);
    }
    )";

  if (!_tr_program->addShaderFromSourceCode(QOpenGLShader::Vertex, vs_src) ||
      !_tr_program->addShaderFromSourceCode(QOpenGLShader::Fragment, fs_src) ||
      !_tr_program->link()) {
    qWarning() << "Triangle program failed:" << _tr_program->log();
    return;
  }

  _tr_vao.create();
  _tr_vao.bind();
  _tr_vbo.create();
  _tr_vbo.bind();
  _tr_vbo.setUsagePattern(QOpenGLBuffer::DynamicDraw);
  _tr_vbo.allocate(nullptr, 0);
  _tr_program->bind();
  _tr_program->enableAttributeArray(0);
  _tr_program->setAttributeBuffer(0, GL_FLOAT, 0, 3, 6 * sizeof(float));
  _tr_program->release();

  _tr_vbo.release();
  _tr_vao.release();

  _tr_shader_ok = true;
}
void GLWidget::InitSmoothResources() { // smooth shading
  _tr_program_smooth = new QOpenGLShaderProgram;

  const char *vs_src = R"(
    #version 330 core
    layout(location = 0) in vec3 aPos;
    layout(location = 1) in vec3 aNormal;
    uniform mat4 uMVP;
    out vec3 vPos;
    out vec3 vNormal;

    void main() {
      //vec4 worldPos = uModel * vec4(aPos, 1.0);
      //vPos = worldPos.xyz;
      vPos = aPos;
      vNormal = aNormal;
      gl_Position = uMVP * vec4(aPos, 1.0);
    }
    )";

  const char *fs_src = R"(
    #version 330 core
    in vec3 vPos;
    in vec3 vNormal;
    uniform vec4 uColor;
    uniform vec3 uLightPos;
    uniform vec3 uLightColor;
    uniform vec3 uAmbient;

    out vec4 FragColor;

    void main() {
      vec3 L = normalize(uLightPos - vPos);
      vec3 N = normalize(vNormal);

      float diff = max(dot(N, L), 0.0);
      vec3 ambient = uAmbient * uColor.rgb;
      vec3 diffuse = uLightColor * uColor.rgb * diff;

      FragColor = vec4(ambient + diffuse, uColor.a);
      //FragColor = vec4(normalize(vNormal) * 0.5 + 0.5, 1.0);
      //FragColor = vec4(n * 0.5 + 0.5, 1.0);
    }
    )";

  if (!_tr_program_smooth->addShaderFromSourceCode(QOpenGLShader::Vertex,
                                                   vs_src) ||
      !_tr_program_smooth->addShaderFromSourceCode(QOpenGLShader::Fragment,
                                                   fs_src) ||
      !_tr_program_smooth->link()) {
    qWarning() << "Triangle program failed:" << _tr_program_smooth->log();
    return;
  }

  _tr_vao.bind();
  _tr_vbo.bind();
  _tr_program_smooth->bind();
  // _tr_program_smooth->enableAttributeArray(0);
  // _tr_program_smooth->setAttributeBuffer(0, GL_FLOAT, 0, 3, 6 *
  // sizeof(float));

  _tr_program_smooth->enableAttributeArray(1);
  _tr_program_smooth->setAttributeBuffer(1, GL_FLOAT, 3 * sizeof(float), 3,
                                         6 * sizeof(float));
  _tr_program_smooth->release();
  _tr_vbo.release();
  _tr_vao.release();

  _tr_smooth_ok = true;
}

} // namespace s21