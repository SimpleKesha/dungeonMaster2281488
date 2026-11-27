#include "BitSet.h"

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <random>
#include <string>
#include <utility>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace {

void hr(const std::string &title)
{
    std::cout << "\n==================================================\n"
              << " " << title << "\n"
              << "==================================================\n";
}

void describe(const std::string &name, const BitSet &set)
{
    std::cout << "  " << name << " = " << toString(set)
              << "  (элементов: " << set.count() << ")\n";
}

void printWalk(const BitSet &set)
{
    std::cout << "  обход: ";
    std::size_t value = set.first();
    if (value == BitSet::npos) {
        std::cout << "(пусто)";
    }
    while (value != BitSet::npos) {
        std::cout << value << " ";
        value = set.next(value);
    }
    std::cout << "\n";
}

void demoBasic()
{
    hr("1. Создание, оператор индексирования, прокси");
    BitSet s(100);
    std::cout << "  размер " << s.size() << ", слов " << s.wordCount()
              << ", пусто: " << std::boolalpha << s.empty() << "\n";

    s[5] = true;
    s[10] = true;
    s[99] = true;
    describe("s", s);

    if (s[10]) {
        std::cout << "  if (s[10]) сработало: бит есть\n";
    }

    s[10] = false;
    std::cout << "  после s[10] = false: s[10] = " << s[10] << "\n";

    const BitSet &cs = s;
    std::cout << "  константная версия cs[99] = " << cs[99] << "\n";

    s[1] = s[99];
    describe("после s[1] = s[99]", s);

    s[2] |= true;
    s[3] &= true;
    s[4] ^= true;
    std::cout << "  s[2] |= true; s[3] &= true; s[4] ^= true;\n";
    describe("s", s);

    try {
        s.at(100);
    } catch (const BitSet::Error &e) {
        std::cout << "  at(100): " << e.what() << "\n";
    }
    try {
        s[1000] = true;
    } catch (const BitSet::Error &e) {
        std::cout << "  s[1000] = true: " << e.what() << "\n";
    }
}

void demoOperations()
{
    hr("2. Побитовые операторы и цепочка");
    BitSet a(100);
    BitSet b(100);
    for (std::size_t v : {1, 5, 10, 64, 99}) {
        a.insert(v);
    }
    for (std::size_t v : {5, 10, 70, 99}) {
        b.insert(v);
    }
    describe("A", a);
    describe("B", b);

    describe("A | B", a | b);
    describe("A & B", a & b);
    describe("A ^ B", a ^ b);
    describe("A - B", a - b);
    describe("~A  ", ~a);

    describe("A | B | B", a | b | b);

    describe("после операций A", a);
    describe("после операций B", b);

    BitSet c(100);
    c = a;
    BitSet &ref = (c |= b);
    std::cout << "  (c |= b) вернул ссылку на тот же объект: "
              << (&ref == &c ? "да" : "нет") << "\n";
    describe("c", c);

    std::cout << "  A без A пусто: " << ((a - a).empty()) << "\n";
    std::cout << "  A & B подмножество A: "
              << (a & b).isSubsetOf(a) << "\n";
}

void demoComplementTail()
{
    hr("3. Дополнение и хвостовые биты (размер 100 -> 2 слова)");
    BitSet s(100);
    s.insert(1);
    s.insert(70);
    describe("S", s);

    const BitSet inv = ~s;
    describe("~S", inv);
    std::cout << "  ожидалось 100 - 2 = 98 элементов, полно: "
              << inv.full() << "\n";

    describe("~(~S)", ~inv);

    BitSet filled(100);
    for (std::size_t i = 0; i < filled.size(); ++i) {
        filled[i] = true;
    }
    std::cout << "  заполненное: " << filled.count() << " элементов, полно: "
              << filled.full() << "\n";
    describe("~полного", ~filled);
    std::cout << "  пусто: " << (~filled).empty() << "\n";

    std::cout << "  count(~полного) = " << (~filled).count() << "\n";
}

void demoCopy()
{
    hr("4. Правило трёх: копия независима, присваивание себе");
    BitSet a(100);
    a.insert(7);
    BitSet b = a;
    b.insert(8);
    describe("a", a);
    describe("b (копия a, потом insert 8)", b);

    BitSet c(50);
    c = a;
    describe("c (было 50 элементов, стало копией a)", c);
    std::cout << "  размер c: " << c.size() << "\n";

    c = c;
    describe("c после c = c", c);

    BitSet d(100);
    d.swap(b);
    describe("d (после d.swap(b))", d);
    describe("b (пустое после swap)", b);

    const std::size_t before = g_copyWordCount;
    BitSet e = std::move(d);
    describe("e = std::move(d)", e);
    std::cout << "  после move копирующих присваиваний добавлено: "
              << (g_copyWordCount - before) << "\n";

    BitSet f = c | e;
    describe("c | e", f);
    describe("c (не изменилось)", c);
    describe("e (не изменилось)", e);
}

void demoWalk()
{
    hr("5. Поиск первого и следующего установленного бита");
    BitSet s(1000000);
    s.insert(2);
    s.insert(63);
    s.insert(64);
    s.insert(999999);
    std::cout << "  размер " << s.size() << ", элементов " << s.count()
              << "\n";
    printWalk(s);
    std::cout << "  первое: " << s.first() << ", следующее за 64: "
              << s.next(64) << ", следующее за последним: npos? "
              << (s.next(999999) == BitSet::npos) << "\n";

    auto t0 = std::chrono::steady_clock::now();
    std::size_t steps = 0;
    for (std::size_t v = s.first(); v != BitSet::npos; v = s.next(v)) {
        ++steps;
    }
    auto t1 = std::chrono::steady_clock::now();
    const double ms =
        std::chrono::duration<double, std::milli>(t1 - t0).count();
    std::cout << "  на обход ушло " << steps << " шагов (по числу элементов,"
              << " а не по размеру) за " << ms << " мс\n";

    BitSet empty(100);
    std::cout << "  у пустого first() == npos: " << (empty.first() == BitSet::npos)
              << "\n";
    std::cout << "  next() самого последнего элемента у размера 100: ";
    BitSet edge(100);
    edge.insert(99);
    std::cout << (edge.next(99) == BitSet::npos ? "npos" : "есть") << "\n";
}

void demoErrors()
{
    hr("6. Ошибки: разные размеры, границы, размер 0");
    BitSet a(100);
    BitSet b(200);
    try {
        BitSet bad = a | b;
        (void)bad;
    } catch (const BitSet::Error &e) {
        std::cout << "  a | b: " << e.what() << "\n";
    }
    try {
        a.insert(100);
    } catch (const BitSet::Error &e) {
        std::cout << "  a.insert(100): " << e.what() << "\n";
    }
    try {
        a.contains(1000);
    } catch (const BitSet::Error &e) {
        std::cout << "  a.contains(1000): " << e.what() << "\n";
    }
    try {
        BitSet zero(0);
        (void)zero;
    } catch (const BitSet::Error &e) {
        std::cout << "  BitSet(0): " << e.what() << "\n";
    }
}

void demoFill()
{
    hr("7. Единичное и первое/последнее слово");
    for (std::size_t n : {1u, 63u, 64u, 65u, 128u}) {
        BitSet s(n);
        s[n - 1] = true;
        std::cout << "  size " << n << ": слов " << s.wordCount()
                  << ", s[" << (n - 1) << "] = " << s[n - 1]
                  << ", полно: " << s.full() << "\n";
    }

    BitSet tiny(1);
    tiny[0] = true;
    describe("tiny(1)", tiny);
    std::cout << "  next(0) для размера 1: "
              << (tiny.next(0) == BitSet::npos ? "npos" : "есть") << "\n";
}

}

int main()
{
#ifdef _WIN32

    SetConsoleOutputCP(CP_UTF8);
#endif
    std::cout << "Объектное битовое множество (задача 2, вариант 7)\n"
              << "Слово: unsigned long long, " << BitSet::kWordBits
              << " бит; элемент -> один бит\n";

    demoBasic();
    demoOperations();
    demoComplementTail();
    demoCopy();
    demoWalk();
    demoErrors();
    demoFill();

    std::cout << "\nВсе демонстрации завершены.\n";
    return EXIT_SUCCESS;
}
