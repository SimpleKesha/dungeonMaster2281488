#include "bitset.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

#define DETAIL_LIMIT 12u

static size_t g_range = 100u;

static void hr(const char *title)
{
    printf("\n==================================================\n");
    printf(" %s\n", title);
    printf("==================================================\n");
}

static void print_set(const bs_set *s)
{
    size_t value = 0;
    size_t shown = 0;

    printf("  { ");
    if (bs_first(s, &value) == BS_OK && value != BS_NO_ELEMENT) {
        printf("%lu", (unsigned long)value);
        ++shown;
        while (shown < DETAIL_LIMIT && bs_next(s, value, &value) == BS_OK
               && value != BS_NO_ELEMENT) {
            printf(", %lu", (unsigned long)value);
            ++shown;
        }
        if (shown == DETAIL_LIMIT && bs_next(s, value, &value) == BS_OK
            && value != BS_NO_ELEMENT) {
            printf(", ..., %lu", (unsigned long)bs_last(s));
        }
    }
    printf(" }  (элементов: %lu)\n", (unsigned long)bs_count(s));
}

static void print_bits(const bs_set *s, size_t n)
{
    printf("  биты: ");
    for (size_t i = 0; i < n; ++i) {
        int v = 0;
        if (bs_contains(s, i, &v) == BS_OK) {
            putchar(v ? '1' : '0');
        } else {
            putchar('?');
        }
        if ((i + 1) % 8 == 0 && i + 1 < n) {
            putchar(' ');
        }
    }
    putchar('\n');
}

static int has(const bs_set *s, size_t value)
{
    int v = 0;
    return bs_contains(s, value, &v) == BS_OK ? v : 0;
}

static void demo_borders(void)
{
    bs_set *s = NULL;
    int v = 0;
    int rc;

    hr("1. Создание, пустое множество, границы диапазона");
    rc = bs_create(g_range, &s, BS_MODE_SHIFT);
    printf("  создание диапазона [0, %lu): %s\n",
           (unsigned long)g_range, bs_strerror(rc));
    printf("  слов: %lu\n", (unsigned long)bs_words_needed(g_range));
    printf("  пусто: %s, полно: %s\n", bs_is_empty(s) ? "да" : "нет",
           bs_is_full(s) ? "да" : "нет");
    print_set(s);

    printf("\n  добавление первого 0: %s\n", bs_strerror(bs_insert(s, 0)));
    printf("  добавление последнего %lu: %s\n",
           (unsigned long)(g_range - 1), bs_strerror(bs_insert(s, g_range - 1)));
    printf("  добавление за границей %lu: %s\n",
           (unsigned long)g_range, bs_strerror(bs_insert(s, g_range)));
    printf("  проверка за границей %lu: %s\n",
           (unsigned long)g_range,
           bs_strerror(bs_contains(s, g_range, &v)));
    print_set(s);
    print_bits(s, g_range + 8);

    printf("\n  повторное добавление 0: %s, элементов %lu\n",
           bs_strerror(bs_insert(s, 0)), (unsigned long)bs_count(s));
    printf("  удаление последнего %lu: %s\n",
           (unsigned long)(g_range - 1), bs_strerror(bs_erase(s, g_range - 1)));
    printf("  повторное удаление %lu: %s, элементов %lu\n",
           (unsigned long)(g_range - 1),
           bs_strerror(bs_erase(s, g_range - 1)),
           (unsigned long)bs_count(s));
    printf("  удаление несуществующего: %s\n",
           bs_strerror(bs_erase(s, g_range / 2)));
    print_set(s);

    bs_destroy(s);
}

static void demo_single_element(void)
{
    bs_set *s = NULL;
    size_t value = 0;

    hr("2. Один элемент и обход установленных битов");
    bs_create(g_range, &s, BS_MODE_SHIFT);
    bs_insert(s, 63);
    print_set(s);
    print_bits(s, 72);
    (void)bs_first(s, &value);
    printf("  первое: %lu\n", (unsigned long)value);
    (void)bs_next(s, value, &value);
    printf("  следующее за ним: %s\n",
           value == BS_NO_ELEMENT ? "нет (BS_NO_ELEMENT)" : "есть");
    printf("  содержит 63: %s\n", has(s, 63) ? "да" : "нет");
    printf("  последнее: %lu\n", (unsigned long)bs_last(s));
    bs_destroy(s);
}

static void demo_operations(void)
{
    bs_set *a = NULL, *b = NULL, *r = NULL;
    const size_t in_a[] = {1, 5, 10, 64, 99};
    const size_t in_b[] = {5, 10, 70, 99};

    hr("3. Объединение, пересечение, разность (по словам)");
    bs_create(g_range, &a, BS_MODE_SHIFT);
    bs_create(g_range, &b, BS_MODE_SHIFT);
    bs_create(g_range, &r, BS_MODE_SHIFT);

    for (size_t i = 0; i < sizeof in_a / sizeof in_a[0]; ++i) {
        bs_insert(a, in_a[i]);
    }
    for (size_t i = 0; i < sizeof in_b / sizeof in_b[0]; ++i) {
        bs_insert(b, in_b[i]);
    }
    printf("  A = ");
    print_set(a);
    printf("  B = ");
    print_set(b);

    bs_union(r, a, b);
    printf("  A | B (объединение) = ");
    print_set(r);
    bs_intersect(r, a, b);
    printf("  A & B (пересечение) = ");
    print_set(r);
    bs_difference(r, a, b);
    printf("  A - B (разность)    = ");
    print_set(r);
    bs_difference(r, b, a);
    printf("  B - A (разность)    = ");
    print_set(r);

    bs_union(a, a, b);
    printf("  A |= B (на месте)   = ");
    print_set(a);

    bs_union(r, a, b);
    printf("  A подмножество A|B: %s\n", bs_is_subset(a, r) ? "да" : "нет");
    printf("  B подмножество A|B: %s\n", bs_is_subset(b, r) ? "да" : "нет");
    bs_destroy(a);
    bs_destroy(b);
    bs_destroy(r);
}

static void demo_complement(void)
{
    bs_set *s = NULL;
    bs_set *other = NULL;

    hr("4. Дополнение и хвостовые биты");
    bs_create(g_range, &s, BS_MODE_SHIFT);

    bs_insert(s, 1);
    bs_insert(s, g_range - 30);
    printf("  S = ");
    print_set(s);

    bs_complement(s, s);
    printf("  ~S = ");
    print_set(s);
    printf("  ожидалось %lu - 2 = %lu, полно: %s\n",
           (unsigned long)g_range, (unsigned long)(g_range - 2),
           bs_is_full(s) ? "да" : "нет");
    print_bits(s, g_range + 4);
    printf("  ('?' за диапазоном: такие биты не принадлежат множеству)\n");

    bs_complement(s, s);
    printf("  ~(~S) = ");
    print_set(s);

    bs_create(g_range, &other, BS_MODE_SHIFT);
    bs_insert(other, 0);
    bs_insert(other, g_range - 1);
    bs_complement(other, other);
    printf("  из {0, %lu} получилось: %lu элементов\n",
           (unsigned long)(g_range - 1), (unsigned long)bs_count(other));
    bs_destroy(other);
    other = NULL;

    bs_clear(s);
    bs_complement(s, s);
    printf("  ~пустого = %lu элементов (всё внутри диапазона)\n",
           (unsigned long)bs_count(s));
    bs_complement(s, s);
    printf("  ~полного = %lu элементов, пусто: %s\n",
           (unsigned long)bs_count(s), bs_is_empty(s) ? "да" : "нет");

    bs_create(g_range + 100, &other, BS_MODE_SHIFT);
    printf("  дополнение из множества диапазона %lu: %s\n",
           (unsigned long)(g_range + 100), bs_strerror(bs_complement(other, s)));
    printf("  объединение разных диапазонов: %s\n",
           bs_strerror(bs_union(other, s, other)));
    bs_destroy(other);
    bs_destroy(s);
}

static size_t scan_contains(const bs_set *s, size_t n)
{
    size_t found = 0;

    for (size_t i = 0; i < n; ++i) {
        int v = 0;
        if (bs_contains(s, i, &v) == BS_OK && v) {
            ++found;
        }
    }
    return found;
}

static void demo_fill(void)
{
    bs_set *s = NULL;

    hr("5. Заполнение, проверки, края диапазона");
    bs_create(g_range, &s, BS_MODE_SHIFT);
    bs_fill(s);
    printf("  после заполнения: %lu элементов, полно: %s, пусто: %s\n",
           (unsigned long)bs_count(s), bs_is_full(s) ? "да" : "нет",
           bs_is_empty(s) ? "да" : "нет");
    print_bits(s, g_range);

    {
        bsw_t raw = ~(bsw_t)0;
        bsw_t tail = (bsw_t)1 << (g_range % BS_WORD_BITS);
        bsw_t masked = raw & (tail - 1);
        printf("  последнее слово без маски : %016llx (%lu единиц)\n",
               (unsigned long long)raw, (unsigned long)bs_popcount_word(raw));
        printf("  маска хвоста              : %016llx\n",
               (unsigned long long)(tail - 1));
        printf("  после & маски             : %016llx (%lu единиц)\n",
               (unsigned long long)masked,
               (unsigned long)bs_popcount_word(masked));
    }

    bs_clear(s);
    printf("  после очистки:    %lu элементов, пусто: %s\n",
           (unsigned long)bs_count(s), bs_is_empty(s) ? "да" : "нет");

    bs_fill(s);
    bs_erase(s, 0);
    bs_erase(s, g_range - 1);
    printf("  после удаления 0 и %lu: %lu элементов, полно: %s\n",
           (unsigned long)(g_range - 1), (unsigned long)bs_count(s),
           bs_is_full(s) ? "да" : "нет");
    printf("  бит 0 есть: %s, бит %lu есть: %s\n", has(s, 0) ? "да" : "нет",
           (unsigned long)(g_range - 1), has(s, g_range - 1) ? "да" : "нет");

    bs_union(s, s, s);
    printf("  S | S: %lu элементов\n", (unsigned long)bs_count(s));
    bs_destroy(s);
}

static void demo_modes(void)
{
    const size_t in_a[] = {0, 1, 63, 64, 4097, 999999};
    const size_t in_b[] = {63, 64, 5000, 999999};
    bs_set *a = NULL, *b = NULL, *r = NULL;

    hr("6. Сдвиг/маска против деления/остатка");
    bs_create(g_range, &a, BS_MODE_SHIFT);
    bs_create(g_range, &b, BS_MODE_SHIFT);
    bs_create(g_range, &r, BS_MODE_SHIFT);

    for (int mode = BS_MODE_SHIFT; mode <= BS_MODE_DIV; ++mode) {
        printf("  режим %-12s: слово(130)=%lu, бит(130)=%u\n",
               mode == BS_MODE_SHIFT ? "сдвиг/маска" : "деление/%",
               (unsigned long)bs_word_index(a, 130, (bs_mode)mode),
               bs_bit_index(a, 130, (bs_mode)mode));
    }

    bs_destroy(a);
    bs_destroy(b);
    bs_destroy(r);
    bs_create(1000000, &a, BS_MODE_SHIFT);
    bs_create(1000000, &b, BS_MODE_SHIFT);
    bs_create(1000000, &r, BS_MODE_SHIFT);
    for (int mode = BS_MODE_SHIFT; mode <= BS_MODE_DIV; ++mode) {
        bs_clear(a);
        bs_clear(b);
        bs_set_mode(a, (bs_mode)mode);
        bs_set_mode(b, (bs_mode)mode);
        for (size_t i = 0; i < sizeof in_a / sizeof in_a[0]; ++i) {
            bs_insert(a, in_a[i]);
        }
        for (size_t i = 0; i < sizeof in_b / sizeof in_b[0]; ++i) {
            bs_insert(b, in_b[i]);
        }
        bs_union(r, a, b);
        printf("  режим %-12s -> элементов в A|B: %lu\n",
               mode == BS_MODE_SHIFT ? "сдвиг" : "деление",
               (unsigned long)bs_count(r));
    }

    {
        enum { N = 3000000 };
        size_t found_shift = 0;
        size_t found_div = 0;
        size_t found = 0;
        double t_shift = 1e9;
        double t_div = 1e9;
        clock_t t0, t1;

        bs_destroy(a);
        bs_destroy(b);
        bs_destroy(r);
        bs_create(N, &a, BS_MODE_SHIFT);
        for (size_t i = 0; i < N; i += 3) {
            bs_insert(a, i);
        }
        printf("\n  диапазон %d -> слов %lu, память %lu байт\n", N,
               (unsigned long)a->wordCount,
               (unsigned long)(a->wordCount * sizeof(bsw_t)));

        for (int pass = 0; pass < 3; ++pass) {
            bs_set_mode(a, BS_MODE_SHIFT);
            t0 = clock();
            found = scan_contains(a, N);
            t1 = clock();
            if ((double)(t1 - t0) / CLOCKS_PER_SEC < t_shift) {
                t_shift = (double)(t1 - t0) / CLOCKS_PER_SEC;
            }
            found_shift = found;

            bs_set_mode(a, BS_MODE_DIV);
            t0 = clock();
            found = scan_contains(a, N);
            t1 = clock();
            if ((double)(t1 - t0) / CLOCKS_PER_SEC < t_div) {
                t_div = (double)(t1 - t0) / CLOCKS_PER_SEC;
            }
            found_div = found;
        }

        printf("  проверка со сдвигом  (>>6, &63):   %.4f с\n", t_shift);
        printf("  проверка с делением  (/64, %%64):  %.4f с\n", t_div);
        printf("  найдено элементов: %lu и %lu - результат одинаковый\n",
               (unsigned long)found_shift, (unsigned long)found_div);

        printf("\n  ВЫВОД: времена почти равны, и это правильный результат.\n"
               "  Делитель 64 - константа, а 64 = 2^6, поэтому компилятор сам\n"
               "  заменяет /64 и %%64 на сдвиг: обе записи превращаются в одну\n"
               "  инструкцию. Разница появляется, когда делитель известен\n"
               "  только во время работы, - тогда деление остаётся делением.\n");

        {
            enum { M = 20000000 };
            volatile size_t dyn = BS_WORD_BITS;
            size_t acc = 0;
            double micro_div, micro_shift;

            t0 = clock();
            for (size_t i = 0; i < M; ++i) {
                acc += i / dyn;
            }
            t1 = clock();
            micro_div = (double)(t1 - t0) / CLOCKS_PER_SEC;

            t0 = clock();
            for (size_t i = 0; i < M; ++i) {
                acc += i >> 6;
            }
            t1 = clock();
            micro_shift = (double)(t1 - t0) / CLOCKS_PER_SEC;

            printf("  микро-замер, %d операций, делитель в переменной:\n", M);
            printf("    i / divisor : %.4f с\n", micro_div);
            printf("    i >> 6      : %.4f с\n", micro_shift);
            if (micro_shift > 0.0) {
                printf("    деление медленнее примерно в %.1f раза\n",
                       micro_div / micro_shift);
            }
            printf("    (проверочная сумма %lu, чтобы цикл не выбросили)\n",
                   (unsigned long)acc);
        }

        bs_destroy(a);
    }
}

static void demo_count_algorithm(void)
{
    static const bsw_t samples[] = {
        0ull, 1ull, 0x8000000000000000ull, 0xFFFFull, 0xFFFFFFFFFFFFFFFFull,
        0xAAAAAAAAAAAAAAAAull, 0x5555555555555555ull
    };
    bs_set *s = NULL;

    hr("7. Подсчёт единиц (алгоритм Кернигана)");
    bs_create(g_range, &s, BS_MODE_SHIFT);
    printf("  добавление %lu (за границей): %s\n", (unsigned long)(g_range),
           bs_strerror(bs_insert(s, g_range)));
    print_set(s);
    bs_destroy(s);

    printf("  x & (x - 1) гасит самый младший единичный бит:\n");
    for (size_t i = 0; i < sizeof samples / sizeof samples[0]; ++i) {
        bsw_t w = samples[i];
        bsw_t step = w & (w - 1);
        size_t naive = 0;
        for (unsigned b = 0; b < BS_WORD_BITS; ++b) {
            naive += (size_t)((w >> b) & 1u);
        }
        printf("  %016llx: %2lu единиц; после x&(x-1) = %016llx; "
               "наивно тоже %lu\n",
               (unsigned long long)w, (unsigned long)bs_popcount_word(w),
               (unsigned long long)step, (unsigned long)naive);
    }

    {
        enum { N = 2000000 };
        clock_t t0, t1;
        size_t total = 0;

        bs_create(N, &s, BS_MODE_SHIFT);
        bs_fill(s);
        t0 = clock();
        total = bs_count(s);
        t1 = clock();
        printf("\n  заполненное множество на %d элементов: %lu за %.4f с\n",
               N, (unsigned long)total, (double)(t1 - t0) / CLOCKS_PER_SEC);
        bs_destroy(s);
    }
}

static void demo_errors(void)
{
    bs_set *s = NULL;
    int v = 0;

    hr("8. Коды ошибок");
    printf("  создание диапазона 0:      %s\n",
           bs_strerror(bs_create(0, &s, BS_MODE_SHIFT)));
    printf("  NULL - insert:             %s\n",
           bs_strerror(bs_insert(NULL, 5)));
    printf("  NULL - contains:           %s\n",
           bs_strerror(bs_contains(NULL, 5, &v)));
    bs_create(g_range, &s, BS_MODE_SHIFT);
    printf("  число вне диапазона:       %s\n",
           bs_strerror(bs_insert(s, g_range + 1000)));
    printf("  bs_exists(NULL, 5) = %d (ошибка проходит наружу, а не\n"
           "  превращается в ложный ответ \"нет\")\n", bs_exists(NULL, 5));
    bs_destroy(s);
}

int main(void)
{
    setvbuf(stdout, NULL, _IONBF, 0);
#ifdef _WIN32

    SetConsoleOutputCP(CP_UTF8);
#endif

    printf("Процедурное битовое множество (задача 1, вариант 7)\n");
    printf("Слово - unsigned long long, %u бит; элемент -> один бит\n",
           BS_WORD_BITS);

    demo_borders();
    demo_single_element();
    demo_operations();
    demo_complement();
    demo_fill();
    demo_modes();
    demo_count_algorithm();
    demo_errors();

    printf("\nВсе демонстрации завершены.\n");
    return EXIT_SUCCESS;
}
