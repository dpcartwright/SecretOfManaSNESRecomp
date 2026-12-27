# SecretOfManaSNESRecomp

A static recompilation of *Secret of Mana* (Square, Super NES, 1993, North
American release) to C. It targets the USA cartridge only.

It is built on [snesrecomp](https://github.com/RetroPortingToolKit/snesrecomp):
the recompiler turns the game's 65816 code into C, and the framework's runtime
provides the SNES hardware around it. This repository holds the game layer: the
recompiler configuration, the host code and our runtime patches. It is a thin
layer: the framework is fetched at a pinned commit, and the public
[secretofmana decompilation](https://github.com/jeff-strutb/secretofmana) is
fetched as a reference for the configuration (the build never reads it).

> **You need your own copy of the game.** No ROM, no patch and no generated C is
> in this repository or its releases. Regeneration reads your cartridge image
> and refuses any other.

## Status

Early. What the development records support:

- The game boots and runs recorded input. In development a 29,779-frame
  recorded run replayed to its end with no CPU fault, twice, with identical
  results. That is a stress and determinism check, not frame parity with the
  emulator the recording was made on.
- The recompiler configuration seeds 294 analysis roots
  ([`port/recomp/symbols.toml`](port/recomp/symbols.toml)), taken from the
  decompilation's entry-point tables. Code the analyzer cannot prove safe to
  compile runs in the framework's 65816 interpreter.
- In development, on an 8,000-frame recorded run, the interpreter's share of
  guest CPU time went from 99.92 % to 7.47 % through the idle-poll work in
  patches 0009-0011, with every step checked frame-by-frame against the
  interpreted baseline. A further development step compiled one work-RAM
  routine; that declaration is not in this repository (see
  [`port/README.md`](port/README.md)), so this tree corresponds to the 7.47 %
  state. Neither figure has been re-measured on this public tree.
- Our framework changes are 6 numbered runtime patches in
  [`patches/snesrecomp/`](patches/snesrecomp) (0001, 0008-0012), applied in
  order by `tools/fetch-sources.sh`.
- **Builds standalone.** `port/CMakeLists.txt` (the framework's project template)
  builds the program; a clean clone was rehearsed through fetch, regeneration and
  build, and the result boots and runs. See [BUILDING.md](BUILDING.md).
- No deterministic gate with recorded expected hashes is published yet. See
  [TESTING.md](TESTING.md).

## The cartridge

| Edition | What you supply | SHA-256 |
|---|---|---|
| USA | *Secret of Mana (USA)*, 2,097,152 bytes, headerless | `4c15013131351e694e05f22e38bb1b3e4031dedac77ec75abecebe8520d82d5f` |

The other digests (CRC32, SHA-1, MD5) are in [`rom/README.md`](rom/README.md).
The Japanese release (*Seiken Densetsu 2*) is not supported.

## Quick start

```sh
tools/fetch-sources.sh                    # framework at the pinned commit + our patches, decomp reference
cd port
tools/regen.sh --rom ../rom/secretof-mana-usa.sfc   # verifies the image, writes src/gen
```

What comes after regeneration, and what is still missing, is in
[BUILDING.md](BUILDING.md).

## Framework patches

| Patch | What it changes | Lever |
|---|---|---|
| `0001-beam-driver-irq-as-slice` | The beam driver can deliver an IRQ as an ordinary slice, so a handler that takes and returns from a nested COP/BRK before its own RTI resumes where the guest stack says | `SNESRECOMP_IRQ_SLICE=0` turns it off (`=1` forces it on) |
| `0008-apu-spc-offset-accessors` | Accessors for the APU's SPC re-anchor offset, which the game layer saves in its snapshot chunk | none |
| `0009-idle-poll-4212-vblank-replay` | Idle-poll replay admits a declared `$4212` (PPU status) vblank wait | none; remove the declaration in `port/src/game_rtl.c` |
| `0010-bit0-idle-poll-answer-mask` | Each idle-poll declaration carries the bit mask its exit tests (bit 7 by default, bit 0 for auto-joypad waits) | none |
| `0011-idle-poll-nearest-lap-and-slice-boundaries` | Idle-poll replay measures the nearest lap, and a slice that resumes inside a declared poll runs to its hard deadline; documented in the framework's `docs/IDLE_POLL.md` | none |
| `0012-wram-irq-boundary-yield` | Compiled work-RAM code yields at the same IRQ boundary the interpreter would, and is charged at the interpreter's rate | none; dormant in this tree (no work-RAM routine is compiled) |

The patches carry no descriptive headers yet; the table above is our summary of
their content.

## Repository map

| Path | What it is |
|---|---|
| `port/` | The game layer: `recomp/` configuration, `src/` host code, `tools/regen.sh`, `rom_identity.txt` |
| `patches/snesrecomp/` | Runtime patches applied over the pinned framework |
| `tools/` | `fetch-sources.sh` and the publication gate `check-public.py` |
| `external.pins` | The framework and decompilation commits, and the cartridge hashes |

## Licence

Our code is under the PolyForm Noncommercial License 1.0.0 ([LICENSE](LICENSE)).
Third-party components and their licences are listed in
[THIRD_PARTY.md](THIRD_PARTY.md). The game, its content and anything generated
from it belong to their rights holders; this repository grants no rights to them.

*Secret of Mana* is a trademark of Square Enix. This is a fan project, not
affiliated with or endorsed by Square Enix or Nintendo.
