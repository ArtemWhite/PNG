# Лабораторная работа №4. PNG

[![CI/CD](../../actions/workflows/classroom.yml/badge.svg?branch=main&event=workflow_dispatch)](../../actions/workflows/classroom.yml)

Конвертер PNG-изображений на C (стандарт C17) с использованием библиотеки **libpng**. Программа читает входной PNG-файл, анализирует его цветовой тип и преобразует в другой формат по следующей логике:

- **Grayscale** → RGB (каждый пиксель разворачивается: R = G = B = серый)
- **Palette** → RGB (индексы палитры заменяются реальными цветами)
- **RGB** → если все пиксели серые (R = G = B) → остаётся RGB; иначе → конвертируется в **Palette** (индексированная палитра, до 256 уникальных цветов)

## Поддерживаемые форматы

| Входной тип | Выходной тип | Описание |
|---|---|---|
| `PNG_COLOR_TYPE_GRAY` | RGB | Серый канал дублируется в R, G, B |
| `PNG_COLOR_TYPE_PALETTE` | RGB | Индексы заменяются цветами из палитры |
| `PNG_COLOR_TYPE_RGB` (серый) | RGB | Проход без изменений (R = G = B для всех пикселей) |
| `PNG_COLOR_TYPE_RGB` (цветной) | Palette | Квантование в палитру ≤ 256 цветов |

## Зависимости

- **libpng** — чтение и запись PNG
- **zlib** — сжатие/распаковка (зависимость libpng)
- **CMake** ≥ 3.29 — система сборки
- **vcpkg** — пакетный менеджер для установки libpng и zlib (включён в репозиторий)

## Структура проекта

```
.
├── src/
│   ├── main.c            # Точка входа: загрузка PNG, выбор стратегии конвертации
│   ├── image_process.c   # Логика конвертации: grayscale/palette/RGB → выходной формат
│   └── utils.c           # I/O: загрузка/сохранение PNG через libpng, работа с цветами
├── include/
│   ├── image_process.h   # Сигнатуры конвертации и тип RGBColor
│   └── utils.h           # Сигнатуры I/O и вспомогательных функций
├── CMakeLists.txt         # Конфигурация сборки (CMake + vcpkg)
├── vcpkg/                 # Локальная установка vcpkg (libpng, zlib)
└── .github/workflows/    # CI/CD пайплайн
```

## Сборка и запуск

### Сборка через CMake

```bash
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=../vcpkg/scripts/buildsystems/vcpkg.cmake
cmake --build .
```

### Запуск

```bash
./program.exe <input.png> <output.png>
```

### Примеры

```bash
# Grayscale → RGB
./program.exe gray_input.png output.png

# Palette → RGB
./program.exe indexed_input.png output.png

# Цветной RGB → Palette (если ≤ 256 цветов)
./program.exe colorful_input.png output.png

# Серый RGB → RGB (проход)
./program.exe bw_input.png output.png
```

## Алгоритм работы

1. **Загрузка** — `load_png_file()` открывает PNG через `libpng`, читает заголовок (ширина, высота, цветовой тип, битовая глубина), проверяет что `bit_depth == 8`, и при наличии извлекает палитру.
2. **Обработка ошибок** — используется `setjmp`/`longjmp` для перехвата ошибок libpng.
3. **Конвертация** — в зависимости от `color_type`:
   - `GRAY` → построчное копирование R=G=B=gray
   - `PALETTE` → поиск цвета по индексу в палитре, запись RGB
   - `RGB` → проверка на «серость» (`are_colors_equal`); если серый — RGB без изменений, иначе — сбор уникальных цветов и построение палитры
4. **Сохранение** — `save_png_file()` записывает выходной PNG через `libpng` с соответствующей структурой (RGB или Palette+PLTE)

## Обработка ошибок

| Ситуация | Реакция |
|---|---|
| Неверное число аргументов | `stderr` + exit 1 |
| Файл не найден | `stderr` + exit 1 |
| `bit_depth` ≠ 8 | `stderr` + exit 1 |
| Неподдерживаемый цветовой тип | `stderr` + exit 1 |
| Более 256 уникальных цветов в RGB | `stderr` + exit 1 |
| Ошибка выделения памяти | `stderr` + освобождение ресурсов + exit 1 |
| Ошибка libpng (чтение/запись) | `longjmp` в обработчик + освобождение ресурсов |

## CI/CD

Пайплайн из трёх стадий: проверка форматирования (`clang-format`) → сборка и тестирование → сводный отчёт.

### Матрица тестирования

- **ОС:** Linux (Ubuntu 22.04), Windows Server 2019, macOS 14
- **Компиляторы:** GCC 11, Clang 18, MSVC 2019, AppleClang 18
- **Конфигурации:** Release, Debug, AddressSanitized, LeakSanitized, UndefinedBehaviorSanitized, ThreadSanitized, MemorySanitized

### Категории тестов

| Категория | Описание |
|---|---|
| `PALETTE2RGB` | Палитра → RGB |
| `GRAY2RGB` | Оттенки серого → RGB |
| `RGB2PALETTE` | RGB → палитра (квантование) |
| `RGB2GRAY` | RGB → серый (R = G = B) |
| `NEG` | Негативные тесты (ошибочные входные данные) |
