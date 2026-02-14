/**
 * @file
 * @brief Определяет модель игры "Змейка" в рамках архитектуры MVC.
 */
#ifndef SNAKE_MODEL_H
#define SNAKE_MODEL_H

#include <algorithm>
#include <chrono>
#include <deque>
#include <fstream>
#include <memory>
#include <random>
#include <string>
#include <vector>

#include "../includes/common_types.h"

namespace s21 {

/** @enum GameState @brief Состояния конечного автомата (FSM) игры. */
enum class GameState { Start, Moving, Pause, GameOver, Win };

/** @enum Direction @brief Направления движения змейки. */
enum class Direction { Up, Down, Left, Right };

/** @struct Point @brief Координаты (x, y) на игровом поле. */
struct Point {
  int x, y;
  bool operator==(const Point &o) const { return x == o.x && y == o.y; }
};

/**
 * @class SnakeModel
 * @brief Реализация бизнес-логики игры "Змейка".
 *
 * Класс инкапсулирует состояние игры, правила, физику и конечный автомат.
 * Является "Моделью" в паттерне MVC.
 */
class SnakeModel {
 public:
  SnakeModel();
  explicit SnakeModel(std::string score_filename);
  ~SnakeModel() = default;

  SnakeModel(const SnakeModel &) = delete;
  SnakeModel &operator=(const SnakeModel &) = delete;

  /**
   * @brief Обрабатывает ввод пользователя, изменяя состояние FSM или
   * направление.
   * @param action Действие от пользователя.
   */
  void ProcessInput(UserAction_t action);

  /**
   * @brief Обновляет игровое состояние по таймеру. Вызывается в цикле игры.
   * @return GameInfo_t Актуальное состояние для отрисовки.
   */
  GameInfo_t Update();

  // --- Методы только для тестирования ---

  /** @brief "Читерский" метод для искусственного роста змейки и очков. */
  void CheatGame(int score_bonus);
  /** @brief Проверяет, находится ли игра в состоянии GameOver. */
  bool IsGameOver() const { return state_ == GameState::GameOver; }
  /** @brief Проверяет, находится ли игра в состоянии Win. */
  bool IsWin() const { return state_ == GameState::Win; }
  /** @brief Возвращает логическую длину змейки. */
  size_t GetSnakeLength() const { return snake_.size(); }

 private:
  // --- Константы ---
  /** @brief Путь к файлу рекордов по умолчанию. */
  static const std::string kDefaultScoreFile;
  /** @brief Ширина игрового поля в клетках. */
  static constexpr int kWidth = 10;
  /** @brief Высота игрового поля в клетках. */
  static constexpr int kHeight = 20;
  /** @brief Начальная скорость (задержка тика в мс). */
  static constexpr int kInitialSpeed = 500;
  /** @brief Количество очков для повышения уровня. */
  static constexpr int kScoreToLvl = 5;
  /** @brief Максимальный уровень в игре. */
  static constexpr int kMaxLevel = 10;
  /** @brief Длина змейки, необходимая для победы. */
  static constexpr int kWinLen = 200;

  // --- Методы игровой логики ---
  /** @brief Сбрасывает игру в начальное состояние. */
  void ResetGame();
  /** @brief Выполняет один шаг движения змейки, проверяет коллизии и поедание
   * яблок. */
  void MoveSnake();
  /** @brief Проверяет, не сталкивается ли точка со стенами или с телом змейки.
   */
  bool IsCollision(const Point &p) const;
  /** @brief Размещает яблоко в случайной свободной клетке поля. */
  void SpawnApple();
  /** @brief Обновляет счет, уровень и скорость; проверяет и сохраняет рекорд.
   */
  void UpdateScore();

  // --- Методы подготовки данных для View ---
  /** @brief Копирует внутреннее состояние (змея, яблоко) в C-совместимый буфер
   * field. */
  void UpdateViewBuffer();
  /** @brief Собирает и возвращает структуру GameInfo_t для передачи в
   * контроллер. */
  GameInfo_t BuildGameInfo();

  // --- Ввод/Вывод ---
  /** @brief Загружает рекорд из файла. */
  void LoadHighScore();
  /** @brief Сохраняет текущий рекорд в файл. */
  void SaveHighScore();

  // --- Поля класса ---
  /** @brief Путь к файлу с рекордами (может быть переопределен для тестов). */
  std::string score_file_path_;
  /** @brief Текущее состояние конечного автомата (FSM). */
  GameState state_;
  /** @brief Текущее направление движения змейки. */
  Direction dir_;
  /** @brief Следующее направление (запланированное пользователем). */
  Direction next_dir_;
  /** @brief Двусторонняя очередь, хранящая сегменты змейки (голова - front). */
  std::deque<Point> snake_;
  /** @brief Координаты текущего яблока. */
  Point apple_;
  /** @brief Текущий счет. */
  int score_{0};
  /** @brief Максимальный счет. */
  int high_score_{0};
  /** @brief Текущий уровень. */
  int level_{1};
  /** @brief Текущая скорость (задержка тика). */
  int speed_{kInitialSpeed};
  /** @brief Временная метка последнего шага для расчета физики. */
  std::chrono::time_point<std::chrono::steady_clock> last_tick_;
  /** @brief Генератор случайных чисел (Mersenne Twister). */
  std::mt19937 rng_;

  // --- C-API совместимые буферы ---
  /** @brief "Плоский" массив данных для игрового поля. */
  std::vector<int> matrix_data_;
  /** @brief Массив указателей на строки matrix_data_ для C-API (int**). */
  std::vector<int *> matrix_ptrs_;
};

}  // namespace s21

/**
 * @page snake_fsm Диаграмма конечного автомата "Змейки"
 *
 * @dot
 * digraph SnakeFSM {
 *     rankdir=LR;
 *     node [shape=Mrecord, style=filled, fontname=Arial];
 *
 *     START    [label="START", fillcolor="#d1e8ff"];
 *     MOVING   [label="MOVING", fillcolor="#ffffff"];
 *     PAUSE    [label="PAUSE", fillcolor="#fff9c4"];
 *     GAMEOVER [label="GAME OVER", fillcolor="#ffcdd2"];
 *     WIN      [label="WIN", fillcolor="#c8e6c9"];
 *
 *     START -> MOVING [label=" START "];
 *     MOVING -> PAUSE [label=" PAUSE "];
 *     PAUSE -> MOVING [label=" PAUSE "];
 *     MOVING -> GAMEOVER [label=" Столкновение "];
 *     MOVING -> WIN [label=" Длина == 200 "];
 *     GAMEOVER -> MOVING [label=" START (рестарт) "];
 *     WIN -> MOVING [label=" START (рестарт) "];
 *
 *     MOVING   -> START [label=" TERMINATE ", style=dashed, constraint=false];
 *     PAUSE    -> START [label=" TERMINATE ", style=dashed, constraint=false];
 *     GAMEOVER -> START [label=" TERMINATE ", style=dashed, constraint=false];
 *     WIN -> START [label=" TERMINATE ", style=dashed, constraint=false];
 * }
 * @enddot
 */

#endif