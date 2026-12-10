<div align="center">

# MediaPlayer

**Русская версия** · **English version**

</div>

---

## 🇷🇺 Русская версия

Кроссплатформенный видео- и аудиоплеер на C++ с поддержкой плейлиста и регулируемой скорости воспроизведения.

### Возможности

- 🎬 Воспроизведение локальных видео- и аудиофайлов
- 📃 Плейлист: добавление файлов, переключение между треками
- ⏩ Регулируемая скорость воспроизведения: x0.5, x1, x1.5, x2, x2.5, x3, x3.5, x4
- ⏪ Перемотка на 10 секунд вперёд и назад
- ⏯️ Пауза и возобновление воспроизведения
- 🔊 Регулировка громкости
- 🖥️ Аппаратно ускоренный вывод видео через OpenGL

### Технологии

| Библиотека | Назначение |
|---|---|
| **Qt 5.14** | Интерфейс и вывод видео (OpenGL widget) |
| **FFmpeg** | Декодирование видео и аудио (libavcodec, libavformat, libavutil) |
| **rubberband** | Изменение скорости без искажения тона |
| **miniaudio** | Кроссплатформенный аудиовыход |

### Требования

- C++17 или выше
- Qt 5.14
- FFmpeg (с libavcodec, libavformat, libavutil)
- miniaudio
- rubberband
- CMake 3.16+

### Подготовка библиотек FFmpeg

Проект использует FFmpeg, который нужно собрать отдельно либо взять готовые бинарники из каталога `ready_made_library/`.

**1.** Склонируйте репозиторий вместе с сабмодулями (флаг `--recursive` подтягивает miniaudio):

```bash
git clone --recursive https://github.com/GhostPastR/MediaPlayer.git
cd MediaPlayer
```

**2.** Создайте каталог `libs/ffmpeg/` вручную — в репозитории его нет.

**3.** Подготовьте библиотеки FFmpeg. Выберите один из вариантов:

**Вариант A — готовые библиотеки из репозитория** (если они подходят под вашу систему):
- для 64-битной системы скопируйте содержимое `ready_made_library/` в `libs/ffmpeg/x64/`;
- для 32-битной системы — в `libs/ffmpeg/x86/`.

**Вариант B — сборка FFmpeg самостоятельно**, если готовые библиотеки не подходят. После сборки разместите заголовки и библиотеки по тому же пути: `libs/ffmpeg/x64/` или `libs/ffmpeg/x86/`.

**4.** Итоговая структура:

```text
MediaPlayer/
└── libs/
    └── ffmpeg/
        ├── x64/    # для 64-битной системы
        └── x86/    # для 32-битной системы
```

> ⚠️ Разрядность каталога (x64 / x86) должна совпадать с разрядностью вашей системы и сборки Qt.

### Сборка проекта

Проект собирается через CMake — как в Qt Creator, так и из командной строки.

#### Через Qt Creator (рекомендуется)

1. Запустите Qt Creator и откройте файл `CMakeLists.txt` (**File → Open File or Project**).
2. Выберите kit, соответствующий разрядности подготовленных библиотек FFmpeg (x64 или x86).
3. Нажмите **Configure Project**.
4. Соберите проект (**Build → Build Project**) и запустите (**Run**).

> Qt Creator сам вызывает CMake, поэтому отдельно настраивать систему сборки не нужно.

#### Через командную строку (CMake)

```bash
mkdir build
cd build
cmake ..
cmake --build .
```

При необходимости укажите путь к Qt и генератор, например:

```bash
cmake .. -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH="C:/Qt/5.14.2/mingw73_64"
cmake --build .
```

> Путь к FFmpeg в `CMakeLists.txt` должен указывать на `libs/ffmpeg/x64` или `libs/ffmpeg/x86` в соответствии с разрядностью сборки.

### Структура проекта

```text
MediaPlayer/
├── icon/                  # Иконки приложения
├── libs/ffmpeg/           # Библиотеки FFmpeg (создаётся вручную: x64 / x86)
├── ready_made_library/    # Готовые библиотеки FFmpeg
├── src/                   # Исходный код
├── submodule/             # Сабмодули (miniaudio)
├── CMakeLists.txt         # Система сборки
└── LICENSE
```

### Управление

| Действие | Клавиша / элемент |
|---|---|
| Пауза / воспроизведение | `Пробел` |
| Перемотка на 10 сек назад | `←` |
| Перемотка на 10 сек вперёд | `→` |
| Изменение скорости | Выпадающий список x0.5–x4 |
| Громкость | Регулятор громкости |

### Лицензия

Проект распространяется под лицензией из файла [LICENSE](LICENSE).

---

## 🇬🇧 English version

A cross-platform video and audio player written in C++ with playlist support and adjustable playback speed.

### Features

- 🎬 Playback of local video and audio files
- 📃 Playlist: add files and switch between tracks
- ⏩ Adjustable playback speed: x0.5, x1, x1.5, x2, x2.5, x3, x3.5, x4
- ⏪ Seek 10 seconds forward and backward
- ⏯️ Pause and resume playback
- 🔊 Volume control
- 🖥️ Hardware-accelerated video output via OpenGL

### Technologies

| Library | Purpose |
|---|---|
| **Qt 5.14** | UI and video output (OpenGL widget) |
| **FFmpeg** | Video and audio decoding (libavcodec, libavformat, libavutil) |
| **rubberband** | Speed change without pitch distortion |
| **miniaudio** | Cross-platform audio output |

### Requirements

- C++17 or later
- Qt 5.14
- FFmpeg (with libavcodec, libavformat, libavutil)
- miniaudio
- rubberband
- CMake 3.16+

### Preparing the FFmpeg libraries

The project uses FFmpeg, which must be built separately or taken from the prebuilt binaries in the `ready_made_library/` directory.

**1.** Clone the repository with submodules (the `--recursive` flag pulls in miniaudio):

```bash
git clone --recursive https://github.com/GhostPastR/MediaPlayer.git
cd MediaPlayer
```

**2.** Create the `libs/ffmpeg/` directory manually — it is not part of the repository.

**3.** Prepare the FFmpeg libraries. Choose one of the options:

**Option A — prebuilt libraries from the repository** (if they match your system):
- for a 64-bit system, copy the contents of `ready_made_library/` into `libs/ffmpeg/x64/`;
- for a 32-bit system, copy them into `libs/ffmpeg/x86/`.

**Option B — build FFmpeg yourself** if the prebuilt libraries don't fit. After building, place the headers and libraries in the same path: `libs/ffmpeg/x64/` or `libs/ffmpeg/x86/`.

**4.** The resulting structure:

```text
MediaPlayer/
└── libs/
    └── ffmpeg/
        ├── x64/    # for 64-bit systems
        └── x86/    # for 32-bit systems
```

> ⚠️ The directory (x64 / x86) must match the architecture of your system and your Qt build.

### Building the project

The project is built with CMake — both in Qt Creator and from the command line.

#### Using Qt Creator (recommended)

1. Launch Qt Creator and open `CMakeLists.txt` (**File → Open File or Project**).
2. Select a kit that matches the architecture of the prepared FFmpeg libraries (x64 or x86).
3. Click **Configure Project**.
4. Build the project (**Build → Build Project**) and run it (**Run**).

> Qt Creator invokes CMake itself, so no separate build system setup is required.

#### Using the command line (CMake)

```bash
mkdir build
cd build
cmake ..
cmake --build .
```

If needed, specify the Qt path and the generator, for example:

```bash
cmake .. -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH="C:/Qt/5.14.2/mingw73_64"
cmake --build .
```

> The FFmpeg path in `CMakeLists.txt` must point to `libs/ffmpeg/x64` or `libs/ffmpeg/x86` according to your build architecture.

### Project structure

```text
MediaPlayer/
├── icon/                  # Application icons
├── libs/ffmpeg/           # FFmpeg libraries (create manually: x64 / x86)
├── ready_made_library/    # Prebuilt FFmpeg libraries
├── src/                   # Source code
├── submodule/             # Submodules (miniaudio)
├── CMakeLists.txt         # Build system
└── LICENSE
```

### Controls

| Action | Key / control |
|---|---|
| Pause / play | `Space` |
| Seek 10 sec backward | `←` |
| Seek 10 sec forward | `→` |
| Change speed | Dropdown x0.5–x4 |
| Volume | Volume slider |

### License

The project is distributed under the license in the [LICENSE](LICENSE) file.
