#pragma once

#include <functional>
#include <vector>

#include "monster.hpp"

class Hero;
class MonsterList;

// Практика 14. Три преобразования последовательностей: filter (select),
// map (transform) и reduce (accumulate). Ручных циклов с накопителем здесь
// нет — только алгоритмы стандартной библиотеки.
namespace queries {

// Предикаты — отдельные типы, чтобы их можно было переиспользовать
// и комбинировать, не переписывая.
struct Alive {
    bool operator()(const Monster& monster) const { return monster.alive(); }
};

struct Within {
    const Hero& hero;
    int radius;

    bool operator()(const Monster& monster) const;
};

// Конъюнкция двух предикатов без переписывания каждого из них.
template <typename First, typename Second>
auto both(First first, Second second) {
    return [first, second](const auto& value) { return first(value) && second(value); };
}

// filter: оставить только подходящих.
std::vector<const Monster*> select(const MonsterList& monsters,
                                   std::function<bool(const Monster&)> predicate);

// Готовые выборки из задания.
std::vector<const Monster*> alive(const MonsterList& monsters);
std::vector<const Monster*> near_hero(const MonsterList& monsters, const Hero& hero, int radius);
std::vector<const Monster*> alive_near_hero(const MonsterList& monsters, const Hero& hero,
                                            int radius);

// reduce: свёртка с явным начальным значением.
int total_health(const std::vector<const Monster*>& monsters);
int total_damage(const std::vector<const Monster*>& monsters);

// map: из существ получается список символов для отрисовки.
std::vector<char> symbols(const std::vector<const Monster*>& monsters);

} // namespace queries
