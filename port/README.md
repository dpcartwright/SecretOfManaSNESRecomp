# port/

The game layer, in the layout of the framework's game template:

| Path | What |
|---|---|
| `rom_identity.txt` | The cartridge identity and hashes the build and `tools/regen.sh` check |
| `framework_pins.txt` | Template file; the framework pin that is actually used is in `../external.pins` |
| `recomp/` | Recompiler configuration: `symbols.toml` (294 analysis roots) and one cfg per bank (`bank00`, `bankc0`-`bankc3`, `bankc7`, `bank7e`) |
| `src/` | Host code: `game_rtl.c` (the game-specific runtime glue and snapshot chunk), `main.c` (template desktop host shim), `host_contract.c`, `gen_stubs.c`, `variables.h` |
| `tools/regen.sh` | Regenerates `src/gen/` and `recomp/funcs.h` from your image |
| `CMakeLists.txt`, `VERSION` | The framework's project template, filled in for this title; see [../BUILDING.md](../BUILDING.md) §4 |
| `snesrecomp` | Link to `../external/snesrecomp`, filled by `../tools/fetch-sources.sh` |


## `recomp/bank7e.cfg`

Work-RAM code is compiled only when a `ram_routine` line declares it, and that
line carries the routine's bytes as captured from a running game, which are
cartridge code. The development tree declares one routine there (`$7E:83E2`);
this repository publishes the file without that line.

Without the declaration, that routine runs in the framework's 65816
interpreter, like all other work-RAM code: the framework compiles work-RAM code
only for declared routines (`recompiler/v2/cfg_loader.py`, `RamRoutine`, in the
framework), and the expected cost is speed, not behaviour. The development records show the compiled body agreeing with
the interpreter at every frame of the 8,000-frame replay once patch 0012 was in
place, so the two configurations should run the same game; that has not been
measured on this tree. Patch 0012 is still applied and is dormant here.

To recreate the declaration you need the routine's bytes from your own running
game; keep the result local and never commit it.
