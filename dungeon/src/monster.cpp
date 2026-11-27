#include "monster.hpp"

#include <cstdlib>
#include <stdexcept>
#include <utility>

#include "game.hpp"
#include "move_rule.hpp"

int Monster::created_count_ = 0;

Monster::Monster(int x, int y, int hp_max, int attack, MoveRule rule, std::string rule_name)
    : Creature(x, y, hp_max), attack_(attack), rule_(std::move(rule)),
      rule_name_(std::move(rule_name)) {
    if (attack <= 0) {
        throw std::invalid_argument("урон монстра должен быть положительным");
    }
    if (!rule_) {
        throw std::invalid_argument("правило хода не может быть пустым");
    }
    ++created_count_;
}

void Monster::set_rule(MoveRule rule, std::string rule_name) {
    if (!rule) {
        throw std::invalid_argument("правило хода не может быть пустым");
    }
    rule_ = std::move(rule);
    rule_name_ = std::move(rule_name);
}

bool Monster::next_to_hero(const Game& game) const {
    const int dx = std::abs(game.hero().x() - x());
    const int dy = std::abs(game.hero().y() - y());
    return dx + dy == 1;
}

bool Monster::step(const Game& game, Step step) {
    int dx = 0;
    int dy = 0;
    switch (step) {
    case Step::up:
        dy = -1;
        break;
    case Step::down:
        dy = 1;
        break;
    case Step::left:
        dx = -1;
        break;
    case Step::right:
        dx = 1;
        break;
    case Step::stay:
        return false;
    }
    const int nx = x() + dx;
    const int ny = y() + dy;
    if (!game.free_cell(nx, ny)) {
        return false;
    }
    move_to(nx, ny);
    return true;
}

// Ни одного ветвления по виду монстра: всё, что отличает гоблина от мыши,
// лежит в значении rule_. Правило можно подменить во время игры — поведение
// меняется, а класс остаётся тем же.
void Monster::act(Game& game) {
    if (next_to_hero(game)) {
        game.hit_hero(*this);
        return;
    }
    step(game, rule_(*this, game));
}

Goblin::Goblin(int x, int y)
    : Monster(x, y, HP, ATTACK, rules::toward_hero(), "toward") {
}

Bat::Bat(int x, int y)
    : Monster(x, y, HP, ATTACK, rules::random_walk(), "random") {
}

Skeleton::Skeleton(int x, int y)
    : Monster(x, y, HP, ATTACK, rules::stand_still(), "stand") {
}

std::unique_ptr<Monster> make_monster(char symbol, int x, int y) {
    if (symbol == 'g' || symbol == 'M') {
        return std::make_unique<Goblin>(x, y);
    }
    if (symbol == 'b') {
        return std::make_unique<Bat>(x, y);
    }
    if (symbol == 's') {
        return std::make_unique<Skeleton>(x, y);
    }
    return nullptr;
}

char random_monster_symbol() {
    static const char KINDS[3] = { 'g', 'b', 's' };
    return KINDS[std::rand() % 3];
}
