#include "QComboBox"
#include "QT_OpenGLWidget.h"
#include <QButtonGroup>
#include <QCloseEvent>
#include <QColorDialog>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QSpinBox>
#include <QSplitter>
#include <QVBoxLayout>
#include <QWidget>

#include <array>

#include "../controller/controller.h"
#include "facade/facade.h"

namespace s21 {
class MainWindow : public QMainWindow {
  Q_OBJECT

public:
  explicit MainWindow(Facade *facade, QWidget *parent = nullptr);

protected:
  void closeEvent(QCloseEvent *event) override;

private slots:
  void OnModelLoaded(const QString &filename, std::size_t vertexCount,
                     std::size_t edgeCount);
  void OnErrorOccured(const QString &message);

private:
  Controller *_controller = nullptr;
  GLWidget *_gl_widget = nullptr;

  void ConnectSignals();
  void UISetup();
  void CreateRenderingToolbar();
  QVector3D LightPosition() const;
  void LoadSettings();
  void SaveSettings();

  struct AxisWidgets {
    QDoubleSpinBox *x = nullptr;
    QDoubleSpinBox *y = nullptr;
    QDoubleSpinBox *z = nullptr;
    QPushButton *apply = nullptr;
  };
  QGroupBox *CreateFileGroup();
  QGroupBox *CreateAxisGroup(const QString &title, AxisWidgets &out, double min,
                             double max, double step, double init,
                             const QString &suffix);
  // settings
  QGroupBox *CreateSettingsGroup();
  QPushButton *CreateColorBtn(const QColor &initial);

  QPushButton *_load_file = nullptr;
  QLabel *_file_label = nullptr;

  AxisWidgets _move;
  AxisWidgets _rotate;
  AxisWidgets _scale;

  QButtonGroup *_view_modes = nullptr;
  std::array<QDoubleSpinBox *, 3> _light_axes{};
  QPushButton *_light_color_btn = nullptr;

  QComboBox *_projection_box = nullptr;
  QComboBox *_line_style_box = nullptr;
  QPushButton *_bg_color_btn = nullptr;
  QPushButton *_line_color_btn = nullptr;
  QDoubleSpinBox *_line_width_spin = nullptr;

  QComboBox *_vertex_style_box = nullptr;
  QPushButton *_vertex_color_btn = nullptr;
  QDoubleSpinBox *_vertex_size_spin = nullptr;

  QPushButton *_screenshot_btn = nullptr;
};

} // namespace s21
