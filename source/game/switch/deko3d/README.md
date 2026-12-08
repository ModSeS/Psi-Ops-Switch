# Psi-Ops — deko3d-сборка для Nintendo Switch

Рабочая сборка порта: deko3d-рендерер, звук через audren, ввод с геймпада.
Игра и её файлы на SD не входят в репозиторий.

## Сборка

Нужны devkitPro (devkitA64 + libnx + deko3d) и Windows-Clang.

```bash
source /etc/profile.d/devkit-env.sh
cd game/switch/deko3d
./build-uam.sh     # один раз: libuam.a для компиляции DKSH-шейдеров
./build.sh         # инкрементально
./build.sh --clean # с нуля
```

`build.sh` использует общий каталог сгенерированного кода
`game/out/switch/headless/gen` через junction и собирает
`game/out/switch/deko/psiops-switch-deko.nro`.

## Заливка на консоль

Консоль подключается по USB в режиме MTP. Скрипт копирует NRO под уникальным
именем (Shell не умеет молча перезаписывать файлы на MTP) и проверяет копию
по SHA-256:

```powershell
game\switch\deko3d\deploy-mtp.ps1
```

Имя вида `psiops-switch-deko-MMDD-HHMM.nro` печатается в конце — его и нужно
запускать из hbmenu. Игра всегда ищет данные в `sdmc:/switch/psiops`
(`game.iso`/`psiops.iso`/`psiops-ru.iso` или папка с `default.xbe`).

После копирования выйти из MTP, запустить NRO, после проверки снова включить
MTP, чтобы забрать логи и снимки.

## Вывод

- **Экран**: 16:9 во весь экран. `app::Widescreen()` сообщает игре флаг
  широкого экрана Xbox; кадр 640×480 рисуется анаморфно, deko3d выводит его
  на 1280×720 в портативе и 1920×1080 в доке (внутренний рендер 1280×720,
  динамическое разрешение 0.75–1.0).
- **Звук**: микшер DirectSound → audren, 48 кГц, стерео, Int16, буферы по
  5 мс, 6 в очереди (~30 мс задержки). Поток обновления на ядре 0,
  приоритет 0x24.
- **Ввод**: Joy-Con / Pro Controller в раскладке Xbox; вибрация пока не
  подключена.

## Логи и снимки

- `sdmc:/switch/psiops/logs/psiops_NNN.log` — 30 последних запусков;
- `sdmc:/switch/psiops/shots` — число N: снимок экрана игры каждые N кадров,
  дисплея — каждые 4N (файлы `shot_%05llu.tga`, `shot_%05llu_display.tga`);
- `sdmc:/switch/psiops/snap` — один снимок игры и дисплея, файл удаляется;
- `sdmc:/switch/psiops/shaders/g3` — кэш DKSH-шейдеров (43 шейдера после
  первого запуска).

Переменные окружения при запуске через nxlink: `PSIOPS_RUN_SECONDS=<n>`
завершает игру через n секунд, `PSIOPS_UNLOCKED=1` снимает ограничение 60 fps.

## Ограничения

- В доке кадр 720p апскейлится до 1080p; внутреннее разрешение не поднимается.
- Вибрация, сохранения и видео `.sfd` ещё не подключены.
- Звук стартует, когда игра инициализирует DirectSound; в логе это строка
  `audio: audren 48 kHz stereo...`, раз в 10 с — статистика микшера.
