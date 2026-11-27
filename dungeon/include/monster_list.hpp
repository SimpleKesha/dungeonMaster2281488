#pragma once

#include <memory>
#include <vector>

#include "monster.hpp"

class Game;

// Список монстров уровня — владеет ими через unique_ptr.
//
// Инвариант: пустых указателей нет, все монстры в разных клетках.
class MonsterList {
public:
    void clear() { monsters_.clear(); }

    bool add(std::unique_ptr<Monster> monster);

    int find(int x, int y) const;

    int count() const { return static_cast<int>(monsters_.size()); }

    const Monster& at(int index) const { return *monsters_[static_cast<std::size_t>(index)]; }

    // Указатели на всех монстров: по ним работают выборки практики 14.
    std::vector<const Monster*> pointers() const;

    int hit(int index, int damage);

    void act_all(Game& game);

    // Загрузка сохранения: выставить монстру здоровье и правило по имени.
    // Неверный номер, здоровье или правило — false, монстр не меняется.
    bool restore(int index, int hp, MoveRule rule, const std::string& rule_name);

    // Практика 13: подменить правило хода у всех монстров сразу.
    // Возвращает, скольким монстрам правило назначено.
    int set_rule_all(MoveRule rule, const std::string& rule_name);

    void print() const;

private:
    std::vector<std::unique_ptr<Monster>> monsters_;
};
