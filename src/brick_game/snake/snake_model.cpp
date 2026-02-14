#include "snake_model.h"

namespace s21 {

const std::string SnakeModel::kDefaultScoreFile = "snake_highscore.txt";

SnakeModel::SnakeModel() : SnakeModel(kDefaultScoreFile) {}

SnakeModel::SnakeModel(std::string filename)
    : score_file_path_(std::move(filename)),
      state_(GameState::Start),
      dir_(Direction::Up),
      next_dir_(Direction::Up),
      apple_({0, 0}),
      rng_(std::random_device{}()) {
  matrix_data_.resize(kWidth * kHeight, 0);
  matrix_ptrs_.resize(kHeight);
  for (int i = 0; i < kHeight; ++i) {
    matrix_ptrs_[i] = &matrix_data_[i * kWidth];
  }

  LoadHighScore();
}

void SnakeModel::ResetGame() {
  score_ = 0;
  level_ = 1;
  speed_ = kInitialSpeed;
  state_ = GameState::Moving;
  dir_ = Direction::Up;
  next_dir_ = Direction::Up;
  last_tick_ = std::chrono::steady_clock::now();

  snake_ = {{kWidth / 2, kHeight / 2},
            {kWidth / 2, kHeight / 2 + 1},
            {kWidth / 2, kHeight / 2 + 2},
            {kWidth / 2, kHeight / 2 + 3}};

  SpawnApple();
}

void SnakeModel::ProcessInput(UserAction_t action) {
  if (action == Terminate) {
    state_ = GameState::Start;
    score_ = 0;
    return;
  }

  switch (state_) {
    case GameState::Start:
    case GameState::GameOver:
    case GameState::Win:
      if (action == Start) ResetGame();
      break;

    case GameState::Pause:
      if (action == Pause) {
        state_ = GameState::Moving;
        last_tick_ = std::chrono::steady_clock::now();
      }
      break;

    case GameState::Moving:
      if (action == Pause) {
        state_ = GameState::Pause;
      } else if (action == Action) {
        MoveSnake();
        last_tick_ = std::chrono::steady_clock::now();
      } else {
        bool opposite = ((dir_ == Direction::Up && action == Down) ||
                         (dir_ == Direction::Down && action == Up) ||
                         (dir_ == Direction::Left && action == Right) ||
                         (dir_ == Direction::Right && action == Left));

        if (!opposite) {
          if (action == Left) next_dir_ = Direction::Left;
          if (action == Right) next_dir_ = Direction::Right;
          if (action == Up) next_dir_ = Direction::Up;
          if (action == Down) next_dir_ = Direction::Down;
        }
      }
      break;
  }
}

GameInfo_t SnakeModel::Update() {
  if (state_ == GameState::Moving) {
    auto now = std::chrono::steady_clock::now();
    if (std::chrono::duration_cast<std::chrono::milliseconds>(now - last_tick_)
            .count() >= speed_) {
      MoveSnake();
      last_tick_ = now;
    }
  }
  return BuildGameInfo();
}

void SnakeModel::MoveSnake() {
  dir_ = next_dir_;
  Point new_head = snake_.front();

  if (dir_ == Direction::Up)
    new_head.y--;
  else if (dir_ == Direction::Down)
    new_head.y++;
  else if (dir_ == Direction::Left)
    new_head.x--;
  else if (dir_ == Direction::Right)
    new_head.x++;

  if (IsCollision(new_head)) {
    state_ = GameState::GameOver;
    return;
  }

  snake_.push_front(new_head);
  if (new_head == apple_) {
    UpdateScore();
    // Проверка победы (WinLen)
    if (snake_.size() >= static_cast<size_t>(kWinLen)) {
      state_ = GameState::Win;
    } else {
      SpawnApple();
    }
  } else {
    snake_.pop_back();
  }
}

bool SnakeModel::IsCollision(const Point& p) const {
  if (p.x < 0 || p.x >= kWidth || p.y < 0 || p.y >= kHeight) return true;

  return std::any_of(snake_.begin(), snake_.end(),
                     [&p](const Point& s) { return s == p; });
}

void SnakeModel::SpawnApple() {
  std::vector<Point> free_cells;
  free_cells.reserve(kWidth * kHeight);

  // Заполняем список всеми возможными точками
  for (int y = 0; y < kHeight; ++y) {
    for (int x = 0; x < kWidth; ++x) {
      free_cells.push_back({x, y});
    }
  }

  // Удаляем занятые змейкой клетки
  free_cells.erase(
      std::remove_if(free_cells.begin(), free_cells.end(),
                     [this](const Point& p) {
                       return std::any_of(
                           snake_.begin(), snake_.end(),
                           [&p](const Point& s) { return s == p; });
                     }),
      free_cells.end());

  // Если свободные места есть — ставим яблоко.
  // Если нет — ничего не делаем, игру завершит вызывающий метод (MoveSnake).
  if (!free_cells.empty()) {
    std::uniform_int_distribution<int> dist(0, free_cells.size() - 1);
    apple_ = free_cells[dist(rng_)];
  }
}

void SnakeModel::UpdateScore() {
  score_++;
  if (score_ > high_score_) {
    high_score_ = score_;
    SaveHighScore();
  }
  level_ = (score_ / kScoreToLvl) + 1;
  if (level_ > kMaxLevel) level_ = kMaxLevel;

  speed_ = kInitialSpeed - ((level_ - 1) * 30);
  if (speed_ < 100) speed_ = 100;
}

// BACKDOOR for Testing
void SnakeModel::CheatGame(int score_bonus) {
  if (state_ != GameState::Moving) return;
  for (int i = 0; i < score_bonus; ++i) {
    snake_.push_back(snake_.back());
    UpdateScore();  // Обновляем очки и левел

    // Если уже выиграли, прекращаем
    if (snake_.size() >= static_cast<size_t>(kWinLen)) {
      state_ = GameState::Win;
      return;
    }
  }
}

void SnakeModel::UpdateViewBuffer() {
  std::fill(matrix_data_.begin(), matrix_data_.end(), 0);

  if (state_ == GameState::Start) return;

  matrix_data_[apple_.y * kWidth + apple_.x] = 2;
  for (const auto& s : snake_) {
    matrix_data_[s.y * kWidth + s.x] = 1;
  }
}

GameInfo_t SnakeModel::BuildGameInfo() {
  UpdateViewBuffer();
  GameInfo_t info{};
  info.field = matrix_ptrs_.data();
  info.score = score_;
  info.high_score = high_score_;
  info.level = level_;
  info.pause = (state_ == GameState::Pause);

  if (state_ == GameState::Win)
    info.speed = -1;
  else if (state_ == GameState::GameOver)
    info.speed = 0;
  else
    info.speed = speed_;

  return info;
}

void SnakeModel::LoadHighScore() {
  std::ifstream f(score_file_path_);
  if (f.is_open()) f >> high_score_;
}

void SnakeModel::SaveHighScore() {
  std::ofstream f(score_file_path_);
  if (f.is_open()) f << high_score_;
}

}  // namespace s21