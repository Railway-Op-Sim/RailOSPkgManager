#include <QApplication>
#include <railos_package_manager.hxx>

int main(int argc, char **argv) {
  QApplication application_{argc, argv};
  RailOSPkgManager::PkgManager manager_;
  manager_.show();
  return application_.exec();
}
