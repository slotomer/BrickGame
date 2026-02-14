#ifndef UI_H
#define UI_H

#include <ncurses.h>
#include <stdbool.h>

#include "../../brick_game/includes/common_types.h"

#define GAME_FIELD_HEIGHT 20
#define GAME_FIELD_WIDTH 10

typedef struct {
  WINDOW *game_win;
  WINDOW *param_win;
} UI_t;

UI_t init_ui(void);
void destroy_ui(UI_t *ui);
void render(UI_t *ui, GameInfo_t info, bool colors_enabled);

#endif