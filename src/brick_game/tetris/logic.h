/**
 * @file
 * @brief Публичный API для управления логикой игры Тетрис.
 * @warning Этот модуль не является реентерабельным из-за использования
 *          глобального состояния.
 */
#ifndef LOGIC_H
#define LOGIC_H

#include "../includes/common_types.h"
#include "../includes/defines.h"

/**
 * @brief Обрабатывает ввод пользователя.
 * @param action Действие, полученное от UI.
 * @param hold Флаг удержания клавиши.
 */
void userInput(UserAction_t action, bool hold);

/**
 * @brief Обновляет игровое состояние и возвращает данные для отрисовки.
 * @return GameInfo_t структура с актуальными данными.
 */
GameInfo_t updateCurrentState();

/**
 * @brief Инициализирует или сбрасывает игру в начальное состояние.
 */
void init_state();

/**
 * @brief Освобождает всю память, выделенную для игры.
 */
void finish_game();

#endif