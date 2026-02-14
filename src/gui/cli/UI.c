#include "UI.h"

static int is_field_empty(const GameInfo_t *info) {
  if (!info->field) return 1;
  for (int i = 0; i < GAME_FIELD_HEIGHT; i++)
    for (int j = 0; j < GAME_FIELD_WIDTH; j++)
      if (info->field[i][j]) return 0;
  return 1;
}

static void render_field(UI_t *ui, const GameInfo_t *info) {
  if (!info->field) return;
  for (int i = 0; i < GAME_FIELD_HEIGHT; i++)
    for (int j = 0; j < GAME_FIELD_WIDTH; j++)
      if (info->field[i][j]) mvwprintw(ui->game_win, i + 1, 2 * j + 1, "[]");
}

static void render_params(UI_t *ui, const GameInfo_t *info) {
  mvwprintw(ui->param_win, 2, 2, "SCORE: %d", info->score);
  mvwprintw(ui->param_win, 4, 2, "HIGH:  %d", info->high_score);
  mvwprintw(ui->param_win, 6, 2, "LEVEL: %d", info->level);
}

static void render_next_block(UI_t *ui, const GameInfo_t *info) {
  if (!info->next) return;
  mvwprintw(ui->param_win, 10, 2, "NEXT:");
  for (int i = 0; i < 4; i++)
    for (int j = 0; j < 4; j++)
      if (info->next[i][j]) mvwprintw(ui->param_win, 11 + i, 5 + 2 * j, "[]");
}

static void render_overlay(UI_t *ui, const GameInfo_t *info) {
  if (info->speed == -1) {
    // Сигнал победы
    mvwprintw(ui->game_win, GAME_FIELD_HEIGHT / 2, 6, "YOU WIN!");
  } else if (is_field_empty(info)) {
    mvwprintw(ui->game_win, GAME_FIELD_HEIGHT / 2, 4, "PRESS ENTER");
  } else if (info->speed == 0) {
    // Если скорость 0 — значит приехали
    mvwprintw(ui->game_win, GAME_FIELD_HEIGHT / 2, 5, "GAME OVER");
  } else if (info->pause) {
    mvwprintw(ui->game_win, GAME_FIELD_HEIGHT / 2, 7, "PAUSE");
  }
}

UI_t init_ui(void) {
  UI_t ui;
  ui.game_win = newwin(GAME_FIELD_HEIGHT + 2, 2 * GAME_FIELD_WIDTH + 2, 0, 0);
  ui.param_win = newwin(GAME_FIELD_HEIGHT + 2, 22, 0, 2 * GAME_FIELD_WIDTH + 2);
  return ui;
}

void destroy_ui(UI_t *ui) {
  if (ui->game_win) delwin(ui->game_win);
  if (ui->param_win) delwin(ui->param_win);
}

void render(UI_t *ui, GameInfo_t info, bool colors_enabled) {
  (void)colors_enabled;
  werase(ui->game_win);
  werase(ui->param_win);
  box(ui->game_win, 0, 0);
  box(ui->param_win, 0, 0);
  render_field(ui, &info);
  render_params(ui, &info);
  render_next_block(ui, &info);
  render_overlay(ui, &info);
  wrefresh(ui->game_win);
  wrefresh(ui->param_win);
}