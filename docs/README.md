# docs/

This repository does not publish its development notes yet. The findings that
matter are summarised in the patch table in [../README.md](../README.md), in
[../TESTING.md](../TESTING.md), in [../port/README.md](../port/README.md) and in
the comments in `port/src/game_rtl.c` and the bank cfgs.

Comments in `port/` refer to material that is not in this repository:

| Reference | What it is |
|---|---|
| `asm/som/…`, `config/som/…`, `tools/som/rom.py` | Files in the public decompilation, at the commit in `external.pins` (`external/secretofmana-decomp` after `tools/fetch-sources.sh`) |
| `runner/src/…`, `docs/FRAME_MODEL_HOSTS.md`, `docs/MOD_PACKAGES.md` | Files in the framework (`external/snesrecomp`) |
| "analysis §…", "Phase C", "Phase-D", "report Phase-D item 1" | The onboarding analysis and plan of this port, unpublished working notes. Some Phase-D items in `game_rtl.c` predate their fix and read as open: item 1 (IRQ delivery) was resolved by patch 0001, and item 3 (idle-poll declarations) by the six declarations in `GameInitialize` |
| "the probe", "probe-verified" | A first analyzer run against the cartridge during onboarding, recorded in the same unpublished notes |
| `cybernator src/game_rtl.c`, `ff3 src/game_rtl.c`, `evertopia src/game_rtl.c`, "cybernator patch 0001/0008", `docs/status/2026-12-21-softlock-scene10.md` | Sibling recompilation projects on the same framework (*Assault Suits Valken*, *Final Fantasy III* (USA), *Secret of Evermore*) whose game layers this one was modelled on, and a dated note in one of them. Patches 0001 and 0008 here come from the *Assault Suits Valken* project |
