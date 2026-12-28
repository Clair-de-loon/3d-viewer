#include "../ui/QT_main_window.h"
#include "QApplication"
#include "facade/facade.h"
#include "io/file_reader.h"
#include "qobject.h"
#include "scene_drawer.h"
#include <memory>

#include "QCoreApplication"

int main(int argc, char *argv[]) {
  QCoreApplication::setOrganizationName("s21");
  QCoreApplication::setApplicationName("3dViewer");

  QSurfaceFormat fmt;
  fmt.setVersion(3, 3);
  fmt.setProfile(QSurfaceFormat::CoreProfile);
  QSurfaceFormat::setDefaultFormat(fmt);

  QApplication app(argc, argv);
  auto reader = std::make_unique<s21::FileReader>();
  auto facade = std::make_unique<s21::Facade>(
      (std::move(reader)), std::unique_ptr<s21::SceneDrawerBase>());

  s21::MainWindow main_window(facade.get());

  main_window.show();

  return app.exec();
}