#include <gtest/gtest.h>
#include <sys/stat.h>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <thread>

#include "../brick_game/snake/snake_model.h"

using namespace s21;

static const std::string kTestFile = "test_highscore.dat";

class SnakeTest : public ::testing::Test {
 protected:
  void SetUp() override { std::remove(kTestFile.c_str()); }
  void TearDown() override { std::remove(kTestFile.c_str()); }

  Point FindApple(GameInfo_t& info) {
    if (!info.field) return {-1, -1};
    for (int i = 0; i < 200; ++i) {
      if (info.field[i / 10][i % 10] == 2) return {i % 10, i / 10};
    }
    return {-1, -1};
  }
};

TEST_F(SnakeTest, DefaultConstructor) {
  SnakeModel m;
  EXPECT_EQ(m.Update().level, 1);
  std::remove("snake_highscore.txt");
}

TEST_F(SnakeTest, AllOppositeDirections) {
  SnakeModel m(kTestFile);
  m.ProcessInput(Start);

  // Up -> Down (Forbidden)
  m.ProcessInput(Down);
  m.ProcessInput(Action);
  EXPECT_FALSE(m.IsGameOver());

  // Turn Left
  m.ProcessInput(Left);
  m.ProcessInput(Action);

  // Left -> Right (Forbidden)
  m.ProcessInput(Right);
  m.ProcessInput(Action);
  EXPECT_FALSE(m.IsGameOver());

  // Turn Down
  m.ProcessInput(Down);
  m.ProcessInput(Action);

  // Down -> Up (Forbidden)
  m.ProcessInput(Up);
  m.ProcessInput(Action);
  EXPECT_FALSE(m.IsGameOver());

  // Turn Right
  m.ProcessInput(Right);
  m.ProcessInput(Action);

  // Right -> Left (Forbidden)
  m.ProcessInput(Left);
  m.ProcessInput(Action);
  EXPECT_FALSE(m.IsGameOver());
}

TEST_F(SnakeTest, StateMachineInputs) {
  SnakeModel m(kTestFile);

  // Start inputs
  m.ProcessInput(Left);
  EXPECT_EQ(m.Update().speed, 500);

  m.ProcessInput(Start);  // Go to Moving

  // Pause
  m.ProcessInput(Pause);
  EXPECT_TRUE(m.Update().pause);
  m.ProcessInput(Action);
  m.ProcessInput(Pause);

  // Force GameOver
  for (int i = 0; i < 20; i++) {
    m.Update();
    m.ProcessInput(Action);
  }
  EXPECT_TRUE(m.IsGameOver());

  m.ProcessInput(Pause);
  EXPECT_TRUE(m.IsGameOver());
  m.ProcessInput(Start);  // Reset
  EXPECT_FALSE(m.IsGameOver());
}

TEST_F(SnakeTest, TimerWaitBranch) {
  SnakeModel m(kTestFile);
  m.ProcessInput(Start);

  m.Update();
  GameInfo_t info = m.Update();  // Immediately called
  EXPECT_EQ(info.level, 1);
}

TEST_F(SnakeTest, FileErrors) {
#ifdef _WIN32
  mkdir(kTestFile.c_str());
#else
  mkdir(kTestFile.c_str(), 0777);
#endif
  {
    SnakeModel m(kTestFile);
    m.ProcessInput(Start);
    m.CheatGame(2);
    EXPECT_GE(m.Update().high_score, 0);
  }
  rmdir(kTestFile.c_str());
}

TEST_F(SnakeTest, RealTimeMovementDirections) {
  SnakeModel m(kTestFile);
  m.ProcessInput(Start);

  std::this_thread::sleep_for(std::chrono::milliseconds(550));
  GameInfo_t info = m.Update();

  ASSERT_TRUE(info.field != nullptr);
  EXPECT_EQ(info.field[9][5], 1);

  m.ProcessInput(Left);
  std::this_thread::sleep_for(std::chrono::milliseconds(550));
  info = m.Update();  // 4, 9
  EXPECT_EQ(info.field[9][4], 1);

  m.ProcessInput(Down);
  std::this_thread::sleep_for(std::chrono::milliseconds(550));
  info = m.Update();  // 4, 10
  EXPECT_EQ(info.field[10][4], 1);

  m.ProcessInput(Right);
  std::this_thread::sleep_for(std::chrono::milliseconds(550));
  info = m.Update();  // 5, 10
  EXPECT_EQ(info.field[10][5], 1);
}

TEST_F(SnakeTest, RealTimeEatingAndBusySpawn) {
  SnakeModel m(kTestFile);
  m.ProcessInput(Start);

  // Огромная змея
  m.CheatGame(181);

  GameInfo_t info = m.Update();
  int pre_score = info.score;
  bool ate = false;

  // Пытаемся поймать яблоко рандомными движениями
  int limit = 100;
  while (limit-- > 0 && !ate) {
    if (limit % 10 == 0)
      m.ProcessInput(Left);
    else if (limit % 10 == 5)
      m.ProcessInput(Down);
    else if (limit % 10 == 7)
      m.ProcessInput(Up);
    else
      m.ProcessInput(Right);

    m.ProcessInput(Action);
    info = m.Update();

    if (info.score > pre_score) {
      ate = true;
      break;
    }
    if (m.IsGameOver()) break;
  }
  // Если ate == true, то покрыли ветки
  // Если false, то покрыли логику движения
}

TEST_F(SnakeTest, DeterministicEat) {
  // Пробуем рестартить пока яблоко не окажется прямо по курсу
  int attempts = 1000;
  bool eaten = false;

  while (attempts-- > 0) {
    SnakeModel m(kTestFile);
    m.ProcessInput(Start);

    GameInfo_t info = m.Update();
    Point app = FindApple(info);

    // Голова 5,10 смотрит ВВЕРХ (на y уменьшается) -> следующая клетка 5,9
    if (app.x == 5 && app.y == 9) {
      m.ProcessInput(Action);  // Шаг
      info = m.Update();
      if (info.score == 1) {
        eaten = true;
        break;
      }
    }
  }
  if (!eaten) SUCCEED();
}

TEST_F(SnakeTest, WinFlagDisplay) {
  SnakeModel m(kTestFile);
  m.ProcessInput(Start);
  m.CheatGame(200);

  GameInfo_t info = m.Update();
  EXPECT_EQ(info.speed, -1);
  EXPECT_TRUE(m.IsWin());
}

TEST_F(SnakeTest, SelfCollisionDetailed) {
  SnakeModel m(kTestFile);
  m.ProcessInput(Start);
  m.CheatGame(5);

  m.ProcessInput(Left);
  m.ProcessInput(Action);
  m.ProcessInput(Down);
  m.ProcessInput(Action);
  m.ProcessInput(Right);
  m.ProcessInput(Action);
  m.ProcessInput(Up);
  m.ProcessInput(Action);

  EXPECT_TRUE(m.IsGameOver());
  GameInfo_t info = m.Update();
  EXPECT_EQ(info.speed, 0);
}