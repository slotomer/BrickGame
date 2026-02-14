#ifndef TETRIS_CONTROLLER_H
#define TETRIS_CONTROLLER_H

#include "../includes/game_controller_interface.h"

extern "C" {
#include "logic.h"
}

namespace s21 {

class TetrisController : public IGameController {
 public:
  TetrisController() { init_state(); }
  ~TetrisController() { finish_game(); }

  void UserInput(UserAction_t action, bool hold) override {
    userInput(action, hold);
  }

  GameInfo_t UpdateCurrentState() override { return updateCurrentState(); }
};

}  // namespace s21

#endif