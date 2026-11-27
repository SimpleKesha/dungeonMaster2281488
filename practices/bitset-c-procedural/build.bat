@echo off
rem ==========================================================
rem  Сборка демонстрационной программы (задача 1, C11)
rem  Нужен GCC/MinGW или MSVC. Результат: build\bitset_demo.exe
rem ==========================================================
setlocal
cd /d "%~dp0"
if not exist build mkdir build

where gcc >nul 2>nul
if %errorlevel%==0 goto gcc

rem --- второй вариант: MSVC (cl.exe из Developer Prompt) ---
where cl >nul 2>nul
if %errorlevel%==0 goto msvc

echo Не найден ни gcc, ни cl. Установите GCC (MinGW-w64) или запустите из Developer Command Prompt.
exit /b 1

:gcc
echo [GCC] сборка...
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 -o build\bitset_demo.exe src\bitset.c src\main.c
if errorlevel 1 (
    echo Ошибка сборки.
    exit /b 1
)
echo Готово: build\bitset_demo.exe
echo Запуск:
build\bitset_demo.exe
exit /b 0

:msvc
echo [MSVC] сборка...
cl /nologo /std:c11 /W4 /O2 /Fe:build\bitset_demo.exe src\bitset.c src\main.c
if errorlevel 1 (
    echo Ошибка сборки.
    exit /b 1
)
echo Готово: build\bitset_demo.exe
build\bitset_demo.exe
exit /b 0
