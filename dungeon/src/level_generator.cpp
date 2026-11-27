#include "level_generator.hpp"

#include <cstdlib>

bool LevelGenerator::generate(Map& map, unsigned int seed) {
    bool built = false;
    for (int attempt = 0; attempt < ATTEMPTS && !built; ++attempt) {
        map.clear();   // каждая попытка — с чистой комнаты
        fill(map, seed + static_cast<unsigned int>(attempt));
        built = search_.run(map, 1, 1);
    }
    return built;
}

void LevelGenerator::fill(Map& map, unsigned int seed) const {
    // Генератор тот же, что в версии на C: srand и rand, и случайные числа
    // берутся в том же порядке. Каждое — отдельной инструкцией: порядок
    // вычисления аргументов не определён, и с rand() прямо в аргументах
    // уровень зависел бы от компилятора.
    std::srand(seed);
    int width = map.width();
    int height = map.height();
    int walls = width * height / 25;
    for (int i = 0; i < walls; ++i) {
        int sx = 1 + std::rand() % (width - 2);
        int sy = 1 + std::rand() % (height - 2);
        int length = 2 + std::rand() % 6;
        bool horizontal = std::rand() % 2 != 0;
        for (int k = 0; k < length; ++k) {
            int wx = horizontal ? sx + k : sx;
            int wy = horizontal ? sy : sy + k;
            if (wx > 2 || wy > 2) {   // угол со стартом не застраиваем
                map.set_tile(wx, wy, Map::WALL);
            }
        }
    }
    int piles = width * height / 60 + 1;
    for (int i = 0; i < piles; ++i) {
        int gx = 1 + std::rand() % (width - 2);
        int gy = 1 + std::rand() % (height - 2);
        if (map.tile(gx, gy) == Map::FLOOR) {
            map.set_tile(gx, gy, Map::GOLD);
        }
    }
    // Лут: зелья на полу. Чем больше этаж, тем больше зелий.
    int potions = width * height / 120 + 1;
    for (int i = 0; i < potions; ++i) {
        int px = 1 + std::rand() % (width - 2);
        int py = 1 + std::rand() % (height - 2);
        if (map.tile(px, py) == Map::FLOOR) {
            map.set_tile(px, py, Map::POTION);
        }
    }
    // Выход — у правой или нижней стены, подальше от угла появления героя.
    // Так игроку всегда нужно идти через весь этаж, а не топтаться на месте.
    bool placed_exit = false;
    for (int attempt = 0; attempt < 60 && !placed_exit; ++attempt) {
        int ex = 0;
        int ey = 0;
        if (std::rand() % 2 == 0) {
            ex = width - 2;                       // правая кромка
            ey = 1 + std::rand() % (height - 2);
        } else {
            ex = 1 + std::rand() % (width - 2);   // нижняя кромка
            ey = height - 2;
        }
        // Не ближе трёх шагов от старта (1, 1) и только на свободный пол.
        if (std::abs(ex - 1) + std::abs(ey - 1) < 3 || map.tile(ex, ey) != Map::FLOOR) {
            continue;
        }
        placed_exit = map.set_tile(ex, ey, Map::EXIT);
    }
    // Не получилось случайно — перебираем кромки по порядку.
    for (int y = 1; y <= height - 2 && !placed_exit; ++y) {
        if (std::abs(width - 3) + std::abs(y - 1) >= 3
            && map.tile(width - 2, y) == Map::FLOOR) {
            placed_exit = map.set_tile(width - 2, y, Map::EXIT);
        }
    }
    for (int x = 1; x <= width - 2 && !placed_exit; ++x) {
        if (std::abs(x - 1) + std::abs(height - 3) >= 3
            && map.tile(x, height - 2) == Map::FLOOR) {
            placed_exit = map.set_tile(x, height - 2, Map::EXIT);
        }
    }
    if (!placed_exit) {
        map.set_tile(width - 2, height - 2, Map::EXIT);
    }
}
