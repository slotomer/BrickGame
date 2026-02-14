#ifndef DEFINES_H
#define DEFINES_H

#include <stdbool.h>
#include <stdlib.h>
#include <sys/time.h>

#include "../includes/common_types.h"

// --- Константы ---
#define HEIGHT 20
#define WIDTH 10
#define SPEED 500
#define SPEED_STEP 30
#define NEW_LVL 600
#define MAX_LVL 10

// --- Внутренние типы ---
typedef unsigned long long ull_t;

typedef enum {
  Initial,
  Spawn,
  Moving,
  Shifting,
  Attaching,
  GameOver,
  GameWin
} status_t;

typedef struct {
  status_t status;
  int **field;
  int **block;
  int size;
  int **next_block;
  int next_size;
  int x_pos;
  int y_pos;
  int score;
  int level;
  int speed;
  bool pause;
  ull_t start_time;
  ull_t time_left;
} state_t;

#endif