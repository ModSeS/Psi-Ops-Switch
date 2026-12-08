# Psi-Ops — headless-сборка для Nintendo Switch

Это первый этап порта: игра запускается на консоли без рендера и без вывода звука.
Цель — проверить загрузку русского XBE, работу ядра Xbox, потоков, файлов и D3D8-шимов.
После успешного boot сюда добавляется deko3d-рендерер и audren-звук.

## Что собрано

`game/out/switch/headless/psiops-switch-headless.nro` — NRO для Horizon (AArch64, libnx).

Сборка:

```powershell
game\switch\headless\build-headless.bat
```

или из MSYS2:

```bash
source /etc/profile.d/devkit-env.sh
cd game/switch/headless
./build.sh            # инкрементально
./build.sh --clean    # с нуля
```

Генерированный код игры компилируется Windows-Clang (`--target=aarch64-none-elf`),
хостовый слой — devkitA64 GCC, линковка — devkitA64 + libnx.

## Что положить на SD

Карта в exFAT (или FAT32; ISO 2,9 ГБ меньше лимита 4 ГБ).

```
sdmc:/switch/psiops/
    psiops-switch-headless.nro
    game.iso                     <- ISO целиком, переименованный
    logs/                        <- создастся при запуске
```

Вместо ISO можно распаковать диск в ту же папку: тогда рядом с NRO должны лежать
`default.xbe` и остальные файлы игры. При наличии `game.iso` папка с файлами не нужна.

Скопировать NRO и ISO на смонтированную карту (`E:` — пример):

```powershell
game\switch\headless\deploy-sd.ps1 -SdRoot E:\
```

## Запуск

Из hbmenu: открыть `switch/psiops/psiops-switch-headless.nro`.

Через nxlink (NRO загружается по сети, лог идёт на ПК):

```bash
nxlink -s game/out/switch/headless/psiops-switch-headless.nro
```

Если консоль не находится автоматически, указать IP: `nxlink -s -a 192.168.1.50 <nro>`.
Для авто-выхода после 60 секунд: `nxlink -s <nro> PSIOPS_RUN_SECONDS=60`.
Для замера без ограничения 60 fps: `PSIOPS_UNLOCKED=1`.

## Где смотреть лог

- по nxlink — прямо в консоли ПК;
- на карте — `sdmc:/switch/psiops/logs/psiops_NNN.log` (сборка без `NDEBUG`, поэтому
  пишутся подробные логи и хранятся 30 последних запусков).

Первые ожидаемые строки:

```
psiops: headless Switch build, log ...
boot: disc image sdmc:/switch/psiops/game.iso
memory: guest RAM by process code memory aliases (GPU mappable)
boot: title 4D570016, entry 36DEA7, 15 sections
...
renderer: null 640x480
```

Если игра падает, `crash.cpp` печатает регистры ARM64 и гостевые регистры x86
в stdout и в лог, после чего процесс завершается.

## Ограничения этого этапа

- Картинки нет: `null_backend.cpp` только считает кадры и сохраняет CPU-копии поверхностей.
- Звука нет: `null_audio.cpp` тянет микшер каждые 10 мс и выбрасывает буфер.
- Хуки мыши/меню из ПК-версии заменены заглушками; работает штатное управление геймпада.
- `Hook_RetainPixelShader` пока пустой; его нужно перенести вместе с deko3d-рендерером.
- Вибрация не подключена.

## Следующий шаг

Снять лог первого запуска на консоли. По нему видно, доходит ли игра до меню и
какие импорты ядра/файлы отсутствуют. Затем — deko3d-бэкенд (`switch/deko3d`)
и перенос UAM/шейдерного кэша из `black-nx`.
