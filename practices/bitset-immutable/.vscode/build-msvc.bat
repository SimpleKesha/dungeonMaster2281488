@echo off
rem ============================================================
rem  Сборка задачи 3 (C++17) компилятором MSVC из Visual Studio.
rem  Использование:  build-msvc.bat [Debug|Release]
rem  Вызывается из VS Code через .vscode\tasks.json,
rem  но можно запускать и вручную из этой папки.
rem ============================================================
setlocal
cd /d "%~dp0.."

set "CFG=%~1"
if "%CFG%"=="" set "CFG=Debug"

rem --- ищем Visual Studio через vswhere, чтобы путь не был зашит ---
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

rem --- флаги оптимизации по конфигурации ---
if /I "%CFG%"=="Release" (set "OPT=/O2 /DNDEBUG /MD") else (set "OPT=/Od /Zi /D_DEBUG /MDd")

if not exist "build\obj\%CFG%" mkdir "build\obj\%CFG%"
if not exist "build\x64\%CFG%" mkdir "build\x64\%CFG%"

echo [MSVC] задача 3, конфигурация %CFG%
rem /std:c++17 - требование задания; /utf-8 - исходники в UTF-8
cl /nologo /W4 /utf-8 /std:c++17 /EHsc %OPT% ^
   /Fo:build\obj\%CFG%\ ^
   /Fe:build\x64\%CFG%\bitset_demo.exe ^
   src\immutable_bitset.cpp src\main.cpp
if errorlevel 1 (
    echo Сборка не удалась.
    exit /b 1
)
echo Готово: build\x64\%CFG%\bitset_demo.exe
exit /b 0

:novs
echo Не найден Visual Studio с компонентом C++.
echo Установите Visual Studio 2022 с рабочей нагрузкой "Разработка классических приложений на C++".
exit /b 1
