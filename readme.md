# PONG — кроссплатформенная ретро-игра

Семестровый проект. Амелин Д. А., ИКБО-71-23, РТУ МИРЭА.

Прототип: *Pong* Wendell Bitter (Apple II, Integer BASIC, 7.07.1977), каталог old-games.ru.
Сохранены поле 40×40, режимы PONG и HANDBALL, 6 размеров ракетки, отскок по зоне удара, счёт до 15.
Упрощения: постоянная скорость, клавиши вместо аналоговых paddle, упрощённый звук.

## Архитектура
    logic/pong.lua    игровая логика на подмножестве Lua, не зависит от платформы
    core/script.cpp   интерпретатор на C++17: лексер, парсер, обход дерева
    core/game.cpp     интерфейс игры, формирование кадра 40×40
    platform/         term.cpp (Linux/Unix, Windows), web.cpp (WASM)

### Язык
Функции с параметрами и `return`, `local`, `if/elseif/else`, `while`, целые и логические значения,
`+ - * // %`, сравнения, `and or not`, `rnd(n)`, `beep()`.
Отличия от Lua: нет таблиц, строк и дробных чисел; `local` действует до конца функции;
чтение неизвестной переменной — ошибка. Шаги, рекурсия и вложенность ограничены.

## Сборка и запуск
Нужны make, компилятор C++17, xxd.

    make && ./pong                      # Linux / Unix
    make CXX=g++ && ./pong.exe           # Windows (MSYS2)
    make web && python3 -m http.server -d web   # Emscripten, http://localhost:8000

Управление: W/S, I/K — ракетки; 1–6 — размер; H — режим; R — заново; Q — выход.
В браузере также мышь и касания.

## Тесты
- `make test` — модульные (интерпретатор), интеграционные (отскок, гол), тестирование свойств
  (300 случайных партий по 1000 шагов: мяч и ракетки в поле, счёт растёт не более чем на 1).
- `make fuzz` — фаззинг интерпретатора (libFuzzer, clang).
- CI: Linux x86-64, Windows, сборка WASM, тесты на s390x (big-endian) в QEMU.

## Платформы
| Требование | Реализация |
|---|---|
| Процессоры | x86-64 (64 бита, LE), wasm32 (32 бита); тесты на s390x (BE) |
| ОС, 3 категории | Unix, Windows, Web |
| Графика | терминал ANSI, canvas |
| Ввод | клавиатура, мышь, touch |

curl -L -o %TEMP%\sdl3.tar.gz https://github.com/libsdl-org/SDL/releases/download/release-3.4.18/SDL3-devel-3.4.18-mingw.tar.gz
mkdir C:\SDL3
tar -xf %TEMP%\sdl3.tar.gz -C C:\SDL3
curl -L -o %TEMP%\lua.tar.gz https://github.com/lua/lua/archive/refs/tags/v5.4.7.tar.gz
tar -xf %TEMP%\lua.tar.gz -C C:\

dir C:\SDL3\SDL3-3.4.18\x86_64-w64-mingw32\include\SDL3\SDL.h
dir C:\lua-5.4.7\onelua.c

set GCC=C:\msys64\ucrt64\bin\gcc.exe
cd C:\pinpong
set SDL=C:\SDL3\SDL3-3.4.18\x86_64-w64-mingw32
"%GCC%" -std=c11 -O2 -DMAKE_LIB main.c C:\lua-5.4.7\onelua.c -o program.exe -IC:\lua-5.4.7 -I%SDL%\include -L%SDL%\lib -lSDL3 -lm
copy %SDL%\bin\SDL3.dll .
program.exe

"%GCC%" -std=c11 -O2 -DMAKE_LIB main.c C:\lua-5.4.7\onelua.c -o program.exe -IC:\lua-5.4.7 -I%SDL%\include -L%SDL%\lib -lSDL3 -lm
