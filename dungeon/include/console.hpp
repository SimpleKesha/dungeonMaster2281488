#pragma once

// Настройка консоли: кодировка UTF-8 и поддержка ANSI-цветов.
// Если вывод перенаправлен в файл или конвейер, цвета отключаются,
// чтобы в тексте не было служебных последовательностей.
namespace console {

void setup();
bool colors();

// Цвета в виде escape-последовательностей. Если цвета недоступны,
// каждая функция возвращает пустую строку, и текст печатается как обычно.
inline const char* reset() { return colors() ? "\x1b[0m" : ""; }
inline const char* bold() { return colors() ? "\x1b[1m" : ""; }
inline const char* dim() { return colors() ? "\x1b[90m" : ""; }
inline const char* red() { return colors() ? "\x1b[91m" : ""; }
inline const char* green() { return colors() ? "\x1b[92m" : ""; }
inline const char* yellow() { return colors() ? "\x1b[93m" : ""; }
inline const char* blue() { return colors() ? "\x1b[94m" : ""; }
inline const char* magenta() { return colors() ? "\x1b[95m" : ""; }
inline const char* cyan() { return colors() ? "\x1b[96m" : ""; }
inline const char* white() { return colors() ? "\x1b[97m" : ""; }

} // namespace console
