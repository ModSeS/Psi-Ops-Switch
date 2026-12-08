# Psi-Ops: The Mindgate Conspiracy — Nintendo Switch port

A native Nintendo Switch homebrew port of **Psi-Ops: The Mindgate Conspiracy** (Original Xbox, 2004). The original x86 game code is statically recompiled to ARM64, so the game runs natively on the console — no emulator.

**Current version: 0.1.0** · USA and Russian (Novy Disk) releases supported · Atmosphère + hbmenu required

[**Download the latest release**](../../releases/latest)

> **You must own the game.** This project does not include the game, its disc image, or any game data files. You need your own legally obtained copy of the Original Xbox release.

## Quick start

1. Download `PsiOps-Switch-v0.1.0.nro` from [Releases](../../releases/latest).
2. Copy it to your SD card as `sdmc:/switch/psiops/PsiOps-Switch-v0.1.0.nro`.
3. Copy your own Xbox disc image next to it as `sdmc:/switch/psiops/game.iso`.
4. Launch the NRO from hbmenu.

## Requirements

- A Nintendo Switch with custom firmware (Atmosphère) and the Homebrew Menu (hbmenu).
- Your own dumped **Original Xbox** disc image of Psi-Ops. Both the original USA release and the Russian "Novy Disk" release are supported; other versions are untested.
- An SD card with at least **3.5 GB** free.
- exFAT recommended. FAT32 also works — the 2.9 GB disc image fits under the 4 GB file-size limit.

## Installation

### 1. Download the NRO

Download `PsiOps-Switch-v0.1.0.nro` from the [latest release](../../releases/latest) and keep it somewhere on your PC.

### 2. Prepare the SD card

Create this folder on your SD card and copy both files into it:

```
sdmc:/switch/psiops/
├── PsiOps-Switch-v0.1.0.nro   <- the downloaded port
└── game.iso                   <- your own Xbox disc image
```

The folder name `psiops` is fixed: the game always looks for its data in `sdmc:/switch/psiops`.

- The disc image may be named `game.iso`, `psiops.iso`, or `psiops-ru.iso`. Using `game.iso` is the simplest option.
- If your disc is already extracted, you can put `default.xbe` and the rest of the disc files directly into the same folder instead of using an ISO.

### 3. Launch the game

1. Insert the SD card, boot your Switch into Atmosphère.
2. Open hbmenu — usually by holding **R** while launching the Album, or through your usual homebrew entry point.
3. Select `PsiOps-Switch-v0.1.0.nro`.

The first launch compiles the game's GPU shaders and caches them on the SD card, so expect a short black screen or stutter before the title appears. Later launches start faster. Do not power off the console while the cache is being written.

## Controls

The game keeps the standard Xbox control layout:

| Input | Action |
| --- | --- |
| Left stick / right stick | Move / aim and look |
| A, B, X, Y | Original Xbox layout |
| ZR | Fire |
| ZL | Telekinesis grab / hold |
| ZL + R / ZL + L | Raise / lower a telekinetically held object |
| + / − | Start / Back |
| Y on the game's Options screen | Open the port's settings overlay |

## Port settings

Open the game's own **Options** screen and press **Y** to show the port's settings overlay:

| Overlay row | Meaning |
| --- | --- |
| GAMMA | Gamma / brightness |
| TELEKINESIS AURA | Telekinesis aura (turning it off improves performance) |
| GYRO AIMING | Gyro aiming |
| GYRO SENSITIVITY | Gyro sensitivity |
| RESOLUTION FLOOR | Dynamic-resolution floor |
| DIAGNOSTIC LOG | Verbose diagnostic log |

Settings are saved to `sdmc:/switch/psiops/psiops.toml` and apply immediately. You can also edit that file by hand; restart the game after manual changes.

Default values:

```toml
gamma = 1.3
aura = 0
gyro = 0
gyro_sens = 5
resolution_floor = 0.65
gpu_target = 15.0
aniso = 4
verbose = 0
```

## Saves

Game progress is stored on the SD card under `sdmc:/switch/psiops/hdd`. Back up that folder to keep your saves when replacing the NRO.

## Troubleshooting

| Problem | What to check |
| --- | --- |
| The game closes immediately or reports missing files | `game.iso` must be in `sdmc:/switch/psiops/`, and the folder name must be exactly `psiops`. Check that the file is a complete Xbox disc image, not a zip or an extracted folder placed one level too deep. |
| Black screen on the first launch | Wait for the shader cache to finish. If it stays black, check the log in `sdmc:/switch/psiops/logs/`. |
| Low frame rate in some scenes | Lower `resolution_floor`, disable `aura`, or reduce `gpu_target` in `psiops.toml`. The port uses dynamic resolution to hold 60 fps. |
| Wrong language | The language comes from the disc image: the USA release is English, the Russian release is Russian. |
| Need to report a bug | Attach `sdmc:/switch/psiops/logs/psiops_*.log` and `crash.log` to a [GitHub issue](../../issues). |

## Known limitations in 0.1.0

- Internal 3D rendering is up to 1280×720. In docked mode the image is upscaled to 1080p, not rendered natively at 1080p.
- The first launch stutters while GPU shaders are compiled; the cache makes subsequent launches smooth.
- Only the original Xbox version is supported — not the PC or PlayStation 2 releases.

## FAQ

**Does the release include the game?**  
No. The repository and release contain no disc image, no `default.xbe`, and no game data files. You must supply your own copy.

**Is this an emulator?**  
No. The game's x86 code is statically recompiled to native ARM64 and runs directly on the console, with a reimplementation of the Xbox kernel, Direct3D 8, and DirectSound APIs.

**Can I share my ISO with someone else?**  
No. Do not redistribute game files. Share the link to this repository or the release instead.

**Does it work on any Switch?**  
It runs on Switch consoles that can run Atmosphère homebrew. Use custom firmware at your own risk.

## Technical notes

- Built with [XboxXBERecomp](https://github.com/TGP482/XboxXBERecomp) by TGP482.
- Based on the PC static recompilation by [AnthonyP85](https://github.com/Anthonyp85/Psi-Ops-The-Mindgate-Conspiracy-ReComp).
- Switch renderer: deko3d. Audio: audren. Platform layer: libnx / devkitPro.
- Shader cache: `sdmc:/switch/psiops/shaders/g3`.
- Logs: `sdmc:/switch/psiops/logs/` (the last 30 launches are kept).

## Source code

The Switch host layer, the XboxXBERecomp SDK snapshot, the recompiler config and the patches against upstream are in [`source/`](source/). To build the NRO from your own executable, follow [`source/BUILDING.md`](source/BUILDING.md).

Generated game code, disc images, shader caches and build outputs are not part of the repository.

## Credits

- **Original game:** Midway Amusement Games, 2004.
- **Russian localization:** «Вектор», 2004. Russian voice-over: «Новый Диск», 2005. Russian voice port for the Xbox original: Smith1395 (Ildar Kamaletdinov), 2026.
- **XboxXBERecomp:** TGP482.
- **PC static recompilation:** AnthonyP85 and contributors.
- **Nintendo Switch port:** ModSeS, 2026.

## Legal

This is an independent, non-commercial preservation project. It is not affiliated with, endorsed by, or sponsored by Midway Games, Warner Bros. Interactive Entertainment, Nintendo, Microsoft, or any other rights holder.

The port source is distributed under GPL-2.0-or-later with the Runtime Upscaler Plugin Exception; see [`LICENSE`](LICENSE) and [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md). The XboxXBERecomp SDK is MIT-licensed.

Psi-Ops: The Mindgate Conspiracy and all related trademarks, characters, audio, video, and artwork are the property of their respective owners. No original game files are distributed here. You are responsible for obtaining the game legally and for complying with the laws of your country. Use custom firmware and homebrew at your own risk.
