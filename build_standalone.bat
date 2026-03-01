@echo off
REM Скрипт сборки самодостаточной версии BlowFish CLI для Windows
REM Работает с любым компилятором (MSVC или MinGW)

echo ============================================
echo Сборка BlowFish CLI (Standalone Version)
echo ============================================
echo.

REM Попытка использовать cl (MSVC)
where cl >nul 2>nul
if %errorlevel% equ 0 (
    echo [*] Используется компилятор MSVC
    echo [*] Компиляция...
    cl /O2 /W3 /Fe:bfcli.exe bfcli.c bf_impl.c /link /SUBSYSTEM:CONSOLE
    if %errorlevel% equ 0 (
        echo.
        echo ============================================
        echo [OK] Сборка успешна! Создан файл bfcli.exe
        echo ============================================
        echo.
        echo Попробуйте:
        echo   bfcli.exe --version
        echo   bfcli.exe -h
        echo.
        goto :end
    ) else (
        echo [ERROR] Ошибка компиляции с MSVC
        goto :error
    )
)

REM Попытка использовать gcc (MinGW)
where gcc >nul 2>nul
if %errorlevel% equ 0 (
    echo [*] Используется компилятор MinGW GCC
    echo [*] Компиляция...
    gcc -O2 -Wall -o bfcli.exe bfcli.c bf_impl.c
    if %errorlevel% equ 0 (
        echo.
        echo ============================================
        echo [OK] Сборка успешна! Создан файл bfcli.exe
        echo ============================================
        echo.
        echo Попробуйте:
        echo   bfcli.exe --version
        echo   bfcli.exe -h
        echo.
        goto :end
    ) else (
        echo [ERROR] Ошибка компиляции с GCC
        goto :error
    )
)

:error
echo.
echo ============================================
echo [ERROR] Компилятор не найден!
echo ============================================
echo.
echo Установите один из следующих компиляторов:
echo   - Microsoft Visual C++ (Visual Studio или Build Tools)
echo   - MinGW-w64 (https://www.mingw-w64.org/)
echo.
echo Для MSVC: запустите из Developer Command Prompt
echo.
pause
exit /b 1

:end
pause

