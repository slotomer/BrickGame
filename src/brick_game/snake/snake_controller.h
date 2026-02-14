#ifndef SNAKE_CONTROLLER_H
#define SNAKE_CONTROLLER_H

#include "../includes/game_controller_interface.h"
#include "snake_model.h"

namespace s21 {

class SnakeController : public IGameController {
 public:
  explicit SnakeController(SnakeModel* model) : model_(model) {}

  void UserInput(UserAction_t action, bool hold = false) override {
    (void)hold;
    if (model_) model_->ProcessInput(action);
  }

  GameInfo_t UpdateCurrentState() override {
    if (model_) return model_->Update();
    return {};
  }

 private:
  SnakeModel* model_;
};

}  // namespace s21

#endif