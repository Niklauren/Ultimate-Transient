# Ultimate Transient — created by mikita_laurenau

Транзиент-шейпер для хауса. Формат VST3 / AU для macOS и VST3 для Windows.

![simple](docs/simple.png)

## Основной экран

| Ручка | Что делает |
|---|---|
| **Attack** (−100…+100 %) | Вправо: больше панча на каждом ударе. Влево: удары мягче и круглее |
| **Sustain** (−100…+100 %) | Вправо: длиннее хвосты и больше комнаты. Влево: звук короче, суше и плотнее |
| **Attack Time** (1–60 ms) | Сколько длится панч. Мало: щелчок. Много: плотное «тело» удара |
| **Sustain Time** (60–1000 ms) | Сколько времени после удара считается хвостом |
| **Mix** | Параллельная обработка: смешивание с сухим сигналом |
| **Output** | Выходная громкость |
| **CLIP** | Мягкий клиппер на 0 dBFS. Срезает лишние пики, которые даёт Attack |

На дисплее видно три линии: вход (серый), выход (оранжевый) и усиление шейпера в реальном времени (голубая линия).

Шейпер не зависит от громкости, порог выставлять не нужно. Тихий и громкий кик обрабатываются одинаково.

## ADVANCED

![advanced](docs/advanced.png)

- **FULL / MULTIBAND.** В режиме MULTIBAND звук делится на три полосы:
  - LOW: кик и бас;
  - MID: клэп и снейр;
  - HIGH: хэты и воздух.

  У каждой полосы свои Attack и Sustain. Они добавляются к основным ручкам.
  Пример: сделать кик панчевее и при этом укоротить хэты.
- **S**: солирует полосу, чтобы послушать её отдельно.
- **Low / Mid** и **Mid / High**: частоты кроссовера. Кроссовер Linkwitz-Riley, на нулях звук не меняется.
- **LOOKAHEAD**: шейпер смотрит на 1.5 ms вперёд и ловит самый первый сэмпл удара. Добавляет 1.5 ms задержки, DAW компенсирует её сама.
- **DELTA**: слышно только то, что шейпер добавил или убрал.

## Пресеты (18 штук)

- **Kick:** Kick Punch, Kick Short & Tight, Kick Click Only, Kick Long Boom.
- **Clap & Snare:** Snappy Clap, Clap Room Up, Clap Dry.
- **Hats & Tops:** Crisp Hats, Shuffle Tops, Soft Open Hat.
- **Loops & Bus:** Drum Loop Groove, Drum Bus Glue, Less Room, Punch Not Bass.
- **Bass & Music:** Bass Pluck, Pad Fade-In, Chord Stab Snap.

Подсказки:
- двойной клик по ручке возвращает значение по умолчанию;
- двойной клик по цифрам под ручкой позволяет ввести значение с клавиатуры;
- окно можно растягивать за правый нижний угол.

## Установщики

Всё как у FL Chorus и FL Soft Clipper.

1. Загрузи содержимое этой папки в новый репозиторий на GitHub, например `Niklauren/Ultimate-Transient`. Скрытую папку `.github` тоже нужно загрузить (в Finder её показывает Cmd + Shift + .).
2. Открой вкладку **Actions** и дождись зелёной галочки.
3. Скачай **Ultimate-Transient** из раздела Artifacts. Это готовый zip для друзей: `.pkg` для Mac, `.exe` для Windows и инструкция по установке.

Собрать у себя:
- **Mac, сразу в Ableton без установщика:** `bash build-mac.sh`
- **Mac, установщик .pkg:** `bash installer/mac/make-pkg.sh`
- **Windows:** `installer\windows\make-installer.bat`

Офлайн-тест обработки без DAW: `cmake -B build -DUTS_BUILD_TESTS=ON && cmake --build build --target processor_test`

Шрифты Archivo и JetBrains Mono распространяются под SIL OFL 1.1. Сделано на JUCE.
