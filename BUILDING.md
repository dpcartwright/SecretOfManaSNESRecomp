# Building

Everything here runs from the repository root unless a step says `cd port`.
Step 4 builds the program. See its last paragraph for what has been tested.

## 1. Prerequisites

| For | Needs |
|---|---|
| Fetching | git, network access to the two public URLs in `external.pins` |
| Regeneration | Python 3.10+; Rust 1.85+ with cargo (the framework builds its analyzer on first use, see the framework's `docs/GETTING_STARTED.md`) |
| Native build (step 4) | CMake 3.20+, a C/C++ compiler, the SDL and OpenGL development files the framework's runner needs (with no SDL3 installed, the framework builds SDL3 from source on first configure) |

The framework lists its own optional dependencies in its README.

## 2. Fetch the sources

```sh
tools/fetch-sources.sh
```

This clones the two sources named in `external.pins` into `external/` (ignored
by git) and checks out the pinned commits:

- `external/snesrecomp`: the framework. `patches/snesrecomp/*.patch` are then
  applied in order. `port/snesrecomp` is a committed link to it, and
  `port/tools/regen.sh` reads the framework through that link.
- `external/secretofmana-decomp`: the public decompilation, for reference only.
  The configuration in `port/recomp/` was derived from its tables, and comments
  in `port/` cite its files. Fetch only the framework with
  `tools/fetch-sources.sh snesrecomp`.

Re-running is safe: a checkout already at its pin is left alone, and the patch
series is applied once (its hash is recorded inside the clone's `.git`). If a
patch stops applying, the pin and the patches have drifted apart and the script
stops. Together the two clones take about 80 MB.

## 3. Regenerate the C

Put your headerless image in `rom/` (see [`rom/README.md`](rom/README.md)), then:

```sh
cd port
tools/regen.sh --rom ../rom/secretof-mana-usa.sfc
cd ..
```

`regen.sh` checks the image's CRC32 and SHA-256 against
`port/rom_identity.txt` and stops on a mismatch, then writes `port/src/gen/`
and `port/recomp/funcs.h`. Both are generated from your cartridge and ignored by
git: never commit or share them. Instead of `--rom` you can set
`SNESRECOMP_ROM`, or put the image at `port/secretof-mana-usa.sfc`. `--help`
lists the other flags.

## 4. Native build

```sh
cmake -S port -B port/build -DCMAKE_BUILD_TYPE=Release
cmake --build port/build -j
port/build/SecretOfManaSNESRecomp rom/secretof-mana-usa.sfc
```

`port/CMakeLists.txt` is the framework's own project template
(`external/snesrecomp/tools/new_project/templates/CMakeLists.txt.in`) filled in
for this title: the framework's desktop host (`port/src/main.c` is its shim),
`host_contract.c`, `game_rtl.c`, `gen_stubs.c` and the generated `port/src/gen/`.
It ships no preloaded mod packages and has no GUI launcher or netplay. The
framework's defaults give the same machine configuration the development build
used (recompiled code on, DSP-1 and the 8bpp renderer on their reference
implementations, mod loader on).

Without step 3, `-DSNESRECOMP_SETUP_HOST=ON` builds the framework's setup host
instead: the same program without the recompiled code (see the comment above
`snesrecomp_target_generated_code` in `port/CMakeLists.txt`). It is useful to
check the toolchain before you regenerate; it does not play the game.

**Tested from a clean clone** on 2026-12-26: steps 2-4 on Ubuntu 24.04 under WSL (gcc 13.3,
CMake 3.28, cargo 1.97.1), and the built program boots and runs. The setup-host build was
tested the same way.
