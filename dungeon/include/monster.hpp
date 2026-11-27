#pragma once

#include <memory>
#include <string>

#include "creature.hpp"
#include "move_rule.hpp"

// Практика 13. Монстр больше не решает, куда идти, своим классом: он хранит
// правило хода. Поэтому Goblin, Bat и Skeleton отличаются значениями полей,
// а метод act у всех один.
class Monster : public Creature {
public:
    // Единственная реализация хода на все виды: вплотную — удар,
    // иначе — шаг по правилу.
    void act(Game& game) override;

    int attack() const { return attack_; }

    const MoveRule& rule() const { return rule_; }
    // Имя правила нужно сохранению: std::function в файл не запишешь,
    // а имя потом превращается обратно в правило через rules::by_name.
    const std::string& rule_name() const { return rule_name_; }
    // Пустое правило — std::invalid_argument: монстр без поведения не монстр.
    void set_rule(MoveRule rule, std::string rule_name);

    // Сколько монстров создано с начала работы программы.
    static int created_count() { return created_count_; }

protected:
    Monster(int x, int y, int hp_max, int attack, MoveRule rule, std::string rule_name);

    // Стоит ли монстр вплотную к герою.
    bool next_to_hero(const Game& game) const;

    // Шаг в направлении step, если клетка свободна.
    bool step(const Game& game, Step step);

private:
    int attack_;
    MoveRule rule_;
    std::string rule_name_;

    static int created_count_;
};

// Виды отличаются только значениями по умолчанию: здоровье, урон, символ
// и стартовое правило хода.
class Goblin : public Monster {
public:
    static constexpr int HP = 8;
    static constexpr int ATTACK = 3;

    explicit Goblin(int x, int y);
    char symbol() const override { return 'g'; }
    const char* name() const override { return "гоблин"; }
};

class Bat : public Monster {
public:
    static constexpr int HP = 4;
    static constexpr int ATTACK = 1;

    explicit Bat(int x, int y);
    char symbol() const override { return 'b'; }
    const char* name() const override { return "летучая мышь"; }
};

class Skeleton : public Monster {
public:
    static constexpr int HP = 12;
    static constexpr int ATTACK = 4;

    explicit Skeleton(int x, int y);
    char symbol() const override { return 's'; }
    const char* name() const override { return "скелет"; }
};

std::unique_ptr<Monster> make_monster(char symbol, int x, int y);

char random_monster_symbol();
