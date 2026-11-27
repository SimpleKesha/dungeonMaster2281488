#include "game.hpp"

#include <climits>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <utility>

#include "move_rule.hpp"
#include "queries.hpp"
#include "console.hpp"

namespace {

// Строка справки: имя команды цветом, описание обычным.
void command_line(const char* name, const char* description) {
    std::cout << "  " << console::cyan() << name << console::reset() << " - "
              << description << '\n';
}

// Переводит слово в нижний регистр на месте. Только латиница: русские
// буквы в UTF-8 занимают по два байта, и побайтовый перевод их испортил бы.
void to_lower(std::string& word) {
    for (char& c : word) {
        if (c >= 'A' && c <= 'Z') {
            c = static_cast<char>(c - 'A' + 'a');
        }
    }
}

// Совпадает ли слово с полным названием команды или с сокращением.
bool is_command(const std::string& word, const char* full, const char* abbreviation) {
    return word == full || (abbreviation != nullptr && word == abbreviation);
}

bool direction_from_word(const std::string& word, Hero::Direction& out) {
    if (is_command(word, "north", "n")) {
        out = Hero::Direction::north;
        return true;
    }
    if (is_command(word, "south", "s")) {
        out = Hero::Direction::south;
        return true;
    }
    if (is_command(word, "east", "e")) {
        out = Hero::Direction::east;
        return true;
    }
    if (is_command(word, "west", "w")) {
        out = Hero::Direction::west;
        return true;
    }
    return false;
}

// Направление по цифре цифровой клавиатуры: 8 — вверх, 2 — вниз,
// 4 — влево, 6 — вправо.
bool direction_from_number(const std::string& word, Hero::Direction& out) {
    if (word == "8") {
        out = Hero::Direction::north;
        return true;
    }
    if (word == "2") {
        out = Hero::Direction::south;
        return true;
    }
    if (word == "4") {
        out = Hero::Direction::west;
        return true;
    }
    if (word == "6") {
        out = Hero::Direction::east;
        return true;
    }
    return false;
}

bool direction_argument(std::string* word, const char* command, Hero::Direction& out) {
    if (word == nullptr) {
        std::cout << "Куда? Пример: " << command << " north, или " << command << " 8\n";
        return false;
    }
    to_lower(*word);
    if (direction_from_word(*word, out) || direction_from_number(*word, out)) {
        return true;
    }
    std::cout << "Неизвестное направление: " << *word
              << ". Известны: north, south, east, west, а также 8 - вверх,\n"
              << "2 - вниз, 4 - влево, 6 - вправо.\n";
    return false;
}

// Неотрицательное число из слова по цифрам. При ошибке печатает сообщение.
bool number_argument(const std::string* word, const char* example, int& out) {
    const char* error = nullptr;
    if (word == nullptr || word->empty()) {
        error = "Число не указано";
    }
    int value = 0;
    for (std::size_t i = 0; error == nullptr && i < word->size(); ++i) {
        char c = (*word)[i];
        if (c < '0' || c > '9') {
            error = "Это не число: нужны только цифры";
        } else if (value > (INT_MAX - (c - '0')) / 10) {
            // Проверка до умножения: переполнение знакового int — неопределённое поведение.
            error = "Число слишком большое";
        } else {
            value = value * 10 + (c - '0');
        }
    }
    if (error != nullptr) {
        std::cout << error << ". Пример: " << example << '\n';
        return false;
    }
    out = value;
    return true;
}

} // namespace

void Game::print_commands() {
    std::cout << console::bold() << "Команды" << console::reset()
              << " (в скобках — короткая форма):\n";
    command_line("go <куда>, north (n), south (s), east (e), west (w)", "шаг");
    command_line("цифры 8 / 2 / 4 / 6", "вверх, вниз, влево, вправо (go 8 или просто 8)");
    command_line("down (d)", "спуститься на следующий этаж, стоя на выходе '>'");
    command_line("look (l)", "карта");
    command_line("check (c)", "достижим ли выход и в какой он клетке");
    command_line("cell", "что под ногами");
    command_line("status (st), inventory (i), use <номер> (u)", "герой и предметы");
    command_line("attack <куда> (a)", "ударить монстра рядом");
    command_line("monsters (m)", "список монстров и сводка");
    command_line("summary (sum)", "сводка: живые, рядом, их урон");
    command_line("rule <имя>", "сменить правило хода у всех монстров");
    command_line("save <файл>, load <файл>", "сохранить и загрузить игру");
    command_line("level <файл>", "загрузить уровень из файла");
    command_line("spawn <N>", "добавить N монстров");
    command_line("hit <N>, on/off/toggle <состояние>", "урон себе, состояния героя");
    command_line("help (h), quit (q)", "справка, выход");

    std::cout << console::bold() << "Монстры:" << console::reset() << " "
              << console::red() << "g" << console::reset() << " - гоблин, "
              << console::blue() << "b" << console::reset() << " - летучая мышь, "
              << console::white() << "s" << console::reset() << " - скелет.\n"
              << "Их поведение — правило внутри монстра, его можно заменить во время игры.\n";
    std::cout << console::bold() << "Правила:" << console::reset()
              << " toward, away, stand, random, drunken.\n";
    std::cout << console::bold() << "Обозначения карты:" << console::reset() << " "
              << console::dim() << "#" << console::reset() << " - стена, "
              << "." << " - пол, "
              << console::yellow() << "$" << console::reset() << " - золото, "
              << console::magenta() << "!" << console::reset() << " - зелье, "
              << console::green() << ">" << console::reset() << " - выход вниз.\n";
}

// map_ создаётся в списке инициализации: если размер неверный, конструктор
// карты бросит исключение, и тело конструктора игры даже не начнётся.
Game::Game(int width, int height, unsigned int seed)
    : map_(width, height), hero_(map_.start_x(), map_.start_y()) {
    if (!generator_.generate(map_, seed)) {
        throw std::runtime_error("невозможно построить проходимый уровень такого размера");
    }
    spawn_monsters(monsters_for_floor());
}

Game::Game(const std::string& path)
    : map_(path, monsters_), hero_(map_.start_x(), map_.start_y()) {
}

void Game::draw() const {
    view_.show(map_, hero_, monsters_);
}

// Конец хода: герой и монстры действуют, затем карта перерисовывается,
// чтобы игрок сразу видел, где он оказался. Если герой погиб — карту
// не рисуем, игра закончилась.
bool Game::finish_turn() {
    const bool alive = end_turn();
    if (alive) {
        draw();
    }
    return alive;
}

int Game::spawn_monsters(int n) {
    int placed = 0;
    int attempts = 0;
    while (placed < n && attempts < n * 20) {
        int x = 1 + std::rand() % (map_.width() - 2);
        int y = 1 + std::rand() % (map_.height() - 2);
        ++attempts;
        if (map_.tile(x, y) == Map::FLOOR && !(x == hero_.x() && y == hero_.y())
            && monsters_.add(make_monster(random_monster_symbol(), x, y))) {
            ++placed;
        }
    }
    return placed;
}

bool Game::free_cell(int x, int y) const {
    return map_.walkable(x, y) && !(x == hero_.x() && y == hero_.y())
           && monsters_.find(x, y) < 0;
}

void Game::hit_hero(const Monster& attacker) {
    hero_.take_damage(attacker.attack());
    std::cout << attacker.name() << " бьёт героя на " << attacker.attack()
              << ". Здоровье: " << hero_.hp() << " / " << hero_.hp_max() << '\n';
}

bool Game::end_turn() {
    ++turns_;
    hero_.act(*this);
    monsters_.act_all(*this);
    if (!hero_.alive()) {
        std::cout << "Герой погиб.\n";
        return false;
    }
    return true;
}

// Шаг героя. Монстр в клетке назначения загораживает путь.
bool Game::command_move(Hero::Direction direction) {
    int tx = 0;
    int ty = 0;
    hero_.target(direction, tx, ty);
    if (monsters_.find(tx, ty) >= 0) {
        std::cout << "Монстр преграждает путь. Атакуйте: attack <куда>\n";
        draw();
        return true;
    }
    if (!hero_.move(direction, map_)) {
        std::cout << "Там стена.\n";
        draw();
        return true;
    }
    return finish_turn();
}

bool Game::command_attack(std::string* argument) {
    Hero::Direction direction = Hero::Direction::north;
    if (!direction_argument(argument, "attack", direction)) {
        return true;
    }
    int tx = 0;
    int ty = 0;
    hero_.target(direction, tx, ty);
    int index = monsters_.find(tx, ty);
    if (index < 0) {
        std::cout << "Никого нет.\n";
        return true;
    }
    // Имя — до удара: погибший монстр будет уже удалён из списка.
    std::string name = monsters_.at(index).name();
    int left = monsters_.hit(index, hero_.attack());
    if (left > 0) {
        std::cout << "Удар! У монстра (" << name << ") осталось " << left
                  << " здоровья.\n";
    } else {
        std::cout << "Монстр повержен: " << name << ". Осталось монстров: "
                  << monsters_.count() << '\n';
    }
    return finish_turn();
}

void Game::command_cell() const {
    int x = hero_.x();
    int y = hero_.y();
    std::cout << "Клетка (" << x << ", " << y << "): символ '" << map_.tile(x, y) << "', "
              << (map_.walkable(x, y) ? "проходима" : "непроходима") << '\n';
}

void Game::command_check() {
    bool found = search_.run(map_, hero_.x(), hero_.y());
    std::cout << (found ? "Выход достижим." : "Выход недостижим.") << '\n';
    for (int y = 0; y < map_.height(); ++y) {
        for (int x = 0; x < map_.width(); ++x) {
            if (map_.tile(x, y) == Map::EXIT) {
                std::cout << "Выход '>' находится в клетке (" << x << ", " << y << ").\n";
            }
        }
    }
    std::cout << "Клеток посещено: " << search_.cells() << ", глубина рекурсии: "
              << search_.depth() << '\n';
}

// Загрузка уровня во время игры. При ошибке карта и монстры не меняются.
void Game::command_level(const std::string* path) {
    if (path == nullptr) {
        std::cout << "Какой файл? Пример: level levels/cave.txt\n";
        return;
    }
    try {
        MonsterList monsters;
        Map map(*path, monsters);
        map_ = std::move(map);
        monsters_ = std::move(monsters);
    } catch (const LevelError& error) {
        std::cout << "Уровень " << *path << " не загружен: " << error.what()
                  << "\nИгра продолжается на прежнем уровне.\n";
        return;
    }
    hero_.place_at(map_, map_.start_x(), map_.start_y());
    std::cout << "Уровень загружен " << *path << ": " << map_.width() << " x "
              << map_.height() << ", монстров " << monsters_.count() << '\n';
    draw();
}

void Game::command_spawn(const std::string* argument) {
    int number = 0;
    if (number_argument(argument, "spawn 10", number)) {
        std::cout << "Добавлено монстров: " << spawn_monsters(number) << '\n';
        draw();
    }
}

void Game::command_use(const std::string* argument) {
    int number = 0;
    if (!number_argument(argument, "use 1", number)) {
        return;
    }
    if (number < 1 || number > hero_.item_count()) {
        std::cout << "В сумке нет предмета номер " << number << ". Предметов: "
                  << hero_.item_count() << '\n';
        return;
    }
    std::cout << "Герой использует: " << hero_.item_name(number) << '\n';
    hero_.use_item(number);
    std::cout << "Здоровье: " << hero_.hp() << " / " << hero_.hp_max() << '\n';
    draw();
}

bool Game::command_hit(const std::string* argument) {
    int damage = 0;
    if (!number_argument(argument, "hit 7", damage)) {
        return true;
    }
    hero_.take_damage(damage);
    std::cout << "Герой получает " << damage << " урона. Здоровье: " << hero_.hp()
              << " / " << hero_.hp_max() << '\n';
    if (!hero_.alive()) {
        std::cout << "Герой погиб.\n";
        return false;
    }
    return true;
}

void Game::command_state(const std::string& command, std::string* argument) {
    if (argument == nullptr) {
        std::cout << "Какое состояние? Пример: " << command << " poisoned\n";
        return;
    }
    to_lower(*argument);
    int number = Hero::state_number(*argument);
    if (number < 0) {
        std::cout << "Нет состояния " << *argument << ". Известны:\n";
        std::cout << "poisoned, blinded, invisible, petrified, burning, asleep\n";
        return;
    }
    if (command == "on") {
        hero_.set_state(number, true);
    } else if (command == "off") {
        hero_.set_state(number, false);
    } else {
        hero_.toggle_state(number);
    }
    std::cout << "Герой " << Hero::state_name(number) << ": "
              << (hero_.has_state(number) ? "да" : "нет") << '\n';
}

// Практика 13: одно правило — всем монстрам.
void Game::command_rule(const std::string* argument) {
    if (argument == nullptr) {
        int count = 0;
        const char* const* names = rules::known_names(count);
        std::cout << "Какое правило? Известны:";
        for (int i = 0; i < count; ++i) {
            std::cout << ' ' << names[i];
        }
        std::cout << "\nПример: rule drunken\n";
        return;
    }
    std::string word = *argument;
    to_lower(word);
    MoveRule rule = rules::by_name(word);
    if (!rule) {
        std::cout << "Неизвестное правило: " << word << ". Пример: rule random\n";
        return;
    }
    const int changed = monsters_.set_rule_all(rule, word);
    std::cout << "Правило хода " << changed << " монстров теперь: " << word << '\n';
}

// Практика 14: всё считается выборками над списком монстров.
void Game::command_summary() const {
    const std::vector<const Monster*> living = queries::alive(monsters_);
    const std::vector<const Monster*> nearby =
        queries::alive_near_hero(monsters_, hero_, NEAR_RADIUS);

    std::cout << "Сводка:\n";
    std::cout << "  живых монстров: " << living.size() << '\n';
    std::cout << "  в радиусе " << NEAR_RADIUS << " клеток от героя: " << nearby.size() << '\n';
    std::cout << "  суммарное здоровье: " << queries::total_health(living) << '\n';
    std::cout << "  урон за ход: " << queries::total_damage(living) << '\n';
    std::cout << "  урон за ход от ближних: " << queries::total_damage(nearby) << '\n';
}

// ---------------------------------------------------------------------------
// Секретное окно читов: команда ka. Читы не описаны в help и не влияют
// на обычные правила игры, пока их не введут.
// ---------------------------------------------------------------------------

void Game::command_secret_window() const {
    std::cout << "\n";
    std::cout << "==================================================\n";
    std::cout << "            СЕКРЕТНОЕ ОКНО ЧИТОВ\n";
    std::cout << "==================================================\n";
    std::cout << "  eh      - спуститься на следующий этаж\n";
    std::cout << "  hp      - восстановить здоровье полностью\n";
    std::cout << "  gold    - добавить 100 золота\n";
    std::cout << "  items   - выдать зелье, противоядие и факел\n";
    std::cout << "  kill    - убрать всех монстров с карты\n";
    std::cout << "  spawn N - добавить N монстров (обычная команда)\n";
    std::cout << "  size W H - пересоздать этаж заданного размера\n";
    std::cout << "  ka      - показать это окно ещё раз\n";
    std::cout << "==================================================\n";
    std::cout << "  В help этих команд нет.\n";
    std::cout << "==================================================\n\n";
}

void Game::command_next_floor() {
    // Каждый новый этаж больше предыдущего на одну клетку в ширину
    // и в высоту, но не выходит за пределы карты.
    int width = map_.width() + 1;
    int height = map_.height() + 1;
    if (width > Map::MAX_WIDTH) {
        width = Map::MAX_WIDTH;
    }
    if (height > Map::MAX_HEIGHT) {
        height = Map::MAX_HEIGHT;
    }

    Map fresh(width, height);
    if (!generator_.generate(fresh, static_cast<unsigned int>(std::rand()))) {
        std::cout << "Не удалось построить новый этаж, остаёмся здесь.\n";
        return;
    }
    map_ = std::move(fresh);
    monsters_.clear();
    hero_.place_at(map_, map_.start_x(), map_.start_y());
    hero_.descend();
    const int placed = spawn_monsters(monsters_for_floor());
    std::cout << "Спуск на этаж " << hero_.depth() << ". Размер карты: " << map_.width()
              << " x " << map_.height() << ", монстров: " << placed << "\n";
    draw();
}

void Game::command_cheat_heal() {
    hero_.heal_to_max();
    std::cout << "Здоровье восстановлено: " << hero_.hp() << " / " << hero_.hp_max()
              << '\n';
}

void Game::command_cheat_gold() {
    hero_.gain_gold(100);
    std::cout << "Добавлено 100 золота.\n";
}

void Game::command_cheat_items() {
    hero_.give_item(Hero::Item::potion);
    hero_.give_item(Hero::Item::antidote);
    hero_.give_item(Hero::Item::torch);
    std::cout << "Выданы предметы. В сумке: " << hero_.item_count() << '\n';
    hero_.print_inventory();
}

void Game::command_cheat_kill() {
    const int removed = monsters_.count();
    monsters_.clear();
    std::cout << "Монстров убрано с карты: " << removed << '\n';
    draw();
}

// Чит: пересоздать текущий этаж заданного размера. Нужен, если стартовый
// размер не нравится; обычный этаж растёт сам на 1 клетку за спуск.
void Game::command_cheat_size(const std::string* width_word, const std::string* height_word) {
    if (width_word == nullptr || height_word == nullptr) {
        std::cout << "Текущий размер: " << map_.width() << " x " << map_.height()
                  << ". Пример: size 40 15\n";
        return;
    }
    int width = 0;
    int height = 0;
    if (!number_argument(width_word, "size 40 15", width)
        || !number_argument(height_word, "size 40 15", height)) {
        return;
    }
    if (width < Map::MIN_SIDE || height < Map::MIN_SIDE || width > Map::MAX_WIDTH
        || height > Map::MAX_HEIGHT) {
        std::cout << "Размер вне допустимого: ширина " << Map::MIN_SIDE << "-"
                  << Map::MAX_WIDTH << ", высота " << Map::MIN_SIDE << "-"
                  << Map::MAX_HEIGHT << '\n';
        return;
    }
    Map fresh(width, height);
    if (!generator_.generate(fresh, static_cast<unsigned int>(std::rand()))) {
        std::cout << "Не удалось построить этаж такого размера.\n";
        return;
    }
    map_ = std::move(fresh);
    monsters_.clear();
    hero_.place_at(map_, map_.start_x(), map_.start_y());
    const int placed = spawn_monsters(monsters_for_floor());
    std::cout << "Этаж " << hero_.depth() << " пересоздан: " << map_.width() << " x "
              << map_.height() << ", монстров: " << placed << '\n';
    draw();
}

// ---------------------------------------------------------------------------
// Сохранение и загрузка. Формат текстовый: числа и строки, которые читаются
// обратно теми же операторами >>. Карта пишется так, как её видит игрок:
// '@' — герой, буквы — монстры.
// ---------------------------------------------------------------------------

void Game::command_save(const std::string* path) {
    if (path == nullptr) {
        std::cout << "Какой файл? Пример: save save1.txt\n";
        return;
    }
    std::ofstream out(*path);
    if (!out) {
        std::cout << "Не удалось открыть файл для записи: " << *path << '\n';
        return;
    }

    out << "dungeon-save 1\n";
    out << "turns " << turns_ << '\n';

    const Hero::Snapshot hero = hero_.snapshot();
    out << "hero " << hero.x << ' ' << hero.y << ' ' << hero.hp << ' ' << hero.hp_max
        << ' ' << hero.attack << ' ' << hero.gold << ' ' << hero.depth << ' '
        << hero.states << ' ' << hero.items.size();
    for (Hero::Item item : hero.items) {
        out << ' ' << static_cast<int>(item);
    }
    out << '\n';

    out << "monsters " << monsters_.count() << '\n';
    for (int i = 0; i < monsters_.count(); ++i) {
        const Monster& monster = monsters_.at(i);
        out << monster.symbol() << ' ' << monster.hp() << ' ' << monster.rule_name() << '\n';
    }

    out << "map " << map_.width() << ' ' << map_.height() << '\n';
    for (int y = 0; y < map_.height(); ++y) {
        for (int x = 0; x < map_.width(); ++x) {
            char tile = map_.tile(x, y);
            if (x == hero_.x() && y == hero_.y()) {
                tile = hero_.symbol();
            } else {
                const int index = monsters_.find(x, y);
                if (index >= 0) {
                    tile = monsters_.at(index).symbol();
                }
            }
            out << tile;
        }
        out << '\n';
    }

    if (!out) {
        std::cout << "Ошибка записи в " << *path << '\n';
        return;
    }
    std::cout << "Игра сохранена: " << *path << '\n';
}

void Game::command_load(const std::string* path) {
    if (path == nullptr) {
        std::cout << "Какой файл? Пример: load save1.txt\n";
        return;
    }
    std::ifstream in(*path);
    if (!in) {
        std::cout << "Файл сохранения не найден: " << *path << '\n';
        return;
    }

    try {
        std::string tag;
        int version = 0;
        in >> tag >> version;
        if (tag != "dungeon-save" || version != 1) {
            throw std::runtime_error("это не файл сохранения");
        }

        int turns = 0;
        in >> tag >> turns;
        if (tag != "turns") {
            throw std::runtime_error("в сохранении нет числа ходов");
        }

        Hero::Snapshot hero;
        std::size_t item_count = 0;
        in >> tag >> hero.x >> hero.y >> hero.hp >> hero.hp_max >> hero.attack
            >> hero.gold >> hero.depth >> hero.states >> item_count;
        if (tag != "hero") {
            throw std::runtime_error("в сохранении нет героя");
        }
        if (item_count > 1000) {
            throw std::runtime_error("слишком много предметов");
        }
        for (std::size_t i = 0; i < item_count; ++i) {
            int item = 0;
            in >> item;
            if (item < 0 || item > 2) {
                throw std::runtime_error("неизвестный предмет в сумке");
            }
            hero.items.push_back(static_cast<Hero::Item>(item));
        }

        int monster_count = 0;
        in >> tag >> monster_count;
        if (tag != "monsters") {
            throw std::runtime_error("в сохранении нет списка монстров");
        }
        if (monster_count < 0 || monster_count > 1000) {
            throw std::runtime_error("неверное число монстров");
        }
        struct Extra {
            char symbol = '?';
            int hp = 0;
            std::string rule;
        };
        std::vector<Extra> extras;
        for (int i = 0; i < monster_count; ++i) {
            Extra extra;
            in >> extra.symbol >> extra.hp >> extra.rule;
            extras.push_back(extra);
        }

        int width = 0;
        int height = 0;
        in >> tag >> width >> height;
        if (tag != "map" || width <= 0 || height <= 0) {
            throw std::runtime_error("в сохранении нет карты");
        }
        std::string line;
        std::getline(in, line);   // дочитать остаток строки заголовка
        std::vector<std::string> rows;
        for (int y = 0; y < height; ++y) {
            if (!std::getline(in, line)) {
                throw std::runtime_error("карта в сохранении обрезана");
            }
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            if (static_cast<int>(line.size()) != width) {
                throw std::runtime_error("строка карты неверной длины");
            }
            rows.push_back(line);
        }

        // Всё строится во временных объектах: если файл испорчен, текущая
        // игра остаётся прежней.
        MonsterList monsters;
        Map map(rows, monsters);
        if (monsters.count() != monster_count) {
            throw std::runtime_error("монстров на карте не столько, сколько в списке");
        }
        for (int i = 0; i < monster_count; ++i) {
            const Extra& extra = extras[static_cast<std::size_t>(i)];
            MoveRule rule = rules::by_name(extra.rule);
            if (!rule) {
                throw std::runtime_error("неизвестное правило у монстра");
            }
            if (!monsters.restore(i, extra.hp, rule, extra.rule)) {
                throw std::runtime_error("неверное здоровье монстра");
            }
        }

        map_ = std::move(map);
        monsters_ = std::move(monsters);
        hero_.restore(hero);   // проверяет здоровье, урон и состояния
        turns_ = turns;
    } catch (const std::exception& error) {
        std::cout << "Не удалось загрузить " << *path << ": " << error.what() << '\n';
        return;
    }

    std::cout << "Игра загружена: " << *path << '\n';
    draw();
}

void Game::command_descend() {
    if (map_.tile(hero_.x(), hero_.y()) != Map::EXIT) {
        std::cout << "Вы не на выходе. Выход на карте — символ '>'.\n";
        std::cout << "Команда check подскажет, где он и достижим ли.\n";
        return;
    }
    command_next_floor();
}

bool Game::execute(std::vector<std::string>& words) {
    const std::string& name = words[0];
    // Аргумент — указатель на второе слово или nullptr, если его нет.
    std::string* argument = words.size() > 1 ? &words[1] : nullptr;
    std::string* second = words.size() > 2 ? &words[2] : nullptr;
    Hero::Direction direction = Hero::Direction::north;
    if (direction_from_word(name, direction) || direction_from_number(name, direction)) {
        return command_move(direction);
    } else if (name == "go") {
        if (direction_argument(argument, "go", direction)) {
            return command_move(direction);
        }
    } else if (is_command(name, "attack", "a")) {
        return command_attack(argument);
    } else if (is_command(name, "look", "l")) {
        draw();
    } else if (is_command(name, "down", "d")) {
        command_descend();
    } else if (is_command(name, "monsters", "m")) {
        monsters_.print();
    } else if (name == "level") {
        command_level(argument);   // имя файла — без перевода в нижний регистр
    } else if (name == "spawn") {
        command_spawn(argument);
    } else if (name == "cell") {
        command_cell();
    } else if (is_command(name, "check", "c")) {
        command_check();
    } else if (is_command(name, "status", "st")) {
        hero_.print_status();
    } else if (is_command(name, "inventory", "i")) {
        hero_.print_inventory();
    } else if (is_command(name, "use", "u")) {
        command_use(argument);
    } else if (name == "hit") {
        return command_hit(argument);
    } else if (name == "on" || name == "off" || name == "toggle") {
        command_state(name, argument);
    } else if (name == "rule") {
        command_rule(argument);
    } else if (is_command(name, "summary", "sum")) {
        command_summary();
    } else if (name == "save") {
        command_save(argument);
    } else if (name == "load") {
        command_load(argument);
    } else if (name == "ka") {
        command_secret_window();
    } else if (name == "eh") {
        command_next_floor();
    } else if (name == "hp") {
        command_cheat_heal();
    } else if (name == "gold") {
        command_cheat_gold();
    } else if (name == "items") {
        command_cheat_items();
    } else if (name == "kill") {
        command_cheat_kill();
    } else if (name == "size") {
        command_cheat_size(argument, second);
    } else if (is_command(name, "help", "h")) {
        print_commands();
    } else if (is_command(name, "quit", "q")) {
        return false;
    } else {
        std::cout << "Неизвестная команда: " << name << ". Введите help.\n";
    }
    return true;
}
