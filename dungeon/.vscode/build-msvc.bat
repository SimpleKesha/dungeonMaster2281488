@echo off
rem Сборка игры компилятором MSVC (Visual Studio) — нужна для отладки
rem в VS Code: отладчик gdb не работает с кириллицей в пути, а MSVC-отладчик
rem работает. Результат: build\dungeon.exe
setlocal
cd /d "%~dp0.."

set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
set "VSDIR="
if not exist "%VSWHERE%" goto fallback
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%i"
if not "%VSDIR%"=="" goto havevs

:fallback
if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" set "VSDIR=C:\Program Files\Microsoft Visual Studio\2022\Community"
if "%VSDIR%"=="" goto novs

:havevs
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 goto novs

if not exist "build\obj" mkdir "build\obj"

echo [MSVC] сборка dungeon
cl /nologo /W4 /utf-8 /std:c++17 /EHsc /MDd /Od /Zi ^
   /Iinclude ^
   /Fo:build\obj\ ^
   /Fe:build\dungeon.exe ^
   src\console.cpp src\creature.cpp src\exit_search.cpp src\game.cpp src\hero.cpp ^
   src\level_generator.cpp src\map.cpp src\map_view.cpp src\monster.cpp ^
   src\monster_list.cpp src\move_rule.cpp src\queries.cpp src\main.cpp
if errorlevel 1 (
    echo Сборка не удалась.
    exit /b 1
)
echo Готово: build\dungeon.exe
exit /b 0

:novs
echo Не найден Visual Studio с компонентом C++.
exit /b 1
