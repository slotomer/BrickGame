#include <QApplication>

#include "../../brick_game/snake/snake_controller.h"
#include "gui.h"

int main(int argc, char *argv[]) {
  QApplication app(argc, argv);

  s21::SnakeModel model;
  s21::SnakeController controller(&model);
  s21::MainWindow window(&controller);
  window.show();

  return app.exec();
}