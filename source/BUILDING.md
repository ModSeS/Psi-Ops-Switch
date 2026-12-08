# Building the Switch port from source

This folder contains the source of the native Nintendo Switch port. It does **not** contain the game: no disc image, no `default.xbe`, no recompiled game code, and no build outputs. You must own and dump your own Original Xbox copy of Psi-Ops.

The source is a snapshot of the Switch host layer and the SDK it builds against. The port is based on the PC static recompilation by [AnthonyP85](https://github.com/Anthonyp85/Psi-Ops-The-Mindgate-Conspiracy-ReComp).

## Layout

```
source/
  game/
    config/game_switch.toml     recompiler config for the Switch build
    patches/                    changes against the upstream SDK and recompiler
    switch/                     Horizon platform layer, deko3d renderer, settings UI
    tools/extract_xbe.py        read-only XDVDFS extractor
  reference/xbe-sdk-switch/     XboxXBERecomp SDK snapshot with Switch support (MIT)
```

The build scripts expect this layout, so keep `game/` and `reference/` together under `source/`.

## Requirements

- Windows 10/11 with MSYS2 and devkitPro: devkitA64, libnx, deko3d.
- LLVM/Clang for Windows (the build uses `clang++` as an AArch64 cross compiler).
- CMake 3.22+ and Ninja, Python 3, git.
- For the UAM shader compiler: bison, flex, and Python `mako`.
- Your own legally obtained Psi-Ops disc image (USA or Russian "Novy Disk"), or an already extracted `default.xbe`.
- About 2 GB of free disk space for generated code and objects.

Run the commands below from the repository root in an MSYS2 bash shell, unless a step says otherwise.

## 1. Extract `default.xbe`

The extractor reads the disc image strictly read-only and verifies the known USA or RUSSOUND executable hashes:

```bash
python source/game/tools/extract_xbe.py --iso "/d/path/to/Psi-Ops.iso"
```

The default output is `source/game/.local/xbe/default.xbe`, which is where `game_switch.toml` expects it. If your disc is already extracted, copy its `default.xbe` there instead.

## 2. Build the recompiler

```bash
cmake -S source/game/switch/tools -B source/game/out/switch/tools -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl \
  -DSDK="$(cygpath -m "$PWD/source/reference/xbe-sdk-switch")"
cmake --build source/game/out/switch/tools --target xbe_recomp
```

The tool is written to `source/game/out/switch/tools/xbe_recomp.exe`. CMake fetches Zydis and toml++ on the first run.

## 3. Generate the game code

```bash
source/game/out/switch/tools/xbe_recomp.exe \
  source/game/config/game_switch.toml \
  --xdk source/reference/xbe-sdk-switch/xdk
```

This writes roughly 500 MB of generated C++ to `source/game/generated/switch/game`. The generated code is derived from your own executable and must not be committed or redistributed. The tool refuses an XBE whose title ID or entry point does not match the config.

## 4. Build the UAM shader compiler (once)

The deko3d renderer compiles GLSL to DKSH at build time with UAM. `build-uam.sh` expects the patch from [falk/black-nx](https://github.com/falk/black-nx) at this exact commit:

```bash
git clone https://github.com/falk/black-nx.git source/reference/black-nx
git -C source/reference/black-nx checkout 4f0fece5b0543cc42569747d8d00a60bbd02ed16

source /etc/profile.d/devkit-env.sh
cd source/game/switch/deko3d
./build-uam.sh
```

This clones devkitPro's UAM at its pinned revision into `source/game/out/switch/deko/uam`, applies the patch, and builds `libuam.a`. It needs network access, bison, flex and Python `mako`.

## 5. Build the NRO

```bash
source /etc/profile.d/devkit-env.sh
cd source/game/switch/deko3d
./build.sh
```

If `clang++` is not in `PATH`, point the script at it:

```bash
CLANG="/c/Program Files/LLVM/bin/clang++.exe" ./build.sh
```

The result is `source/game/out/switch/deko/psiops-switch-deko.nro`.

The first build is slow: generated code is compiled per partition. Later runs are incremental. `./build.sh --clean` removes the object directory.

There is also a headless build, useful for debugging without a renderer:

```bash
cd source/game/switch/headless
./build.sh
```

## Troubleshooting

- **`no generated code in ...`** — step 3 did not finish or wrote to a different folder.
- **`no .../libuam.a`** — run `build-uam.sh` from step 4.
- **`missing source .../runtime/...`** — the `source/game` and `source/reference` folders were separated. Keep the layout above.
- **`xbe_recomp` rejects the image** — only the USA and Russian RUSSOUND Xbox executables are supported. Check that your disc image is complete and is the Original Xbox release, not the PC or PS2 version.
- **Shader cache on the console** — the port caches compiled shaders in `sdmc:/switch/psiops/shaders/g3`; delete that folder if a cache written by another build causes artifacts.

## Licensing

The port and the upstream recompilation are distributed under GPL-2.0-or-later with the Runtime Upscaler Plugin Exception; see `LICENSE` and `THIRD_PARTY_NOTICES.md` in the repository root. The XboxXBERecomp SDK is MIT-licensed; its license is included at `source/reference/xbe-sdk-switch/LICENSE`.
