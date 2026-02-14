#include "logic.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * ФИНАЛЬНОЕ РЕШЕНИЕ:
 * Мы используем статические массивы для передачи данных в UI.
 * Это гарантирует отсутствие Segfault, так как память не выделяется и не
 * удаляется в цикле.
 */

// --- Константы фигур ---
const int shape_I[4][4] = {
    {0, 0, 0, 0}, {1, 1, 1, 1}, {0, 0, 0, 0}, {0, 0, 0, 0}};
const int shape_J[3][3] = {{1, 0, 0}, {1, 1, 1}, {0, 0, 0}};
const int shape_L[3][3] = {{0, 0, 1}, {1, 1, 1}, {0, 0, 0}};
const int shape_O[2][2] = {{1, 1}, {1, 1}};
const int shape_S[3][3] = {{0, 1, 1}, {1, 1, 0}, {0, 0, 0}};
const int shape_T[3][3] = {{0, 1, 0}, {1, 1, 1}, {0, 0, 0}};
const int shape_Z[3][3] = {{1, 1, 0}, {0, 1, 1}, {0, 0, 0}};
const int points_table[] = {0, 100, 300, 700, 1500};

// --- Внутренние буферы для GameInfo_t (Статичные) ---
static int static_field[HEIGHT][WIDTH];
static int *static_field_ptrs[HEIGHT];
static int static_next[4][4];
static int *static_next_ptrs[4];
static bool view_init = false;

// --- Прототипы внутренних функций ---
state_t *get_state(void);
void free_matrix(int ***m_ptr);
int **create_matrix(int row, int column);
void rotate(int **new, int **old, int size);
int **gen_block(int *size);
int check_collision(state_t *st, int new_x, int new_y, int **block_shape);
void move_left(void);
void move_right(void);
void rotate_block(void);
void update_lvl(void);
void destroy_rows(void);
ull_t curr_time_ms(void);
ull_t process_timer(void);
int is_attaching(void);
void shift_block(void);
void attach_block(void);
void spawn_block(void);
void save_max_score(void);
int load_max_score(void);

static void init_view_buffers_once(void);
static void clear_render_buffers(void);
static void copy_field_and_current_block(state_t *st);
static void copy_next_block(state_t *st);
static GameInfo_t build_game_info(state_t *st);
static void do_hard_drop(void);
static int is_row_full(state_t *st, int row);
static void drop_row(state_t *st, int from_row);

// --- Реализация API спецификации ---

state_t *get_state(void) {
  static state_t st;
  return &st;
}

static void init_view_buffers_once(void) {
  if (view_init) return;
  for (int i = 0; i < HEIGHT; i++) static_field_ptrs[i] = static_field[i];
  for (int i = 0; i < 4; i++) static_next_ptrs[i] = static_next[i];
  view_init = true;
}

void init_state(void) {
  state_t *st = get_state();
  init_view_buffers_once();

  free_matrix(&st->field);
  free_matrix(&st->block);
  free_matrix(&st->next_block);

  st->status = Initial;
  st->pause = false;
  st->field = create_matrix(HEIGHT, WIDTH);
  st->score = 0;
  st->level = 1;
  st->speed = SPEED;
  st->block = gen_block(&st->size);
  st->next_block = gen_block(&st->next_size);
  st->x_pos = 0;
  st->y_pos = (WIDTH / 2) - (st->size / 2);
  st->start_time = curr_time_ms();
}

static void do_hard_drop(void) {
  while (!is_attaching()) {
    state_t *st = get_state();
    st->x_pos++;
  }
  get_state()->status = Attaching;
}

void userInput(UserAction_t action, bool hold) {
  (void)hold;
  state_t *st = get_state();

  if (action == Terminate) {
    finish_game();
    init_state();
    return;
  }
  if ((st->status == GameOver || st->status == GameWin) && action == Start) {
    init_state();
    st->status = Moving;
    return;
  }
  if (st->pause && action != Pause) return;

  switch (action) {
    case Start:
      if (st->status == Initial) st->status = Moving;
      break;
    case Pause:
      if (st->status == Moving) st->pause = !st->pause;
      st->start_time = curr_time_ms();
      break;
    case Left:
      if (st->status == Moving) move_left();
      break;
    case Right:
      if (st->status == Moving) move_right();
      break;
    case Up:
    case Action:
      if (st->status == Moving) rotate_block();
      break;
    case Down:
      if (st->status == Moving) do_hard_drop();
      break;
    default:
      break;
  }
}

static void clear_render_buffers(void) {
  for (int i = 0; i < HEIGHT; i++)
    memset(static_field[i], 0, WIDTH * sizeof(int));
  for (int i = 0; i < 4; i++) memset(static_next[i], 0, 4 * sizeof(int));
}

static void copy_field_and_current_block(state_t *st) {
  if (!st->field) return;
  for (int i = 0; i < HEIGHT; i++)
    memcpy(static_field[i], st->field[i], WIDTH * sizeof(int));
  if (st->status == GameOver || !st->block) return;
  for (int i = 0; i < st->size; i++) {
    for (int j = 0; j < st->size; j++) {
      if (!st->block[i][j]) continue;
      int x = st->x_pos + i, y = st->y_pos + j;
      if (x >= 0 && x < HEIGHT && y >= 0 && y < WIDTH) static_field[x][y] = 1;
    }
  }
}

static void copy_next_block(state_t *st) {
  if (!st->next_block) return;
  for (int i = 0; i < st->next_size; i++)
    for (int j = 0; j < st->next_size; j++)
      static_next[i][j] = st->next_block[i][j];
}

static GameInfo_t build_game_info(state_t *st) {
  GameInfo_t info;
  info.field = static_field_ptrs;
  info.next = static_next_ptrs;
  info.score = st->score;
  info.high_score = load_max_score();
  info.level = st->level;
  info.speed = st->speed;
  info.pause = (int)st->pause;

  if (st->status == GameWin) {
    info.speed = -1;
  } else if (st->status == GameOver) {
    info.speed = 0;  // Сигнал для UI: игра окончена
    info.pause = 0;
  } else {
    info.speed = st->speed;
    info.pause = (int)st->pause;
  }
  return info;
}

GameInfo_t updateCurrentState(void) {
  state_t *st = get_state();

  if (st->status == GameOver || st->status == GameWin) {
    clear_render_buffers();
    copy_field_and_current_block(st);
    copy_next_block(st);
    return build_game_info(st);
  }

  if (st->status == Moving && !st->pause && process_timer() == 0) shift_block();
  if (st->status == Attaching) attach_block();
  if (st->status == Spawn) spawn_block();

  clear_render_buffers();
  if (st->status == Moving || st->status == Attaching ||
      st->status == GameOver || st->status == GameWin) {
    copy_field_and_current_block(st);
  }
  if (st->status == Initial) clear_render_buffers();
  copy_next_block(st);

  return build_game_info(st);
}

// --- Вспомогательные функции ---

int **create_matrix(int row, int column) {
  int **matrix =
      (int **)malloc(row * sizeof(int *) + row * column * sizeof(int));
  if (!matrix) return NULL;
  int *start = (int *)(matrix + row);
  for (int i = 0; i < row; i++) matrix[i] = start + i * column;
  memset(start, 0, row * column * sizeof(int));
  return matrix;
}

void free_matrix(int ***m_ptr) {
  if (m_ptr != NULL && *m_ptr != NULL) {
    free(*m_ptr);
    *m_ptr = NULL;
  }
}

void rotate(int **new, int **old, int size) {
  for (int i = 0; i < size; i++)
    for (int j = 0; j < size; j++) new[j][size - i - 1] = old[i][j];
}

int **gen_block(int *size) {
  int type = rand() % 7;
  const int *templates[] = {&shape_I[0][0], &shape_J[0][0], &shape_L[0][0],
                            &shape_O[0][0], &shape_S[0][0], &shape_T[0][0],
                            &shape_Z[0][0]};
  int sizes[] = {4, 3, 3, 2, 3, 3, 3};

  *size = sizes[type];
  int **block = create_matrix(*size, *size);
  for (int i = 0; i < (*size) * (*size); i++) block[0][i] = templates[type][i];
  return block;
}

ull_t curr_time_ms() {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  return (ull_t)tv.tv_sec * 1000 + (ull_t)tv.tv_usec / 1000;
}

ull_t process_timer() {
  state_t *st = get_state();
  if (st->status != Moving || st->pause) return -1;
  ull_t now = curr_time_ms();
  if (now - st->start_time >= (ull_t)st->speed) {
    st->start_time = now;
    return 0;
  }
  return 1;
}

void move_left() {
  state_t *st = get_state();
  if (!check_collision(st, st->x_pos, st->y_pos - 1, st->block)) st->y_pos--;
}

void move_right() {
  state_t *st = get_state();
  if (!check_collision(st, st->x_pos, st->y_pos + 1, st->block)) st->y_pos++;
}

void rotate_block() {
  state_t *st = get_state();
  int **ns = create_matrix(st->size, st->size);
  rotate(ns, st->block, st->size);
  if (!check_collision(st, st->x_pos, st->y_pos, ns)) {
    free_matrix(&st->block);
    st->block = ns;
  } else {
    free_matrix(&ns);
  }
}

void spawn_block() {
  state_t *st = get_state();
  if (st->status == GameWin) return;
  free_matrix(&st->block);
  st->block = st->next_block;
  st->size = st->next_size;
  st->x_pos = 0;
  st->y_pos = (WIDTH / 2) - (st->size / 2);
  st->next_block = gen_block(&st->next_size);
  if (check_collision(st, st->x_pos, st->y_pos, st->block))
    st->status = GameOver;
  else
    st->status = Moving;
}

void shift_block() {
  state_t *st = get_state();
  if (!check_collision(st, st->x_pos + 1, st->y_pos, st->block))
    st->x_pos++;
  else
    st->status = Attaching;
}

void attach_block() {
  state_t *st = get_state();
  for (int i = 0; i < st->size; i++) {
    for (int j = 0; j < st->size; j++) {
      if (st->block && st->block[i][j]) {
        int x = st->x_pos + i, y = st->y_pos + j;
        if (x >= 0 && x < HEIGHT && y >= 0 && y < WIDTH) st->field[x][y] = 1;
      }
    }
  }
  destroy_rows();
  if (st->status != GameWin) {
    st->status = Spawn;
  }
}

static int is_row_full(state_t *st, int row) {
  for (int j = 0; j < WIDTH; j++)
    if (!st->field[row][j]) return 0;
  return 1;
}

static void drop_row(state_t *st, int from_row) {
  for (int k = from_row; k > 0; k--)
    memcpy(st->field[k], st->field[k - 1], WIDTH * sizeof(int));
  memset(st->field[0], 0, WIDTH * sizeof(int));
}

void destroy_rows(void) {
  state_t *st = get_state();
  int count = 0;
  for (int i = HEIGHT - 1; i >= 0; i--) {
    if (!is_row_full(st, i)) continue;
    count++;
    drop_row(st, i);
    i++;
  }
  if (count > 0) {
    st->score += points_table[count];
    save_max_score();
    update_lvl();
  }
}

void update_lvl() {
  state_t *st = get_state();
  int nl = st->score / NEW_LVL + 1;
  if (nl > MAX_LVL) {
    st->status = GameWin;
    return;
  }
  if (nl > st->level) {
    st->level = nl;
    st->speed = SPEED - (nl - 1) * SPEED_STEP;
    if (st->speed < 100) st->speed = 100;
  }
}

int check_collision(state_t *st, int nx, int ny, int **shape) {
  for (int i = 0; i < st->size; i++) {
    for (int j = 0; j < st->size; j++) {
      if (shape[i][j]) {
        int x = nx + i, y = ny + j;
        if (x >= HEIGHT || y < 0 || y >= WIDTH ||
            (x >= 0 && st->field && st->field[x][y]))
          return 1;
      }
    }
  }
  return 0;
}

int is_attaching() {
  state_t *st = get_state();
  return check_collision(st, st->x_pos + 1, st->y_pos, st->block);
}

void finish_game() {
  state_t *st = get_state();
  free_matrix(&st->field);
  free_matrix(&st->block);
  free_matrix(&st->next_block);
}

int load_max_score() {
  int high = 0;
  FILE *f = fopen("max_score.txt", "r");
  if (f) {
    fscanf(f, "%d", &high);
    fclose(f);
  }
  return high;
}

void save_max_score() {
  state_t *st = get_state();
  int cur = load_max_score();
  if (st->score > cur) {
    FILE *f = fopen("max_score.txt", "w");
    if (f) {
      fprintf(f, "%d", st->score);
      fclose(f);
    }
  }
}