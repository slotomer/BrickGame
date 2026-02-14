/**
 * @file
 * @brief Объявляет абстрактный интерфейс контроллера игры.
 */
#ifndef GAME_CONTROLLER_INTERFACE_H
#define GAME_CONTROLLER_INTERFACE_H

#include "common_types.h"

namespace s21 {

/**
 * @class IGameController
 * @brief Абстрактный базовый класс для всех игровых контроллеров.
 *
 * Определяет контракт, которому должны следовать контроллеры, чтобы
 * взаимодействовать с пользовательским интерфейсом.
 */
class IGameController {
 public:
  virtual ~IGameController() = default;

  /**
   * @brief Обрабатывает ввод, полученный от пользователя.
   * @param action Действие пользователя из перечисления UserAction_t.
   * @param hold Флаг, указывающий на удержание клавиши (не во всех играх).
   */
  virtual void UserInput(UserAction_t action, bool hold = false) = 0;

  /**
   * @brief Обновляет внутреннее состояние игры и возвращает данные для
   * отрисовки.
   * @return Структура GameInfo_t с актуальным состоянием.
   */
  virtual GameInfo_t UpdateCurrentState() = 0;
};

}  // namespace s21
#endif