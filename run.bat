@echo off
chcp 65001 >nul
setlocal enabledelayedexpansion

echo.
echo === Запуск всех тестов ===

if not exist build mkdir build
cd build
cmake .. -G "MinGW Makefiles" >nul
cmake --build . >nul
cd ..

if exist build\lab2.exe (
    set EXE=build\lab2.exe
) else if exist build\Release\lab2.exe (
    set EXE=build\Release\lab2.exe
) else if exist build\Debug\lab2.exe (
    set EXE=build\Debug\lab2.exe
) else (
    echo Не найден исполняемый файл lab2.exe
    pause
    exit /b
)

for %%f in (test\*.txt) do (
    echo -----------------------------------------
    echo Тест: %%~nxf
    "%EXE%" %%f 4 2
    echo -----------------------------------------
)

echo.
pause
