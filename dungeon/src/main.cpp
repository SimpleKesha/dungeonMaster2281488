#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>   // SetConsoleOutputCP: правильная кодировка в консоли
#endif

#include "game.hpp"

// Практика 12: герой и монстры — наследники абстрактного класса Creature.
// Практика 13: поведение монстра хранится как правило и меняется на ходу.
// Практика 14: сводки считаются выборками (filter, map, reduce).
//
//   ./dungeon                    — спросит размер и построит случайный уровень
//   ./dungeon levels/cave.txt    — уровень из файла
//   ./dungeon demo               — опыты со временем жизни объектов
//
// main только читает строки и передаёт их игре.

namespace {

// Разбирает ответ «ширина высота [зерно]». Возвращает true, если в нём
// два или три числа и ничего лишнего.
bool parse_size(const std::string& line, int& width, int& height, unsigned int& seed) {
    std::istringstream words(line);
    if (!(words >> width >> height)) {
        return false;
    }
    std::string rest;
    if (!(words >> rest)) {
        return true;   // зерна нет: остаётся 1
    }
    std::istringstream seed_word(rest);
    std::string extra;
    return static_cast<bool>(seed_word >> seed) && seed_word.eof() && !(words >> extra);
}

// Строку — в слова.
std::vector<std::string> split(const std::string& line) {
    std::istringstream stream(line);
    std::vector<std::string> words;
    std::string word;
    while (stream >> word) {
        words.push_back(word);
    }
    return words;
}

void play(Game& game) {
    std::cout << '\n';
    game.draw();
    std::cout << "\nЦель: дойти до выхода '>' и ввести down. "
                 "Команда check покажет, где выход.\n";
    std::cout << '\n';
    Game::print_commands();

    bool running = true;
    while (running) {
        std::cout << "\nХод " << game.turns() << " > " << std::flush;
        std::string line;
        if (!std::getline(std::cin, line)) {
            running = false;   // конец ввода
        } else {
            std::vector<std::string> words = split(line);
            if (!words.empty()) {
                // В нижний регистр — только название команды. Аргументы
                // переводятся там, где их сравнивают с ключевыми словами:
                // имя файла уровня менять нельзя.
                for (char& c : words[0]) {
                    if (c >= 'A' && c <= 'Z') {
                        c = static_cast<char>(c - 'A' + 'a');
                    }
                }
                running = game.execute(words);
            }
        }
    }
    std::cout << "\nИгра окончена. Ходов сделано: " << game.turns() << '\n';
}

// Спрашивает размер случайного уровня, пока ответ негоден, строит уровень
// и играет на нём.
int play_random_level() {
    bool played = false;
    bool input_ended = false;
    while (!played && !input_ended) {
        std::cout << "Размер подземелья: ширина и высота, можно добавить зерно\n"
                  << "(ширина " << Map::MIN_SIDE << "-" << Map::MAX_WIDTH
                  << ", высота " << Map::MIN_SIDE << "-" << Map::MAX_HEIGHT
                  << ", например 40 15 7): " << std::flush;
        std::string line;
        int width = 0;
        int height = 0;
        unsigned int seed = 1;
        if (!std::getline(std::cin, line)) {
            input_ended = true;
        } else if (!parse_size(line, width, height, seed)) {
            std::cout << "Нужно два или три числа через пробел.\n\n";
        } else {
            try {
                Game game(width, height, seed);
                play(game);
                played = true;
            } catch (const std::exception&) {
                // invalid_argument — неверный размер, runtime_error — проходимый
                // уровень не получился. Для игрока это одно и то же.
                std::cout << "Уровень не построен: неверный размер.\n\n";
            }
        }
    }
    if (input_ended) {
        std::cout << "\nДо встречи.\n";
    }
    return 0;
}

// Уровень из файла. Ошибка файла, заданного при запуске, — ошибка запуска.
int play_level_file(const char* path) {
    try {
        Game game(path);
        play(game);
    } catch (const LevelError& error) {
        std::cerr << "Уровень " << path << " не загружен: " << error.what() << ".\n";
        std::cout << "\nДо встречи.\n";
        return 1;
    }
    return 0;
}

// Опыт 7: попытки нарушить инварианты открытыми вызовами.
void try_to_break() {
    std::cout << "7. Попытки нарушить инварианты снаружи:\n";
    try {
        Hero broken(1, 1, -5);
        std::cout << "  герой со здоровьем -5 создан — инвариант нарушен!\n";
    } catch (const std::invalid_argument& error) {
        std::cout << "  Hero(1, 1, -5): отвергнуто — " << error.what() << '\n';
    }

    Hero hero(1, 1, 20);
    hero.take_damage(-100);   // лечение через отрицательный урон
    std::cout << "  take_damage(-100): здоровье " << hero.hp() << " / " << hero.hp_max()
              << '\n';
    hero.take_damage(1000);
    std::cout << "  take_damage(1000): здоровье " << hero.hp() << ", не отрицательное\n";
    try {
        hero.set_state(40, true);
        std::cout << "  состояние 40 установлено — инвариант нарушен!\n";
    } catch (const std::out_of_range& error) {
        std::cout << "  set_state(40): отвергнуто — " << error.what() << '\n';
    }

    Map map(8, 6);
    std::cout << "  set_tile с 'X': " << (map.set_tile(3, 3, 'X') ? "выполнено" : "отвергнуто")
              << '\n';
    std::cout << "  стена на стартовой клетке: "
              << (map.set_tile(map.start_x(), map.start_y(), Map::WALL) ? "выполнено"
                                                                        : "отвергнуто")
              << '\n';
    std::cout << "  поставить героя в стену по краю: "
              << (hero.place_at(map, 0, 0) ? "выполнено" : "отвергнуто") << '\n';

    MonsterList monsters;
    const int before = Monster::created_count();
    monsters.add(make_monster('g', 2, 2));
    std::cout << "  второй монстр в той же клетке: "
              << (monsters.add(make_monster('s', 2, 2)) ? "добавлен" : "отвергнут") << '\n';
    std::cout << "  монстр неизвестного вида 'z': "
              << (monsters.add(make_monster('z', 3, 3)) ? "добавлен" : "отвергнут") << '\n';
    std::cout << "  удар с уроном 100: осталось здоровья " << monsters.hit(0, 100)
              << ", монстров в списке " << monsters.count() << '\n';
    std::cout << "  создано монстров в этом опыте: " << Monster::created_count() - before
              << ", всего с начала: " << Monster::created_count() << '\n';
}

// Летучая мышь, которая сообщает о своём создании и разрушении.
// Нужна только опыту 8: по её сообщениям видно, какие деструкторы вызваны.
class TracedBat : public Bat {
public:
    TracedBat(int x, int y)
        : Bat(x, y) {
        std::cout << "  TracedBat создана\n";
    }

    ~TracedBat() override {
        std::cout << "  ~TracedBat: сработал деструктор наследника\n";
    }
};

// Опыт 8: полиморфизм. Существа разных видов в одном векторе указателей
// на базовый класс; один цикл, ни одной проверки вида.
void polymorphism() {
    std::cout << "8. Существа разных видов в одном векторе указателей на базу:\n";
    const int before = Creature::live_count();
    {
        std::vector<std::unique_ptr<Creature>> creatures;
        creatures.push_back(std::make_unique<Hero>(1, 1));
        creatures.push_back(std::make_unique<Goblin>(2, 1));
        creatures.push_back(std::make_unique<Skeleton>(3, 1));
        creatures.push_back(std::make_unique<TracedBat>(4, 1));
        for (const std::unique_ptr<Creature>& creature : creatures) {
            std::cout << "  '" << creature->symbol() << "' " << creature->name()
                      << ", здоровье " << creature->hp() << '\n';
        }
        std::cout << "  живых существ: " << Creature::live_count() - before << '\n';
        std::cout << "  удаляем мышь через указатель на Creature:\n";
        creatures.pop_back();
        std::cout << "  живых существ: " << Creature::live_count() - before << '\n';
    }   // деструкторы unique_ptr удаляют остальных
    std::cout << "  после блока: " << Creature::live_count() - before << '\n';
}

// Опыты со временем жизни. Map::set_trace включает сообщения из конструкторов,
// деструктора и перемещений карты.
void demo() {
    Map::set_trace(true);

    std::cout << "1. Объект на стеке уничтожается при выходе из блока:\n";
    {
        Map map(8, 6);
        std::cout << "  внутри блока карт: " << Map::live_count() << '\n';
    }   // здесь вызывается деструктор map
    std::cout << "  после блока карт: " << Map::live_count() << "\n\n";

    std::cout << "2. Два объекта в одном блоке: создаются по порядку,\n";
    std::cout << "   уничтожаются в обратном — последний созданный первым:\n";
    {
        Map first(6, 5);
        Map second(7, 5);
    }
    std::cout << '\n';

    std::cout << "3. Объект в куче живёт, пока его не удалят явно:\n";
    Map* heap = nullptr;
    {
        heap = new Map(10, 5);
    }
    std::cout << "  блок закончился, а карта в куче жива: карт " << Map::live_count()
              << '\n';
    delete heap;
    heap = nullptr;
    std::cout << "  после delete карт: " << Map::live_count() << "\n\n";

    std::cout << "4. Уровни из файлов. При ошибке объект не создаётся и память не теряется:\n";
    const char* const files[] = {
        "levels/cave.txt", "levels/windows.txt", "levels/empty.txt", "levels/ragged.txt",
        "levels/nohero.txt", "levels/badchar.txt", "levels/small.txt", "levels/wide.txt",
        "levels/missing.txt"
    };
    for (const char* path : files) {
        try {
            MonsterList monsters;
            Map map(path, monsters);
            std::cout << "    " << map.width() << " x " << map.height() << ", старт ("
                      << map.start_x() << ", " << map.start_y() << "), монстров "
                      << monsters.count() << '\n';
        } catch (const LevelError& error) {
            std::cout << "  " << path << ": " << error.what() << '\n';
        }
    }
    std::cout << "  карт после всех попыток: " << Map::live_count() << "\n\n";

    std::cout << "5. Перемещение: клетки меняют владельца, копирования нет:\n";
    {
        Map first(6, 5);
        Map second = std::move(first);   // перемещающий конструктор
        std::cout << "  источник после перемещения: " << first.width() << " x "
                  << first.height() << ", карт: " << Map::live_count() << '\n';
        Map third(7, 5);
        third = std::move(second);       // перемещающее присваивание: 7x5 освобождается
        std::cout << "  после присваивания карт: " << Map::live_count() << '\n';
    }
    std::cout << "  после блока карт: " << Map::live_count() << "\n\n";

    std::cout << "6. Герой: конструктор по умолчанию и конструктор с параметрами:\n";
    Hero by_default;
    Hero custom(3, 4, 50);
    by_default.print_status();
    custom.print_status();

    Map::set_trace(false);
    std::cout << '\n';
    try_to_break();
    std::cout << '\n';
    polymorphism();
}

} // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    // Исходники в UTF-8, поэтому и консоль переводим в UTF-8.
    SetConsoleOutputCP(CP_UTF8);
#endif
    if (argc > 2) {
        std::cerr << "Использование: " << argv[0] << " [файл уровня | demo]\n";
        return 1;
    }
    if (argc == 2 && std::string(argv[1]) == "demo") {
        demo();
        std::cout << "\nКонец демонстрации, карт: " << Map::live_count() << '\n';
        return 0;
    }
    std::cout << "Добро пожаловать в подземелье!\n\n";
    if (argc == 2) {
        return play_level_file(argv[1]);
    }
    return play_random_level();
}
