#include <QApplication>

#include "../../brick_game/tetris/tetris_controller.h"
#include "gui.h"

int main(int argc, char *argv[]) {
  QApplication app(argc, argv);

  s21::TetrisController controller;
  s21::MainWindow window(&controller);
  window.show();

  return app.exec();
}