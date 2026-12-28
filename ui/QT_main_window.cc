#include "QT_main_window.h"
#include "QT_scene_drawer.h"

#include <QToolBar>

#include <memory>

namespace s21 {
MainWindow::MainWindow(Facade *facade, QWidget *parent) : QMainWindow(parent) {
  _controller = new Controller(facade, this);
  UISetup();
  ConnectSignals();
  LoadSettings();
}

QGroupBox *MainWindow::CreateAxisGroup(const QString &title, AxisWidgets &out,
                                       double min, double max, double step,
                                       double init, const QString &suffix) {

  auto make_spin = [&]() {
    auto *btn = new QDoubleSpinBox;
    btn->setRange(min, max);
    btn->setSingleStep(step);
    btn->setDecimals(2);
    btn->setValue(init);
    btn->setSuffix(suffix);
    btn->setMinimumWidth(200);
    return btn;
  };

  out.apply = new QPushButton("Apply");
  out.x = make_spin();
  out.y = make_spin();
  out.z = make_spin();

  auto *group = new QGroupBox(title);
  auto *grid = new QGridLayout();
  grid->addWidget(new QLabel("X:"), 0, 0);
  grid->addWidget(out.x, 0, 1);
  grid->addWidget(new QLabel("Y:"), 1, 0);
  grid->addWidget(out.y, 1, 1);
  grid->addWidget(new QLabel("Z:"), 2, 0);
  grid->addWidget(out.z, 2, 1);
  grid->addWidget(out.apply, 3, 0, 1, 2);
  group->setLayout(grid);

  return group;
}

QGroupBox *MainWindow::CreateFileGroup() {
  _load_file = new QPushButton("Load file");
  _file_label = new QLabel("No file");

  QVBoxLayout *file_layout = new QVBoxLayout;

  file_layout->addWidget(_load_file);
  file_layout->addWidget(_file_label);

  QGroupBox *file_group = new QGroupBox("Import model");
  file_group->setLayout(file_layout);
  return file_group;
}

QPushButton *MainWindow::CreateColorBtn(const QColor &initial) {
  QPushButton *color_btn = new QPushButton;
  color_btn->setProperty("chosenColor", initial);
  color_btn->setMinimumSize(60, 24);
  color_btn->setStyleSheet(
      QString("background-color: %1;").arg(initial.name()));
  // choose color logic
  connect(color_btn, &QPushButton::clicked, this, [this, color_btn]() {
    const QColor current = color_btn->property("chosenColor").value<QColor>();
    const QColor picked = QColorDialog::getColor(current, this, "Choose color");
    if (!picked.isValid())
      return;

    color_btn->setProperty("chosenColor", picked);
    color_btn->setStyleSheet(
        QString("background-color: %1;").arg(picked.name()));
    if (color_btn == _bg_color_btn) {
      _gl_widget->SetBackgroundColor(picked);
    } else if (color_btn == _line_color_btn) {
      _gl_widget->SetLineColor(picked);
    } else if (color_btn == _vertex_color_btn) {
      _gl_widget->SetVertexColor(picked);
    } else if (color_btn == _light_color_btn) {
      _gl_widget->SetLightColor(picked);
    }
  });
  return color_btn;
}
QGroupBox *MainWindow::CreateSettingsGroup() {
  auto *group = new QGroupBox("Settings");
  auto *grid = new QGridLayout();

  _projection_box = new QComboBox;
  _projection_box->addItem("Central",
                           static_cast<int>(ProjectionType::kCentral));
  _projection_box->addItem("Parallel",
                           static_cast<int>(ProjectionType::kParallel));

  _bg_color_btn = CreateColorBtn(QColor(30, 100, 255));
  _line_color_btn = CreateColorBtn(QColor(255, 255, 255));

  _line_style_box = new QComboBox;
  _line_style_box->addItem("Solid", static_cast<int>(LineStyle::kSolid));
  _line_style_box->addItem("Dashed", static_cast<int>(LineStyle::kDashed));

  _line_width_spin = new QDoubleSpinBox;
  _line_width_spin->setRange(0.5, 10.0);
  _line_width_spin->setSingleStep(0.5);
  _line_width_spin->setDecimals(1);
  _line_width_spin->setValue(1.0);
  _line_width_spin->setSuffix(" px");
  _vertex_style_box = new QComboBox;
  _vertex_style_box->addItem("None", static_cast<int>(VertexStyle::kNone));
  _vertex_style_box->addItem("Circle", static_cast<int>(VertexStyle::kCircle));
  _vertex_style_box->addItem("Square", static_cast<int>(VertexStyle::kSquare));

  _vertex_color_btn = CreateColorBtn(QColor(255, 220, 0));

  _vertex_size_spin = new QDoubleSpinBox;
  _vertex_size_spin->setRange(1.0, 30.0);
  _vertex_size_spin->setSingleStep(1.0);
  _vertex_size_spin->setDecimals(1);
  _vertex_size_spin->setValue(6.0);
  _vertex_size_spin->setSuffix(" px");

  _screenshot_btn = new QPushButton("Save screenshot");

  grid->addWidget(new QLabel("Projection:"), 0, 0);
  grid->addWidget(_projection_box, 0, 1);
  grid->addWidget(new QLabel("Background:"), 1, 0);
  grid->addWidget(_bg_color_btn, 1, 1);
  grid->addWidget(new QLabel("Line color:"), 2, 0);
  grid->addWidget(_line_color_btn, 2, 1);
  grid->addWidget(new QLabel("Line style:"), 3, 0);
  grid->addWidget(_line_style_box, 3, 1);
  grid->addWidget(new QLabel("Line width:"), 4, 0);
  grid->addWidget(_line_width_spin, 4, 1);
  grid->addWidget(new QLabel("Vertex style:"), 5, 0);
  grid->addWidget(_vertex_style_box, 5, 1);
  grid->addWidget(new QLabel("Vertex color:"), 6, 0);
  grid->addWidget(_vertex_color_btn, 6, 1);
  grid->addWidget(new QLabel("Vertex size:"), 7, 0);
  grid->addWidget(_vertex_size_spin, 7, 1);

  grid->addWidget(_screenshot_btn, 8, 0);
  group->setLayout(grid);

  return group;
}

QVector3D MainWindow::LightPosition() const {
  return QVector3D(_light_axes[0]->value(), _light_axes[1]->value(),
                   _light_axes[2]->value());
}

void MainWindow::CreateRenderingToolbar() {
  auto *bar = addToolBar("Rendering");
  bar->setMovable(false);
  _view_modes = new QButtonGroup(bar);
  auto add_mode = [&](const QString &label, ViewMode mode) {
    auto *button = new QPushButton(label);
    button->setCheckable(true);
    _view_modes->addButton(button, static_cast<int>(mode));
    bar->addWidget(button);
  };
  add_mode("Wireframe", ViewMode::kLine);
  add_mode("Flat", ViewMode::kFlat);
  add_mode("Smooth", ViewMode::kSmooth);

  bar->addSeparator();
  bar->addWidget(new QLabel("Light position "));
  const QStringList axes = {"X", "Y", "Z"};
  for (int i = 0; i < 3; ++i) {
    auto *spin = new QDoubleSpinBox;
    spin->setPrefix(axes[i] + " ");
    spin->setRange(-10000, 10000);
    spin->setSingleStep(0.1);
    _light_axes[i] = spin;
    bar->addWidget(spin);
  }
  bar->addSeparator();
  bar->addWidget(new QLabel("Light RGB "));
  _light_color_btn = CreateColorBtn(Qt::white);
  bar->addWidget(_light_color_btn);
}

void MainWindow::UISetup() {
  QWidget *central = new QWidget(this);
  setCentralWidget(central);

  // panel with rotate, transform, move, file and etc. controls
  QWidget *control_widget = new QWidget;
  control_widget->setMinimumWidth(230);
  QVBoxLayout *control_panel = new QVBoxLayout(control_widget);
  control_panel->setContentsMargins(10, 10, 10, 10);

  auto move_group = CreateAxisGroup("Move", _move, -10000, 10000, 0.1, 0, "");
  auto rotate_group = CreateAxisGroup("Rotate", _rotate, -360, 360, 5.0, 0, "");
  auto transform_group =
      CreateAxisGroup("Transform", _scale, 0.01, 10, 0.1, 1, "x");

  control_panel->addWidget(move_group);
  control_panel->addWidget(rotate_group);
  control_panel->addWidget(transform_group);
  control_panel->addWidget(CreateFileGroup());
  control_panel->addWidget(CreateSettingsGroup());
  control_panel->addStretch();

  // 3d widget
  _gl_widget = new GLWidget(this);
  CreateRenderingToolbar();
  auto drawer = std::make_unique<QTSceneDrawer>(_gl_widget);
  _controller->AttachDrawer(std::move(drawer));

  QSplitter *splitter = new QSplitter(Qt::Horizontal, central);
  splitter->addWidget(_gl_widget);
  splitter->addWidget(control_widget);
  splitter->setSizes(QList<int>({900, 300}));

  QVBoxLayout *layout = new QVBoxLayout(central);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->addWidget(splitter);

  setWindowTitle("3D Viewer v2.0");
  central->setMinimumSize(800, 600);
  resize(1200, 800);
}

void MainWindow::ConnectSignals() {
  connect(_view_modes, &QButtonGroup::idToggled, this,
          [this](int id, bool checked) {
            if (checked) _gl_widget->SetViewMode(static_cast<ViewMode>(id));
          });
  for (auto *spin : _light_axes) {
    connect(spin, &QDoubleSpinBox::valueChanged, this,
            [this]() { _gl_widget->SetLightPosition(LightPosition()); });
  }

  connect(_load_file, &QPushButton::clicked, this, [this]() {
    QString path = QFileDialog::getOpenFileName(this, "Выбрать модель", "",

                                                "OBJ files (*.obj)");
    if (path.isEmpty())
      return;

    _controller->OnLoadModel(path);
  });

  connect(_move.apply, &QPushButton::clicked, this, [this]() {
    _controller->OnMove(_move.x->value(), _move.y->value(), _move.z->value());
    _move.x->setValue(0.0);
    _move.y->setValue(0.0);
    _move.z->setValue(0.0);
  });
  connect(_rotate.apply, &QPushButton::clicked, this, [this]() {
    _controller->OnRotate(_rotate.x->value(), _rotate.y->value(),
                          _rotate.z->value());
    _rotate.x->setValue(0.0);
    _rotate.y->setValue(0.0);
    _rotate.z->setValue(0.0);
  });
  connect(_scale.apply, &QPushButton::clicked, this, [this]() {
    _controller->OnScale(_scale.x->value(), _scale.y->value(),
                         _scale.z->value());
    _scale.x->setValue(1.0);
    _scale.y->setValue(1.0);
    _scale.z->setValue(1.0);
  });

  connect(_controller, &Controller::ModelLoaded, this,
          &MainWindow::OnModelLoaded);
  connect(_controller, &Controller::ErrorOccurred, this,
          &MainWindow::OnErrorOccured);

  connect(
      _projection_box, &QComboBox::currentIndexChanged, this, [this](int idx) {
        const auto type =
            static_cast<ProjectionType>(_projection_box->itemData(idx).toInt());
        _gl_widget->SetProjectionType(type);
      });
  connect(_line_style_box, &QComboBox::currentIndexChanged, this,
          [this](int index) {
            const auto style = static_cast<LineStyle>(
                _line_style_box->itemData(index).toInt());
            _gl_widget->SetLineStyle(style);
          });

  connect(
      _line_width_spin, &QDoubleSpinBox::valueChanged, this,
      [this](double v) { _gl_widget->SetLineWidth(static_cast<float>(v)); });

  connect(_vertex_style_box, &QComboBox::currentIndexChanged, this,
          [this](int idx) {
            const auto style = static_cast<VertexStyle>(
                _vertex_style_box->itemData(idx).toInt());
            _gl_widget->SetVertexStyle(style);
          });

  connect(
      _vertex_size_spin, &QDoubleSpinBox::valueChanged, this,
      [this](double v) { _gl_widget->SetVertexSize(static_cast<float>(v)); });

  connect(_screenshot_btn, &QPushButton::clicked, this, [this]() {
    QString path =
        QFileDialog::getSaveFileName(this, "Save screenshot", "screenshot.png",
                                     "JPEG(*.jpg *.jpeg);;BMP(*.bmp)");
    if (path.isEmpty())
      return;

    const QImage pic = _gl_widget->grabFramebuffer();
    if (pic.isNull() || !pic.save(path)) {
      QMessageBox::warning(this, "error", "Failed to save sreenshot");
    }
  });

  // auto result = facade_->LoadScene(path.toStdString(), norm_params_);
  // if (!result.IsSuccess()) {
  //   QMessageBox::warning(this, "Ошибка",
  //   QString::fromStdString(result.GetErrorMessage()));
  // }
}
void MainWindow::OnModelLoaded(const QString &filename, std::size_t vertexCount,
                               std::size_t edgeCount) {
  _file_label->setText(QString("%1 | V: %2 | E: %3")
                           .arg(filename)
                           .arg(static_cast<qlonglong>(vertexCount))
                           .arg(static_cast<qlonglong>(edgeCount)));
}

void MainWindow::OnErrorOccured(const QString &message) {
  QMessageBox::warning(this, "Error", message);
}

void MainWindow::LoadSettings() {
  QSettings s;
  const int smooth = static_cast<int>(ViewMode::kSmooth);
  auto *mode = _view_modes->button(s.value("view/mode", smooth).toInt());
  (mode ? mode : _view_modes->button(smooth))->setChecked(true);

  const auto position =
      s.value("light/position", QVector3D(0.5f, 0.5f, 0.5f)).value<QVector3D>();
  for (int i = 0; i < 3; ++i) _light_axes[i]->setValue(position[i]);
  _gl_widget->SetLightPosition(LightPosition());

  const QColor light = s.value("light/color", QColor(Qt::white)).value<QColor>();
  _light_color_btn->setProperty("chosenColor", light);
  _light_color_btn->setStyleSheet(
      QString("background-color: %1;").arg(light.name()));
  _gl_widget->SetLightColor(light);

  const int proj =
      s.value("view/projection", static_cast<int>(ProjectionType::kCentral))
          .toInt();
  const int proj_idx = _projection_box->findData(proj);
  _projection_box->setCurrentIndex(proj_idx);

  const int line_style =
      s.value("view/line_style", static_cast<int>(LineStyle::kSolid)).toInt();
  const int line_style_index = _line_style_box->findData(line_style);
  _line_style_box->setCurrentIndex(line_style_index);

  const QColor bg =
      s.value("view/background", QColor(30, 100, 255)).value<QColor>();
  _bg_color_btn->setProperty("chosenColor", bg);
  _bg_color_btn->setStyleSheet(
      QString("background-color: %1; min-width: 60px;").arg(bg.name()));
  _gl_widget->SetBackgroundColor(bg);

  const QColor lc =
      s.value("view/line_color", QColor(255, 255, 255)).value<QColor>();
  _line_color_btn->setProperty("chosenColor", lc);
  _line_color_btn->setStyleSheet(
      QString("background-color: %1; min-width: 60px;").arg(lc.name()));
  _gl_widget->SetLineColor(lc);

  const int vstyle =
      s.value("view/vertex_style", static_cast<int>(VertexStyle::kNone))
          .toInt();
  const int vstyle_idx = _vertex_style_box->findData(vstyle);
  if (vstyle_idx >= 0)
    _vertex_style_box->setCurrentIndex(vstyle_idx);
  _gl_widget->SetVertexStyle(static_cast<VertexStyle>(
      _vertex_style_box->itemData(_vertex_style_box->currentIndex()).toInt()));

  const QColor vc =
      s.value("view/vertex_color", QColor(255, 220, 0)).value<QColor>();
  _vertex_color_btn->setProperty("chosenColor", vc);
  _vertex_color_btn->setStyleSheet(
      QString("background-color: %1; min-width: 60px;").arg(vc.name()));
  _gl_widget->SetVertexColor(vc);

  const double vs = s.value("view/vertex_size", 6.0).toDouble();
  _vertex_size_spin->setValue(vs);
  _gl_widget->SetVertexSize(static_cast<float>(vs));

  const double lw = s.value("view/line_width", 1.0).toDouble();
  _line_width_spin->setValue(lw);
  _gl_widget->SetLineWidth(static_cast<float>(lw));
}

void MainWindow::SaveSettings() {
  QSettings s;
  s.setValue("view/mode", _view_modes->checkedId());
  s.setValue("light/position", LightPosition());
  s.setValue("light/color", _light_color_btn->property("chosenColor"));
  s.setValue(
      "view/projection",
      _projection_box->itemData(_projection_box->currentIndex()).toInt());
  s.setValue(
      "view/line_style",
      _line_style_box->itemData(_line_style_box->currentIndex()).toInt());

  s.setValue("view/background",
             _bg_color_btn->property("chosenColor").value<QColor>());
  s.setValue("view/line_color",
             _line_color_btn->property("chosenColor").value<QColor>());
  s.setValue("view/line_width", _line_width_spin->value());
  s.setValue(
      "view/vertex_style",
      _vertex_style_box->itemData(_vertex_style_box->currentIndex()).toInt());
  s.setValue("view/vertex_color",
             _vertex_color_btn->property("chosenColor").value<QColor>());
  s.setValue("view/vertex_size", _vertex_size_spin->value());
}

void MainWindow::closeEvent(QCloseEvent *event) {
  SaveSettings();
  QMainWindow::closeEvent(event);
}

} // namespace s21
