#include "monster_list.hpp"

#include <algorithm>
#include <iostream>
#include <utility>

#include "game.hpp"
#include "queries.hpp"

namespace {

constexpr int SHOWN = 20;

} // namespace

bool MonsterList::add(std::unique_ptr<Monster> monster) {
    if (!monster || find(monster->x(), monster->y()) >= 0) {
        return false;
    }
    monsters_.push_back(std::move(monster));
    return true;
}

int MonsterList::find(int x, int y) const {
    for (int i = 0; i < count(); ++i) {
        const Monster& monster = at(i);
        if (monster.x() == x && monster.y() == y) {
            return i;
        }
    }
    return -1;
}

std::vector<const Monster*> MonsterList::pointers() const {
    // map: владеющие указатели превращаются в наблюдающие, без копирования
    // самих монстров.
    std::vector<const Monster*> result(monsters_.size());
    std::transform(monsters_.begin(), monsters_.end(), result.begin(),
                   [](const std::unique_ptr<Monster>& monster) { return monster.get(); });
    return result;
}

int MonsterList::hit(int index, int damage) {
    if (index < 0 || index >= count() || damage < 0) {
        return -1;
    }
    Monster& target = *monsters_[static_cast<std::size_t>(index)];
    target.take_damage(damage);
    if (target.alive()) {
        return target.hp();
    }
    monsters_[static_cast<std::size_t>(index)] = std::move(monsters_.back());
    monsters_.pop_back();
    return 0;
}

void MonsterList::act_all(Game& game) {
    for (std::size_t i = 0; i < monsters_.size() && game.hero().alive(); ++i) {
        monsters_[i]->act(game);
    }
}

int MonsterList::set_rule_all(MoveRule rule) {
    // Одно правило копируется в каждого монстра — поведение меняется
    // у всех сразу, классы при этом не трогаются.
    for (std::size_t i = 0; i < monsters_.size(); ++i) {
        monsters_[i]->set_rule(rule);
    }
    return count();
}

void MonsterList::print() const {
    std::cout << "Monsters: " << count() << '\n';
    for (int i = 0; i < count() && i < SHOWN; ++i) {
        const Monster& monster = at(i);
        std::cout << "  " << i + 1 << ". " << monster.name() << " (" << monster.x() << ", "
                  << monster.y() << "), health " << monster.hp() << " / " << monster.hp_max()
                  << '\n';
    }
    if (count() > SHOWN) {
        std::cout << "  ... and " << count() - SHOWN << " more\n";
    }

    // Практика 14: сводка считается выборками, а не ручными циклами.
    const std::vector<const Monster*> living = queries::alive(*this);
    std::cout << "Alive: " << living.size() << ", total health: " << queries::total_health(living)
              << ", total damage per turn: " << queries::total_damage(living) << '\n';

    const std::vector<char> marks = queries::symbols(living);
    std::cout << "Symbols:";
    for (char mark : marks) {
        std::cout << ' ' << mark;
    }
    std::cout << '\n';
    std::cout << "Monsters created since the start: " << Monster::created_count() << '\n';
}
