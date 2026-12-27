# Rules for contributors and AI assistants

1. Never commit a ROM, a ROM patch, generated C, a savestate, a save file, an
   input movie, a recorded session, a screenshot of the game, or a byte dump of
   the cartridge. Run `python3 tools/check-public.py --git` before every commit.
2. Never paste disassembly or generated C into an issue, a pull request or a
   chat with a hosted model. Addresses, register names and mnemonic names are
   fine; the code bytes are not.
3. Scripts find the repository root from their own path and keep scratch files
   under `${RECOMP_WORK:-.work}`. No absolute paths, no host names.
4. A change to the framework is a numbered patch in `patches/<framework>/` with
   a header that states the problem, the change, the measurement and the
   environment lever that turns it off. Only gated patches go in that
   directory: every consumer applies all of them.
5. A change is done when the gates in TESTING.md pass. Say which gates you ran.

## This repository

- One edition: the USA cartridge (`port/rom_identity.txt`).
- `port/recomp/symbols.toml` is the source of the analysis roots; the blocks
  between `>>> BEGIN symbols.toml` and `<<< END symbols.toml` in the bank cfgs
  mirror it. Edit `symbols.toml`, not the blocks.
- The decompilation in `external/secretofmana-decomp` is a reference. Cite its
  files and addresses; do not copy its assembly or C into this repository.
- A change that moves work out of the interpreter (an idle-poll declaration, a
  compiled routine, a runtime patch) must leave every frame's state hash
  identical to the interpreted baseline over a recorded run (TESTING.md §1).
  Until that replay gate is public, say how you checked it.
- Do not add a `ram_routine` line to `port/recomp/bank7e.cfg`: the format
  carries the routine's captured bytes, which are cartridge code.
