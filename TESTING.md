# Testing

This title does not yet have a published deterministic gate: no input movie is
pinned in this repository, the replay harness used in development is not
public, and no expected hashes are recorded here. This file says what can be
rebuilt and run from public inputs today, describes the method development used
so it can be rebuilt, and leaves the expected-results table empty rather than
fill it with numbers nobody can reproduce.

## 1. What the gates prove

| Gate | Proves | Public today |
|---|---|---|
| **Publication gate** (`tools/check-public.py --git`) | No ROM, patch, generated C, save, movie or private detail is in the tree | yes, also in CI |
| **Syntax** (`bash -n`, `python3 -m py_compile`) | Every shell script and Python tool parses | yes, also in CI |
| **Fetch** (`tools/fetch-sources.sh`) | The framework and decompilation pins resolve from the public URLs and the 6 framework patches apply in order at the pinned commit | yes, no ROM needed |
| **ROM identity and regeneration** (`port/tools/regen.sh`) | Your image is the expected dump (CRC32 and SHA-256), and the recompiler accepts this configuration and writes the C | yes, with your cartridge |
| **Differential replay** (development) | A change leaves every frame's state hash identical to the run before it, over 8,000 frames of recorded input. Every runtime patch here (0009-0012) and every idle-poll declaration in `port/src/game_rtl.c` was accepted only when this held | no: needs a build (BUILDING.md §4) and a replay harness |
| **Stress replay** (development) | A whole recorded run plays to its end with no CPU fault, and a second run is identical | no: as above |

The differential replay compares the build under test against the interpreted
baseline: the same frames, the same input, a per-frame hash of the machine
state. It shows that a speed change did not change the game; it does not show
that the game matches real hardware or another emulator.

## 2. Reference emulator

None. No external emulator has been compared with this port. The reference for
every development gate is the framework's own 65816 interpreter at the same
framework commit (the interpreted baseline in §1), so there is no
`tools/oracle/`. The development records state the frame-by-frame agreement as
the gate, not agreement with an outside emulator, and a recording made on
another emulator is not expected to stay in sync with this port over a long
run.

## 3. Inputs

No input movie is pinned in this repository: there is no file name or SHA-256
here to publish. Development used two tool-assisted recordings, referred to in
its records as #2739 (a single-player BizHawk `.bk2`, BSNES core, 29,779
frames) and #1918 (a three-player Snes9x `.smv`); the 8,000-frame differential
replay ran on the first 8,000 frames of #1918. Until a recording is
pinned here by its public source and SHA-256, treat these as background, not as
gate inputs.

**Your own input:** the framework's desktop host has save states and a rewind
filmstrip, but this repository does not document an input-recording format of
its own yet.

## 4. Converting inputs

Nothing to convert yet. Development decoded `.bk2` (text) and `.smv` (binary)
recordings into one packed pad word per frame with converters that belong to the
private harness; they are not in this repository.

## 5. Running the gates

From the repository root:

| Gate | Command | Passing output | Time, disk |
|---|---|---|---|
| Publication | `python3 tools/check-public.py --git` | `check-public: 0 finding(s) in N file(s), …`, exit 0 | seconds |
| Syntax | `git ls-files -z '*.sh' \| xargs -0 -r -n1 bash -n` and `git ls-files -z '*.py' \| xargs -0 -r python3 -m py_compile` | no output, exit 0 | seconds |
| Fetch | `tools/fetch-sources.sh` | `checked out` (or `at`) lines for both pins, then `applied 0001-…` through `applied 0012-…` (or `6 patch(es) already applied`), exit 0 | about 15 s in our run; about 80 MB in `external/` |
| ROM identity + regeneration | `cd port && tools/regen.sh --rom ../rom/secretof-mana-usa.sfc` | `== Verifying …`, `== Generating src/gen ==`, `Done. …`, exit 0 | minutes; the first run also builds the framework's analyzer |

The framework has its own ROM-free unit tests (`pytest` in
`external/snesrecomp`, see its README); they are not part of this repository's
gate set and were not run for this snapshot.

**Rebuilding the differential replay**, once a build exists (BUILDING.md §4):
run the build for 8,000 frames of fixed input with a state hash printed every
frame, once before a change and once after, and compare the two outputs line by
line; empty output from `diff` is a pass. The framework's interpreter is the
baseline: a change that moves code out of the interpreter must leave every hash
in place.

## 6. Expected results

| Gate | Edition | Frames | Expected |
|---|---|---|---|
| Publication, syntax | n/a | n/a | exit 0 |
| Fetch | n/a | n/a | framework `4be6d13f8345d99623001cadeeaa391424b69a88` plus patches 0001, 0008-0012 applied; decompilation `dc38624f2c1f3713a5ac320fb427f44d10a89e41` |
| ROM identity | USA | n/a | SHA-256 `4c15013131351e694e05f22e38bb1b3e4031dedac77ec75abecebe8520d82d5f`, CRC32 `d0176b24` |
| Differential replay | USA | 8,000 | **not recorded**: development kept the A/B result (identical at every frame) but no hash a reader could match |
| Stress replay | USA | 29,779 | **not recorded**: as above |

The fetch row was checked for this snapshot from the public URLs (both pins
resolved, all six patches applied, a second run reported them applied). The
ROM-identity row is the configuration in `port/rom_identity.txt`; regeneration
was not run for this snapshot. A rehearsal from a clean clone of this
repository, through a build and a replay gate with published hashes, is still
pending; until it is recorded here, nothing above claims more than the commands
shown.

## 7. When a gate fails

| Tool | Use |
|---|---|
| `tools/fetch-sources.sh` output | A patch that does not apply names itself and stops: the framework pin and the patches have drifted. Re-check `external.pins` against the patch series before anything else |
| `regen.sh --no-verify` | Only for a different dump you mean to investigate: generation without the identity check. Expect different C; never use it to get past a mismatch on the supported image |
| Runtime lever `SNESRECOMP_IRQ_SLICE=0` | Turns off IRQ-as-slice delivery (patch 0001); the quickest test of whether a failure involves interrupt delivery |
| Idle-poll declarations | Comment out one `interp_bridge_set_idle_poll*` call in `port/src/game_rtl.c` to put that spin back in the interpreter; the framework's `docs/IDLE_POLL.md` documents the replay rules |
| Framework diagnostics | `external/snesrecomp/docs/COSIM.md` (first-divergence co-simulation) and the framework's `tools/` |

Two worked examples from development:

- **Frame 167, IRQ derailment.** Before patch 0001 the game ran a clean
  160-frame boot and intro, then went off the rails at frame 167 (eight BRKs,
  a wild stack pointer, black frames). The line-192 raster IRQ handler takes and
  returns from a nested COP/BRK before its own RTI, and the default delivery
  ended the interrupt at the nested RTI. Delivering the IRQ as an ordinary slice
  (patch 0001, armed in `GameInitialize`) fixed it: a 300-frame trace then had
  no BRK.
- **Frame 106, compiled work-RAM routine.** When a work-RAM routine was
  compiled, frame 106 differed from the interpreted baseline: the interpreter
  takes a pending line-192 IRQ before the routine's epilogue, while the
  compiled body ran on to its RTS, so the handler was entered 7 stack bytes
  later with a different accumulator. Patch 0012 makes compiled work-RAM code
  yield at the same boundary. That routine's declaration is not published (see
  `port/README.md`), so patch 0012 is dormant here.
