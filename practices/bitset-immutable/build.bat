@echo off
rem ==========================================================
rem  Сборка демонстрационной программы (задача 3, C++17)
rem  Нужен g++ (MinGW-w64) или MSVC. Результат: build\bitset_demo.exe
rem ==========================================================
setlocal
cd /d "%~dp0"
if not exist build mkdir build

where g++ >nul 2>nul
if %errorlevel%==0 goto gxx

where cl >nul 2>nul
if %errorlevel%==0 goto msvc

echo Не найден ни g++, ни cl. Установите MinGW-w64 или запустите из Developer Command Prompt.
exit /b 1

:gxx
echo [g++] сборка...
g++ -std=c++17 -Wall -Wextra -Wpedantic -O2 -o build\bitset_demo.exe src\immutable_bitset.cpp src\main.cpp
if errorlevel 1 (
    echo Ошибка сборки.
    exit /b 1
)
echo Готово: build\bitset_demo.exe
build\bitset_demo.exe
exit /b 0

:msvc
echo [MSVC] сборка...
cl /nologo /std:c++17 /EHsc /W4 /O2 /utf-8 /Fe:build\bitset_demo.exe /Fo:build\ src\immutable_bitset.cpp src\main.cpp
if errorlevel 1 (
    echo Ошибка сборки.
    exit /b 1
)
echo Готово: build\bitset_demo.exe
build\bitset_demo.exe
exit /b 0
