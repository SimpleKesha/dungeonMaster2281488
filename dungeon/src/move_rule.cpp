#include "move_rule.hpp"

#include <cstdlib>

#include "game.hpp"
#include "hero.hpp"
#include "monster.hpp"

namespace {

// Гоблин видит героя на 8 клеток — это свойство правила «идти к герою»,
// а не отдельного вида монстра.
constexpr int SIGHT = 8;

Step step_x(int dx) {
    if (dx > 0) {
        return Step::right;
    }
    if (dx < 0) {
        return Step::left;
    }
    return Step::stay;
}

Step step_y(int dy) {
    if (dy > 0) {
        return Step::down;
    }
    if (dy < 0) {
        return Step::up;
    }
    return Step::stay;
}

Step random_step() {
    switch (std::rand() % 4) {
    case 0:
        return Step::up;
    case 1:
        return Step::down;
    case 2:
        return Step::left;
    default:
        return Step::right;
    }
}

} // namespace

namespace rules {

MoveRule toward_hero() {
    return [](const Monster& self, const Game& game) -> Step {
        const int dx = game.hero().x() - self.x();
        const int dy = game.hero().y() - self.y();
        if (std::abs(dx) + std::abs(dy) > SIGHT) {
            return Step::stay;
        }
        // Сначала сокращаем большее расстояние, как в версии практики 12.
        if (std::abs(dx) >= std::abs(dy)) {
            const Step horizontal = step_x(dx);
            return horizontal != Step::stay ? horizontal : step_y(dy);
        }
        const Step vertical = step_y(dy);
        return vertical != Step::stay ? vertical : step_x(dx);
    };
}

MoveRule away_from_hero() {
    return [](const Monster& self, const Game& game) -> Step {
        const int dx = self.x() - game.hero().x();
        const int dy = self.y() - game.hero().y();
        if (std::abs(dx) >= std::abs(dy)) {
            const Step horizontal = step_x(dx);
            return horizontal != Step::stay ? horizontal : step_y(dy);
        }
        const Step vertical = step_y(dy);
        return vertical != Step::stay ? vertical : step_x(dx);
    };
}

MoveRule stand_still() {
    return [](const Monster&, const Game&) -> Step { return Step::stay; };
}

MoveRule random_walk() {
    return [](const Monster&, const Game&) -> Step { return random_step(); };
}

// Практика 13, пункт 5: функция высшего порядка.
// Её аргумент — функция (правило) и результат — тоже функция. Исходное
// правило не вызывается здесь: оно захватывается по значению внутрь новой
// лямбды и вызывается позже, когда новое правило вызовут. Поэтому из любого
// правила получается «пьяное», не меняя готовых правил и не добавляя
// ветвлений по видам в код хода.
MoveRule drunken(MoveRule base) {
    return [base](const Monster& self, const Game& game) -> Step {
        if (std::rand() % 6 == 0) {
            return random_step();
        }
        return base(self, game);
    };
}

MoveRule by_name(const std::string& name) {
    if (name == "toward" || name == "to") {
        return toward_hero();
    }
    if (name == "away" || name == "from") {
        return away_from_hero();
    }
    if (name == "stand" || name == "stay") {
        return stand_still();
    }
    if (name == "random") {
        return random_walk();
    }
    if (name == "drunken") {
        return drunken(toward_hero());
    }
    return nullptr;
}

const char* const* known_names(int& count) {
    static const char* const NAMES[] = { "toward", "away", "stand", "random", "drunken" };
    count = static_cast<int>(sizeof(NAMES) / sizeof(NAMES[0]));
    return NAMES;
}

} // namespace rules
