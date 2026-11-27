#include "map_view.hpp"

#include <iostream>
#include <string>

#include "console.hpp"
#include "hero.hpp"
#include "map.hpp"
#include "monster_list.hpp"

namespace {

// Цвет символа на карте. Пустая строка — цвет по умолчанию.
const char* color_of(char shown) {
    switch (shown) {
    case Map::WALL:
        return "\x1b[90m";          // серые стены
    case Map::GOLD:
        return "\x1b[93m";          // ярко-жёлтое золото
    case Map::POTION:
        return "\x1b[95m";          // пурпурное зелье
    case Map::EXIT:
        return "\x1b[92m";          // зелёный выход
    case '@':
        return "\x1b[1;96m";        // герой — яркий голубой, жирный
    case 'g':
        return "\x1b[91m";          // гоблин — красный
    case 'b':
        return "\x1b[94m";          // мышь — синяя
    case 's':
        return "\x1b[97m";          // скелет — белый
    default:
        return "";                  // пол — как есть
    }
}

} // namespace

void MapView::show(const Map& map, const Hero& hero, const MonsterList& monsters) const {
    const bool colored = console::colors();
    for (int y = 0; y < map.height(); ++y) {
        for (int x = 0; x < map.width(); ++x) {
            char shown = map.tile(x, y);
            int monster = monsters.find(x, y);
            if (monster >= 0) {
                shown = monsters.at(monster).symbol();
            }
            if (hero.x() == x && hero.y() == y) {
                shown = hero.symbol();
            }

            const char* color = colored ? color_of(shown) : "";
            if (color[0] != '\0') {
                std::cout << color << shown << "\x1b[0m";
            } else {
                std::cout << shown;
            }
        }
        std::cout << '\n';
    }
}
