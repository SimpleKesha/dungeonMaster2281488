#include "queries.hpp"

#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <numeric>
#include <utility>

#include "hero.hpp"
#include "monster_list.hpp"

namespace {

// Предикат над существом превращается в предикат над указателем на него:
// алгоритмы работают со списком указателей, а условие пишется по существу.
std::function<bool(const Monster*)> over_pointers(std::function<bool(const Monster&)> predicate) {
    return [predicate](const Monster* monster) { return predicate(*monster); };
}

} // namespace

namespace queries {

bool Within::operator()(const Monster& monster) const {
    const int dx = std::abs(monster.x() - hero.x());
    const int dy = std::abs(monster.y() - hero.y());
    return dx + dy <= radius;
}

std::vector<const Monster*> select(const MonsterList& monsters,
                                   std::function<bool(const Monster&)> predicate) {
    const std::vector<const Monster*> all = monsters.pointers();
    std::vector<const Monster*> result;
    // filter: copy_if копирует в результат только подходящие элементы.
    std::copy_if(all.begin(), all.end(), std::back_inserter(result),
                 over_pointers(std::move(predicate)));
    return result;
}

std::vector<const Monster*> alive(const MonsterList& monsters) {
    return select(monsters, Alive{});
}

std::vector<const Monster*> near_hero(const MonsterList& monsters, const Hero& hero, int radius) {
    return select(monsters, Within{ hero, radius });
}

std::vector<const Monster*> alive_near_hero(const MonsterList& monsters, const Hero& hero,
                                            int radius) {
    // Два предиката комбинируются функцией both, условия не дублируются.
    return select(monsters, both(Alive{}, Within{ hero, radius }));
}

int total_health(const std::vector<const Monster*>& monsters) {
    // reduce: accumulate с явным начальным значением и двухместной функцией.
    return std::accumulate(monsters.begin(), monsters.end(), 0,
                           [](int sum, const Monster* monster) { return sum + monster->hp(); });
}

int total_damage(const std::vector<const Monster*>& monsters) {
    return std::accumulate(monsters.begin(), monsters.end(), 0,
                           [](int sum, const Monster* monster) { return sum + monster->attack(); });
}

std::vector<char> symbols(const std::vector<const Monster*>& monsters) {
    // map: исходный список не меняется, результат — новый вектор символов.
    std::vector<char> result;
    result.reserve(monsters.size());
    std::transform(monsters.begin(), monsters.end(), std::back_inserter(result),
                   [](const Monster* monster) { return monster->symbol(); });
    return result;
}

} // namespace queries
