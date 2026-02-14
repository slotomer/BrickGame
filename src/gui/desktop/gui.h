#ifndef GUI_H
#define GUI_H

#include <QKeyEvent>
#include <QPainter>
#include <QTimerEvent>
#include <QWidget>

#include "../../brick_game/includes/game_controller_interface.h"

namespace s21 {

class MainWindow : public QWidget {
  Q_OBJECT

 public:
  explicit MainWindow(IGameController *c, QWidget *parent = nullptr);
  ~MainWindow() override;

 protected:
  void paintEvent(QPaintEvent *e) override;
  void keyPressEvent(QKeyEvent *e) override;
  void timerEvent(QTimerEvent *e) override;

 private:
  static constexpr int kRows = 20;
  static constexpr int kCols = 10;
  static constexpr int kCell = 20;

  IGameController *controller_;
  int timer_id_;
  GameInfo_t current_info_;

  void DrawField(QPainter &p);
  void DrawInfo(QPainter &p);
  void DrawNextPiece(QPainter &p);
  void DrawOverlay(QPainter &p);
  bool isFieldEmpty();
};

}  // namespace s21

#endif  // GUI_H