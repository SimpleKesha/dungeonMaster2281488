@echo off
rem Сборка игры без CMAKE: g++ из MinGW.
rem Результат: build\dungeon.exe
setlocal
cd /d "%~dp0"

where g++ >nul 2>nul
if errorlevel 1 (
    echo Не найден g++. Установите MinGW-w64 или соберите через CMake.
    exit /b 1
)

if not exist build mkdir build

g++ -std=c++17 -Wall -Wextra -pedantic -O2 -Iinclude ^
    src\console.cpp src\creature.cpp src\exit_search.cpp src\game.cpp src\hero.cpp ^
    src\level_generator.cpp src\map.cpp src\map_view.cpp src\monster.cpp ^
    src\monster_list.cpp src\move_rule.cpp src\queries.cpp src\main.cpp ^
    -o build\dungeon.exe

if errorlevel 1 (
    echo Сборка не удалась.
    exit /b 1
)

echo Готово: build\dungeon.exe
echo Запуск: build\dungeon.exe levels\arena.txt
exit /b 0
