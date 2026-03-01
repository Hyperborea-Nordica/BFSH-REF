@echo off
REM Скрипт сборки BlowFish CLI для Windows
REM Требует установленный компилятор Microsoft Visual C++ или MinGW

echo Сборка BlowFish CLI...
echo.

REM Попытка использовать cl (MSVC)
where cl >nul 2>nul
if %errorlevel% equ 0 (
    echo Используется компилятор MSVC
    cl /O2 /W3 /Fe:bfcli.exe bfcli.c blowfish.lib /link /SUBSYSTEM:CONSOLE
    if %errorlevel% equ 0 (
        echo.
        echo Сборка успешна! Создан файл bfcli.exe
        echo.
        goto :end
    )
)

REM Попытка использовать gcc (MinGW)
where gcc >nul 2>nul
if %errorlevel% equ 0 (
    echo Используется компилятор MinGW GCC
    gcc -O2 -Wall -o bfcli.exe bfcli.c blowfish.lib
    if %errorlevel% equ 0 (
        echo.
        echo Сборка успешна! Создан файл bfcli.exe
        echo.
        goto :end
    )
)

echo.
echo ОШИБКА: Компилятор не найден!
echo.
echo Установите один из следующих компиляторов:
echo   - Microsoft Visual C++ (установите Visual Studio или Build Tools)
echo   - MinGW (https://www.mingw-w64.org/)
echo.
echo Для использования MSVC запустите этот скрипт из Developer Command Prompt
echo.

:end
pause

