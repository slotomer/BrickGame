#include "gui.h"

#include <QPainter>

namespace s21 {

MainWindow::MainWindow(IGameController *c, QWidget *parent)
    : QWidget(parent), controller_(c), timer_id_(-1) {
  setFixedSize(400, 500);
  setWindowTitle("s21 BrickGame Snake");
  current_info_ = controller_->UpdateCurrentState();
  timer_id_ = startTimer(15);
}

MainWindow::~MainWindow() { killTimer(timer_id_); }

void MainWindow::timerEvent(QTimerEvent *e) {
  if (e->timerId() == timer_id_) {
    current_info_ = controller_->UpdateCurrentState();
    update();
  }
}

void MainWindow::keyPressEvent(QKeyEvent *e) {
  UserAction_t action;
  if (e->isAutoRepeat() &&
      (e->key() == Qt::Key_P || e->key() == Qt::Key_Return)) {
    return;
  }

  switch (e->key()) {
    case Qt::Key_Up:
      action = Up;
      break;
    case Qt::Key_Down:
      action = Down;
      break;
    case Qt::Key_Left:
      action = Left;
      break;
    case Qt::Key_Right:
      action = Right;
      break;
    case Qt::Key_Space:
      action = Action;
      break;
    case Qt::Key_P:
      action = Pause;
      break;
    case Qt::Key_Return:
    case Qt::Key_Enter:
      action = Start;
      break;
    case Qt::Key_Q:
      action = Terminate;
      break;
    case Qt::Key_Escape:
      close();
      return;
    default:
      return;
  }
  controller_->UserInput(action);
}

void MainWindow::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.fillRect(rect(), Qt::black);

  DrawField(p);
  DrawInfo(p);
  DrawNextPiece(p);
  DrawOverlay(p);
}

void MainWindow::DrawField(QPainter &p) {
  p.setPen(QColor(60, 60, 60));
  p.drawRect(19, 19, kCols * kCell + 1, kRows * kCell + 1);

  if (!current_info_.field) return;

  for (int y = 0; y < kRows; ++y) {
    for (int x = 0; x < kCols; ++x) {
      int cell = current_info_.field[y][x];
      if (cell == 0) continue;

      QColor color = (cell == 2) ? Qt::red : Qt::green;  // 2=Яблоко
      p.fillRect(20 + x * kCell + 1, 20 + y * kCell + 1, kCell - 2, kCell - 2,
                 color);
    }
  }
}

void MainWindow::DrawNextPiece(QPainter &p) {
  // Если указатель пуст (как в Змейке), ничего не рисуем
  if (!current_info_.next) return;

  p.setPen(Qt::white);
  p.setFont(QFont("Arial", 12));

  int startX = 250;
  int startY = 230;

  p.drawText(startX, startY, "NEXT:");

  int nextCellSize = 15;  // Сделаем превью чуть меньше основных клеток
  int offset = 20;        // Отступ от надписи "NEXT:"

  for (int i = 0; i < 4; ++i) {
    for (int j = 0; j < 4; ++j) {
      if (current_info_.next[i][j] != 0) {
        // Рисуем блок следующей фигуры
        p.fillRect(startX + j * nextCellSize,
                   startY + offset + i * nextCellSize, nextCellSize - 1,
                   nextCellSize - 1, Qt::cyan);
      }
    }
  }
}

void MainWindow::DrawInfo(QPainter &p) {
  p.setPen(Qt::white);
  p.setFont(QFont("Arial", 12));

  int startX = 250;
  p.drawText(startX, 50, "SCORE");
  p.drawText(startX, 70, QString::number(current_info_.score));

  p.drawText(startX, 110, "HIGH SCORE");
  p.drawText(startX, 130, QString::number(current_info_.high_score));

  p.drawText(startX, 170, "LEVEL");
  p.drawText(startX, 190, QString::number(current_info_.level));
}

void MainWindow::DrawOverlay(QPainter &p) {
  // speed == -1 (Победа), speed == 0 (Поражение, если есть очки/змея)
  bool is_win = (current_info_.speed == -1);
  bool is_over = (current_info_.speed == 0);

  QString msg;
  if (is_win) {
    msg = "YOU WIN!";
  } else if (current_info_.pause) {
    msg = "PAUSED";
  } else if (is_over) {
    msg = "GAME OVER";
  } else if (current_info_.score == 0 && current_info_.level == 1 &&
             isFieldEmpty()) {
    // Начало игры
    msg = "PRESS START";
  }

  if (!msg.isEmpty()) {
    // Полупрозрачная плашка поверх поля
    p.fillRect(20, 20, kCols * kCell, kRows * kCell, QColor(0, 0, 0, 150));

    p.setPen(Qt::yellow);
    p.setFont(QFont("Arial", 16, QFont::Bold));
    p.drawText(QRect(20, 20, kCols * kCell, kRows * kCell), Qt::AlignCenter,
               msg);
  }
}

bool MainWindow::isFieldEmpty() {
  if (!current_info_.field) return true;
  for (int i = 0; i < kRows; i++) {
    for (int j = 0; j < kCols; j++) {
      if (current_info_.field[i][j] != 0) return false;
    }
  }
  return true;
}

}  // namespace s21