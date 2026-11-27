#pragma once

#include <functional>
#include <string>

class Game;
class Monster;

// Практика 13. Направление шага — значение, а не побочный эффект.
enum class Step { stay, up, down, left, right };

// Правило хода: функция, которая по существу и состоянию игры решает,
// куда шагнуть. Это тип (std::function), поэтому правило можно хранить
// в поле, копировать, подменять во время игры и возвращать из функции.
using MoveRule = std::function<Step(const Monster&, const Game&)>;

// Набор готовых правил. Каждое — лямбда-выражение, созданное при вызове.
namespace rules {

MoveRule toward_hero();      // идти к герою, пока он в пределах видимости
MoveRule away_from_hero();   // уходить от героя
MoveRule stand_still();      // стоять на месте
MoveRule random_walk();      // случайный шаг

// Функция высшего порядка: принимает правило, возвращает новое правило.
// Результат ведёт себя как исходное, но с вероятностью 1/6 шагает случайно.
MoveRule drunken(MoveRule base);

// Правило по имени из команды rule. nullptr, если имени нет.
MoveRule by_name(const std::string& name);

// Имена правил для подсказки в консоли.
const char* const* known_names(int& count);

} // namespace rules
