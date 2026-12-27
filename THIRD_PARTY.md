# Third-party components

Nothing third-party is vendored in this repository. These are fetched or
supplied at build time:

| Component | Licence | How it is used |
|---|---|---|
| [snesrecomp](https://github.com/RetroPortingToolKit/snesrecomp) (recompiler and runtime) | PolyForm Noncommercial 1.0.0; its own `THIRD_PARTY_ATTRIBUTION.md` lists its components | Fetched by `tools/fetch-sources.sh` into `external/` at the commit in `external.pins`; our patches in `patches/snesrecomp/` modify it |
| [secretofmana](https://github.com/jeff-strutb/secretofmana) decompilation by jeff-strutb | The author's own work (the tools) is dedicated to the public domain under CC0 1.0 Universal. The reconstructed assembly and C are the game's code: its README claims no ownership of them and grants no licence to them | Fetched by `tools/fetch-sources.sh` into `external/` at the commit in `external.pins`, as a reference only: nothing in the build reads it. See below |
| SDL, a C/C++ toolchain, Rust | their own licences | Installed by you |

**How the decompilation is used.** No assembly or C from it is copied into this
repository or compiled by the build. What we took from it:

- `port/recomp/symbols.toml` and the bank cfgs: entry addresses and entry
  register widths, generated from the decompilation's `config/som/` tables
  (`seeds.csv`, `handlers.csv`, `banks.csv`). Our symbol names are address
  names (`fn_C09A60`, `som_C0_20A7`), not the decompilation's labels.
- Comments in `port/` cite its file paths and line numbers, and name some of
  its routine and variable labels (for example `ScreenLineInterrupt`,
  `blank_wanted`) so a reader can find the code being discussed.

CC0 needs no permission or credit; we credit it anyway, because the
configuration would not exist without it.

The game itself, and everything generated from it (`port/src/gen*`, builds,
recordings), belongs to its rights holders.
