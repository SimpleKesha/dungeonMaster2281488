#include "console.hpp"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {

bool g_colors = false;

} // namespace

namespace console {

void setup() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (out != INVALID_HANDLE_VALUE && GetConsoleMode(out, &mode)) {
        // Виртуальный терминал — это то, что заставляет консоль понимать
        // escape-последовательности цвета.
        if (SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0) {
            g_colors = true;
        }
    }
#else
    g_colors = true;
#endif
}

bool colors() {
    return g_colors;
}

} // namespace console
