#include <chrono>
#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "immutable_bitset.hpp"

namespace {

void hr(const std::string &title) {
    std::cout << "\n==================================================\n";
    std::cout << " " << title << "\n";
    std::cout << "==================================================\n";
}

// Изменяемое множество для сравнения в замере: то же хранение, но insert
// меняет слова на месте и ничего не копирует.
class MutableBitSet {
public:
    explicit MutableBitSet(std::size_t size)
        : m_words(size / 64 + (size % 64 != 0 ? 1 : 0), 0), m_size(size) {}

    void insert(std::size_t value) {
        m_words[value / 64] |= (std::uint64_t{1} << (value % 64));
    }

    bool contains(std::size_t value) const {
        return (m_words[value / 64] & (std::uint64_t{1} << (value % 64))) != 0;
    }

    std::size_t count() const {
        std::size_t total = 0;
        for (std::uint64_t word : m_words) {
            while (word != 0) {
                word &= word - 1;
                ++total;
            }
        }
        return total;
    }

private:
    std::vector<std::uint64_t> m_words;
    std::size_t m_size;
};

double measureMutable(std::size_t range, int inserts) {
    const auto t0 = std::chrono::steady_clock::now();
    MutableBitSet set(range);
    for (int i = 0; i < inserts; ++i) {
        set.insert(static_cast<std::size_t>(i) * 997 % range);
    }
    const auto t1 = std::chrono::steady_clock::now();
    volatile std::size_t sink = set.count();
    (void)sink;
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

double measureImmutable(std::size_t range, int inserts) {
    const auto t0 = std::chrono::steady_clock::now();
    ImmutableBitSet set(range);
    for (int i = 0; i < inserts; ++i) {
        set = set.insert(static_cast<std::size_t>(i) * 997 % range);
    }
    const auto t1 = std::chrono::steady_clock::now();
    volatile std::size_t sink = set.count();
    (void)sink;
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

void describe(const char *name, const ImmutableBitSet &set) {
    std::cout << "  " << name << " = " << toString(set) << "  (элементов: " << set.count()
              << ", используют хранилище: " << set.useCount() << ")\n";
}

void demoBasics() {
    hr("1. Неизменяемость: операции возвращают новое множество");
    ImmutableBitSet a(100);
    ImmutableBitSet b = a.insert(1).insert(5).insert(10);
    describe("a", a);
    describe("b = a.insert(1).insert(5).insert(10)", b);

    ImmutableBitSet c = b.erase(5);
    describe("c = b.erase(5)", c);
    describe("b (не изменилось)", b);

    std::cout << "  b.contains(10): " << (b.contains(10) ? "да" : "нет")
              << ", b.contains(11): " << (b.contains(11) ? "да" : "нет") << "\n";
    std::cout << "  a.size() = " << a.size() << ", a.wordCount() = " << a.wordCount()
              << ", a.empty(): " << (a.empty() ? "да" : "нет") << "\n";
}

void demoSharing() {
    hr("2. Копия не копирует слова: хранилище разделяется");
    ImmutableBitSet x(100);
    ImmutableBitSet y = x.insert(7);
    ImmutableBitSet::resetStatistics();
    std::cout << "  до копирования: y.useCount() = " << y.useCount()
              << ", глубоких копий: " << ImmutableBitSet::deepCopies() << "\n";

    ImmutableBitSet p = y;
    ImmutableBitSet q = p;
    std::cout << "  после p = y и q = p: p.useCount() = " << p.useCount()
              << ", q.useCount() = " << q.useCount() << "\n";
    std::cout << "  глубоких копий слов: " << ImmutableBitSet::deepCopies()
              << ", разделений хранилища: " << ImmutableBitSet::sharedCopies() << "\n";
    describe("p", p);
    describe("q", q);
}

void demoCopyOnWrite() {
    hr("3. Копирование при изменении");
    ImmutableBitSet y(100);
    y = y.insert(7);
    ImmutableBitSet p = y;
    ImmutableBitSet q = p;
    std::cout << "  p, q и y делят одно хранилище: useCount = " << p.useCount() << "\n";

    ImmutableBitSet::resetStatistics();
    ImmutableBitSet r = p.insert(42);
    std::cout << "  r = p.insert(42): глубоких копий " << ImmutableBitSet::deepCopies()
              << ", разделений " << ImmutableBitSet::sharedCopies() << "\n";
    describe("r", r);
    describe("p (не изменилось)", p);
    std::cout << "  useCount: p = " << p.useCount() << ", q = " << q.useCount()
              << ", y = " << y.useCount() << ", r = " << r.useCount() << "\n";
    std::cout << "  p и q по-прежнему делят старое хранилище, r получил своё\n";
}

void demoOperations() {
    hr("4. Объединение, пересечение, разность, дополнение");
    ImmutableBitSet a(100);
    ImmutableBitSet b(100);
    a = a.insert(1).insert(5).insert(10).insert(64).insert(99);
    b = b.insert(5).insert(10).insert(70).insert(99);
    describe("A", a);
    describe("B", b);

    ImmutableBitSet u = a.unite(b);
    describe("A | B", u);
    ImmutableBitSet i = a.intersect(b);
    describe("A & B", i);
    ImmutableBitSet d = a.subtract(b);
    describe("A - B", d);
    ImmutableBitSet comp = a.complement();
    std::cout << "  ~A: элементов " << comp.count() << " (ожидалось 100 - 5 = 95), "
              << "полно: " << (comp.full() ? "да" : "нет") << "\n";
    std::cout << "  ~(~A) = " << toString(comp.complement()) << "\n";

    std::cout << "\n  Оптимизация: если результат совпадает с операндом, хранилище общее\n";
    ImmutableBitSet::resetStatistics();
    ImmutableBitSet same = a.intersect(a);
    std::cout << "  A & A: глубоких копий " << ImmutableBitSet::deepCopies()
              << ", useCount(A) = " << a.useCount() << "\n";
    ImmutableBitSet empty(100);
    ImmutableBitSet::resetStatistics();
    ImmutableBitSet noChange = a.subtract(empty);
    std::cout << "  A - пустое: глубоких копий " << ImmutableBitSet::deepCopies()
              << ", useCount(A) = " << a.useCount() << "\n";
    ImmutableBitSet::resetStatistics();
    ImmutableBitSet changed = a.subtract(b);
    std::cout << "  A - B (результат другой): useCount(A - B) = " << changed.useCount()
              << ", useCount(A) = " << a.useCount() << " — новое хранилище\n";
    (void)same;
    (void)noChange;

    std::cout << "\n  Хвост диапазона 100 (не кратен 64):\n";
    ImmutableBitSet fullSet = empty.complement();
    std::cout << "  ~пустого: count = " << fullSet.count() << ", full = "
              << (fullSet.full() ? "да" : "нет") << "\n";
    std::cout << "  ~полного: count = " << fullSet.complement().count() << "\n";
}

void demoFilterFold() {
    hr("5. Отбор по предикату и свёртка по установленным битам");
    ImmutableBitSet s(100);
    for (std::size_t v : {1u, 2u, 4u, 7u, 8u, 11u, 20u, 64u, 99u}) {
        s = s.insert(v);
    }
    describe("s", s);

    ImmutableBitSet even = s.filter([](std::size_t v) { return v % 2 == 0; });
    describe("s.filter(чётные)", even);
    ImmutableBitSet big = s.filter([](std::size_t v) { return v >= 20; });
    describe("s.filter(>= 20)", big);

    const int sum = s.fold(0, [](int acc, std::size_t v) { return acc + static_cast<int>(v); });
    const int product = s.fold(1, [](int acc, std::size_t v) { return acc * static_cast<int>(v); });
    std::cout << "  свёртка (сумма, начальное 0): " << sum << "\n";
    std::cout << "  свёртка (произведение, начальное 1): " << product << "\n";

    std::cout << "  обход установленных битов: ";
    for (std::size_t v = s.first(); v != ImmutableBitSet::npos; v = s.next(v)) {
        std::cout << v << ' ';
    }
    std::cout << "\n";
}

void demoBenchmark() {
    hr("6. Замер: 1000 последовательных добавлений, диапазон 1 000 000");
    constexpr std::size_t range = 1000000;
    constexpr int inserts = 1000;
    constexpr int repeats = 3;

    const std::size_t words = range / 64 + (range % 64 != 0 ? 1 : 0);
    std::cout << "  слов в множестве: " << words << ", одно хранилище: "
              << words * sizeof(ImmutableBitSet::Word) << " байт\n";

    measureMutable(range, inserts);
    measureImmutable(range, inserts);

    double bestMutable = 1e18;
    double bestImmutable = 1e18;
    ImmutableBitSet::resetStatistics();
    for (int r = 0; r < repeats; ++r) {
        const double t = measureMutable(range, inserts);
        if (t < bestMutable) {
            bestMutable = t;
        }
    }
    for (int r = 0; r < repeats; ++r) {
        const double t = measureImmutable(range, inserts);
        if (t < bestImmutable) {
            bestImmutable = t;
        }
    }

    std::cout << "  изменяемое множество:    " << bestMutable << " мс\n";
    std::cout << "  неизменяемое множество:  " << bestImmutable << " мс\n";
    if (bestMutable > 0.0) {
        std::cout << "  неизменяемое медленнее в " << bestImmutable / bestMutable << " раз\n";
    }
    std::cout << "  за " << repeats << " прогона: глубоких копирований слов "
              << ImmutableBitSet::deepCopies() << " (по " << inserts << " на прогон),\n"
              << "  разделений хранилища при копировании: " << ImmutableBitSet::sharedCopies()
              << "\n";
    std::cout << "  скопировано за один прогон: "
              << static_cast<unsigned long long>(inserts) * words * sizeof(ImmutableBitSet::Word)
              << " байт\n";
    std::cout << "\n  Вывод: каждое изменение неизменяемого множества копирует все слова,\n"
                 "  поэтому 1000 добавлений на диапазоне в миллион дают ~125 МБ копий,\n"
                 "  а изменяемое множество просто ставит биты на месте.\n";
}

void demoErrors() {
    hr("7. Ошибки");
    ImmutableBitSet s(100);
    try {
        ImmutableBitSet zero(0);
        (void)zero;
    } catch (const ImmutableBitSet::Error &e) {
        std::cout << "  размер 0: " << e.what() << "\n";
    }
    try {
        s.insert(100);
    } catch (const ImmutableBitSet::Error &e) {
        std::cout << "  insert(100): " << e.what() << "\n";
    }
    try {
        ImmutableBitSet other(200);
        s.unite(other);
    } catch (const ImmutableBitSet::Error &e) {
        std::cout << "  unite с другим размером: " << e.what() << "\n";
    }
}

} // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::cout << "Неизменяемое битовое множество (задача 3, вариант 7)\n";
    std::cout << "Слово: unsigned long long, " << ImmutableBitSet::kWordBits
              << " бит; хранилище со счётчиком ссылок\n";

    demoBasics();
    demoSharing();
    demoCopyOnWrite();
    demoOperations();
    demoFilterFold();
    demoBenchmark();
    demoErrors();

    std::cout << "\nВсе демонстрации завершены.\n";
    return 0;
}
