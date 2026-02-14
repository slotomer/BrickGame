#include "snake_controller.h"

extern "C" {
#include "../includes/common_types.h"

static s21::SnakeModel model;
static s21::SnakeController controller(&model);

void userInput(UserAction_t action, bool hold) {
  controller.UserInput(action, hold);
}

GameInfo_t updateCurrentState() { return controller.UpdateCurrentState(); }

void init_state() { controller.UserInput(Terminate, false); }
}
