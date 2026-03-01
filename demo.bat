@echo off
chcp 65001 > nul
echo ═══════════════════════════════════════════════════════════
echo    BlowFish CLI - Демонстрация возможностей
echo ═══════════════════════════════════════════════════════════
echo.

REM Проверка наличия утилиты
if not exist bfcli.exe (
    echo [ОШИБКА] bfcli.exe не найден!
    echo Запустите build_standalone.bat для сборки
    pause
    exit /b 1
)

echo [1/6] Показываем версию утилиты
echo ─────────────────────────────────────────────────────────────
bfcli.exe --version
echo.
pause

echo.
echo [2/6] Создаём тестовый файл
echo ─────────────────────────────────────────────────────────────
echo Это демонстрационный файл для шифрования Blowfish. > demo_test.txt
echo Bruce Schneier's algorithm from Applied Cryptography book. >> demo_test.txt
echo Тестируем русский текст! >> demo_test.txt
type demo_test.txt
echo.
echo Создан файл: demo_test.txt
pause

echo.
echo [3/6] Шифруем файл в режиме CBC с случайным IV
echo ─────────────────────────────────────────────────────────────
bfcli.exe -e -i demo_test.txt -o demo_encrypted.enc -p DemoPassword123 -m cbc -r -V > demo_iv.txt
type demo_iv.txt
echo.
echo IV сохранён в файл: demo_iv.txt
pause

echo.
echo [4/6] Проверяем размеры файлов
echo ─────────────────────────────────────────────────────────────
dir demo_test.txt demo_encrypted.enc | find "demo_"
pause

echo.
echo [5/6] Извлекаем IV из лога и дешифруем
echo ─────────────────────────────────────────────────────────────
for /f "tokens=3" %%i in ('type demo_iv.txt ^| find "IV:"') do set DEMO_IV=%%i
echo Используем IV: %DEMO_IV%
echo.
bfcli.exe -d -i demo_encrypted.enc -o demo_decrypted.txt -p DemoPassword123 -m cbc -v %DEMO_IV% -V
pause

echo.
echo [6/6] Сравниваем оригинал и расшифрованный файл
echo ─────────────────────────────────────────────────────────────
echo.
echo === Расшифрованное содержимое ===
type demo_decrypted.txt
echo.
echo === Сравнение файлов ===
fc /b demo_test.txt demo_decrypted.txt
if %ERRORLEVEL% EQU 0 (
    echo.
    echo ✅ УСПЕХ! Файлы идентичны!
    echo ✅ Шифрование и дешифрование работают корректно!
) else (
    echo.
    echo ❌ ОШИБКА! Файлы отличаются!
)
echo.
pause

echo.
echo ═══════════════════════════════════════════════════════════
echo   Демонстрация завершена!
echo ═══════════════════════════════════════════════════════════
echo.
echo Созданные файлы:
echo   - demo_test.txt (оригинал)
echo   - demo_encrypted.enc (зашифрованный)
echo   - demo_decrypted.txt (расшифрованный)
echo   - demo_iv.txt (информация о шифровании)
echo.
set /p CLEANUP=Удалить тестовые файлы? (Y/N): 
if /i "%CLEANUP%"=="Y" (
    del demo_test.txt demo_encrypted.enc demo_decrypted.txt demo_iv.txt
    echo Файлы удалены.
) else (
    echo Файлы сохранены для изучения.
)
echo.
echo Для получения справки запустите: bfcli.exe -h
echo Примеры использования см. в файле: ПРИМЕРЫ.md
echo.
pause

