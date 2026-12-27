/*
 * Secret of Mana (USA) — per-game runtime glue.
 *
 * THIS FILE IS THE PORT. Everything else the scaffold produced is layout,
 * build wiring, and packaging; this is where the actual work happens.
 * (Shape and the two-responsibilities statement: evertopia src/game_rtl.c:1-33,
 * repeated verbatim by cybernator src/game_rtl.c:1-33 and ff3.)
 *
 * The framework does not, and cannot, drive an arbitrary SNES game on its
 * own. Two responsibilities always land on the game host:
 *
 *   1. Deciding what "one frame" means for THIS title, and returning from
 *      run_frame() at that boundary. A real ROM's reset vector never
 *      returns — it enters a main loop that waits on vblank — so somebody
 *      has to choose the yield point.
 *   2. Delivering NMI/IRQ at the hardware edge (see
 *      snesrecomp/docs/FRAME_MODEL_HOSTS.md).
 *
 * The body is tiny because the framework's beam-aligned driver
 * (runner/src/beam_frame_driver.h) does the work: one host frame is one PPU
 * field, cut at the beam's vblank edge (V=225); interrupts are taken where the
 * beam latches them; parked time still runs the beam, APU and coprocessors;
 * the field is rasterized from the raster journal with real HDMA.
 *
 * ── What makes SoM different from evertopia (the base shape) ──────────────
 *
 * SoM's NMI/IRQ delivery is a runtime-rewritten RAM trampoline scheme, and its
 * sound driver handshakes on the APU ports in tight loops. Both facts are
 * verified against the decomp reference (external/secretofmana-decomp)
 * and the tree's own config:
 *
 *  - The ROM hardware vectors point at WRAM, not ROM: NMI $00:FFEA = $0100,
 *    IRQ $00:FFEE = $0104, reset $00:FFFC = $8004 (config/som/ram/engine.csv line 175
 *    vertical_blank_jump $7E:0100; ram/common.csv:7 line_interrupt_jump
 *    $7E:0104; bank00.cfg "RUNTIME VECTOR SCHEME"). $0100/$0104 are 4-byte JML
 *    trampolines (bank0(name)=name&$FFFF, asm/som/include/macros.inc — WRAM via
 *    the bank-0 mirror).
 *  - The game REWRITES those trampolines per scene: six installers write JMLs
 *    to $0100/$0104 (config/som/seeds.csv:4-12 — C0:288F, C1:2F10, C0:8350,
 *    C0:A63F, C0:AC1B, C0:BC88; plus the title program at E0:A266). FlightSet-
 *    Interrupts (asm/som/engine/flight_run.asm:317-330) copies two 4-byte far
 *    jumps to $0100/$0104. The handlers themselves differ per scene (flight's
 *    VBlank is FlightVerticalBlank C0:88CF; the map's is ScreenVerticalBlank
 *    C0:C0A8; the map also uses a real raster line IRQ, ScreenLineInterrupt
 *    C0:C1CF, asm/som/engine/vertical_blank.asm:166-180 "the jump at $0104
 *    leads here").
 *  - The title screen is different again: the title program is work-RAM code
 *    packed into C7:7C00 (asm/som/include/macros.inc lines 19-30 %title_at; the
 *    decomp E0: labels run at $7E: base). Its IRQ comes at line 192 "before the
 *    vertical blank" and jumps through $0104 to E0:A266 in work RAM
 *    (asm/som/title/frame_interrupt.asm:3-33: writes a JML to $7E:A266 into
 *    bank0(line_interrupt_jump) and a bare RTI to vertical_blank_jump).
 *
 * NONE of this needs special glue for the vector mechanism itself: the beam
 * driver re-reads the NMI/IRQ vectors from the guest bus at EVERY delivery
 * (runner/src/beam_frame_driver.c:59-69 read_vector(0x00FFEA/0xFFEE), :253-256
 * take_nmi calls nmi_vector() fresh each field — "Through the guest bus, so a
 * mapper or coprocessor window resolves the vector the way the CPU sees it"),
 * and $7E:0000-$FFFF is ordinary WRAM in the emulator (runner/src/cpu_state.c:5-7
 * "$7E:0000-$FFFF -> g_ram"). So a handler the game rewrites in RAM between
 * fields is honored automatically, provided the recompiled code that writes the
 * trampolines runs (it is ROM code; bankc0.cfg seeds the handler sources
 * C0:20A7/88CF/8A4B/A64A/AC26/C0A8/C1CF, and the installers are ROM code too).
 *
 * The frame yield point is likewise the framework's: SoM's main loops park on
 * the WRAM flag blank_wanted ($7E:00EC, config/som/ram/common.csv:5) which the
 * VBlank handler clears (trb.b blank_wanted, asm/som/engine/vertical_blank.asm
 * and flight_blank.asm). The beam driver cuts the field at hardware V=225
 * regardless, so run_frame() returns at the field boundary and the NMI clears
 * the flag — the yield is the field, not a poll site. (See "Phase-D" notes at
 * the bottom for the idle-poll question, which is performance, not correctness.)
 *
 * ── Machine arming this port adds ──────────────────────────────────────────
 *
 * APU master-clock timeline (GameInitialize). SoM's sound driver is an ordinary
 * SPC700 program the S-CPU uploads from bank C3 and commands through the APU
 * I/O ports; the boot/upload path polls APUIO0 ($2140) for the $AA/$BB boot
 * signature up to 2048 times (asm/som/sound/sound_upload.asm:13,29-35 SoundStart:
 * "Looks up to 2048 times for the boot program's $AA and $BB in the ports"),
 * and song transfer handshakes per step (asm/som/sound/song_start.asm). This is
 * the same $2140 handshake shape that made cybernator's ratio-model APU drift
 * "7 frames ahead by frame ~160" and forced RtlApuUseMasterClock(true, 0)
 * (cybernator src/game_rtl.c:45-49,61). SoM arms the same timeline; the parity
 * verification against a reference is a Phase-D item (below).
 *
 * ── Phase-D verification items (do NOT treat as resolved) ─────────────────
 *
 * These need execution to confirm; reasoning alone cannot settle them, and the
 * APIs some of them need are NOT in the pinned framework without patches (when this was
 * written the port used none; patches/snesrecomp/ now carries the ones the
 * items below resolved):
 *
 *  1. IRQ delivery mode (host-interrupt vs slice). This port leaves the driver
 *     default: an IRQ is a host interrupt run that ends at the first RTI it
 *     executes. Cybernator had to switch IRQs to ordinary slices
 *     (snes_beam_frame_driver_set_irq_as_slice(true)) because its raster IRQ
 *     handler redirects into code issuing COP $17, whose nested RTI ended the
 *     run early and left stale registers (cybernator src/game_rtl.c:51-55,62;
 *     framework patch 0001-beam-driver-irq-as-slice). SoM HAS a real line-192
 *     raster IRQ (ScreenLineInterrupt C0:C1CF) and a RAM-resident title IRQ
 *     handler (E0:A266) — if either handler runs code that takes and returns
 *     from a nested COP/BRK before the IRQ's own RTI, the default delivery
 *     loses it the way it lost Valken's scheduler. VERIFY: boot to the title
 *     and into the world; if the line-192 IRQ misbehaves, the fix is to port
 *     cybernator patch 0001 (the API is absent from the bare fork, so it cannot
 *     be called from here). See report Phase-D item 1.
 *
 *  2. APU master-clock parity + snapshot re-anchor offset. Master clock is on
 *     (above), and SoM's sound driver handshakes on $2140 (sound_upload.asm
 *     polls APUIO0 for the $AA/$BB boot signature up to 2048 times) — the same
 *     ratio-model drift shape cybernator fixed. Cybernator carries the SPC
 *     re-anchor offset in a snapshot chunk, because without it "a load into a
 *     fresh process re-anchors the SPC clock at its first port access" and runs
 *     the SPC a cycle off the saving process once a reset moved the anchor
 *     (cybernator src/game_rtl.c:87-94, citing
 *     docs/status/2026-12-21-softlock-scene10.md). The base fork's rollback
 *     residue does NOT capture the offset either (RtlRollbackResidue /
 *     rtl_rb_residue_capture carry the APU port scheduler, pace state and frame
 *     clock, but not s_apu_spc_offset). RESOLVED: framework patch 0008
 *     (RtlApuSpcOffset/RtlApuSetSpcOffset accessors, applied from
 *     patches/snesrecomp/) + the APC1 snapshot chunk below (GameStateSave/
 *     Bound/Load/Preflight) capture and restore the offset, so a snapshot load
 *     into a fresh process re-anchors the SPC exactly as the saving process had
 *     it. VERIFY: sound upload handshake matches a reference (cybernator's bar
 *     was "within 0.01 frame through the intro"), and a save -> reset -> load
 *     across processes does not drift the SPC.
 *
 *  3. Idle-poll declarations. SoM's loops spin on blank_wanted at 21 sites
 *     (analysis §1; e.g. map_run.asm:40-43 MapRun, flight_run.asm:58-63
 *     FlightRun), but interp_bridge_set_idle_poll has only 8 slots
 *     (runner/src/snes/interp_bridge.c:245 kInterpIdlePollSlots=8). The field
 *     boundary is hardware, so undeclared polls cost interpreter churn, not
 *     wrong frames ([INFERENCE] from beam_frame_driver.c field model; evertopia
 *     declares 1, ff3 declares 6 — both for speed). This port declares NONE in
 *     Phase C: the poll PCs must be measured against the generated code, and
 *     choosing the wrong 8 of 21 is worse than none. VERIFY with ff3-style
 *     interp-stats which spins dominate; declare the hottest <=8 then.
 *
 *  4. field_nmi hook — RESOLVED as NOT needed. The hook is for "a machine
 *     loaded inside its NMI handler" that resumes that handler instead
 *     (runner/src/beam_frame_driver.h:57-59; taken only when the hook returns
 *     true, beam_frame_driver.c:303). SoM's title program is ordinary guest code
 *     under normal NMI/IRQ delivery (the title sets a bare RTI at $0100 and its
 *     real handler is the line-192 IRQ through $0104), not a machine loaded
 *     inside the NMI. No hook is armed. (Re-verify only if Phase-D shows the
 *     title's RAM handler is entered some other way.)
 *
 *  5. Save / SRAM, inputs, Mode 7 — framework-level, no glue (analysis §3-§4):
 *     8 KiB battery-SRAM at $306000 lands in the HiROM battery-SRAM window
 *     (runner/src/cpu_state.c:13,296-303); save validity is the game's own
 *     mark+checksum ($C5..$3A, asm/som/menu/save_check.asm). SoM is natively
 *     two-controller, and
 *     RtlRunFrame already feeds seats 0/1. No asset_cache / coop / slide_menu /
 *     custom_music / spc_jukebox: those are evertopia desktop enrichment, not
 *     part of this title's layer (analysis §4-§5).
 */

#include <string.h>

#include "game_rtl.h"

#include "beam_frame_driver.h"
#include "common_rtl.h" /* RtlApuUseMasterClock (runner/src/common_rtl.h:503) */
#include "snes/saveload.h" /* SaveLoadInfo: sli->func / sli->peek (APC1 chunk) */
#include "snes/interp_bridge.h" /* interp_bridge_set_idle_poll */

#include <stdbool.h>
#include <stdint.h>

/* Arms the machine before the first frame. Runs after the ROM identity is
 * recorded and before reset (cybernator src/game_rtl.c:57-58).
 *
 * The one machine decision here is the APU timeline. SoM's sound driver polls
 * APUIO0 ($2140) for the $AA/$BB boot signature up to 2048 times on upload
 * (asm/som/sound/sound_upload.asm:29-35) and handshakes per transfer step
 * (asm/som/sound/song_start.asm) — the exact ratio-model drift shape cybernator
 * fixed with the master clock (cybernator src/game_rtl.c:45-49,61: "under the
 * ratio model each exchange came back ~156 master clocks early and the game ran
 * 7 frames ahead by frame ~160"). lead=0 matches cybernator.
 *
 * IRQ-as-slice is armed here (cybernator framework patch 0001, now applied to
 * this title's fork overlay): SoM's line-192 raster IRQ (ScreenLineInterrupt
 * C0:C1CF) and the RAM-resident title IRQ handler (E0:A266) take and return
 * from a nested COP/BRK before the IRQ's own RTI. The default host-interrupt
 * delivery ends the run at that nested RTI and resumes at the interrupted PC
 * with the nested handler's registers — the f167 stack derailment. As a slice
 * the handler's RTI resumes wherever the guest stack says.
 *
 * The APU re-anchor offset is snapshot state, not something GameInitialize
 * arms: it is captured in the APC1 chunk below (Phase-D item 2, resolved). */
static void GameInitialize(void)
{
    RtlApuUseMasterClock(true, 0);
    snes_beam_frame_driver_set_irq_as_slice(true);
    /* $4212 vblank-start wait spin (C0:1DF7 LDA $4212 / AND #$80 / BEQ):
     * the 91.9%-of-guest-CPU hot spin measured with a coverage run.
     * Declared so idle-poll replay can skip its redundant iterations; the
     * replay exit keys on bit7 (vblank), matching the AND #$80 test. */
    interp_bridge_set_idle_poll(0xC01DF7u);
    /* Mirror vblank-END wait spin (C0:1DEF LDA $4212 / AND #$80 / BNE) on the
     * same hot page as the above; the bit7 exit handles BNE and BEQ alike.
     * Declared so idle-poll replay covers both halves of the pacer's wait. */
    interp_bridge_set_idle_poll(0xC01DEFu);
    /* A third $4212 bit7 wait spin (C02907 LDA $4212 / AND #$80 / BEQ),
     * the same shape as the two above. Measured with a coverage run on
     * the 8000-frame TAS; declared so idle-poll replay covers it too. */
    interp_bridge_set_idle_poll(0xC02907u);
    /* bit0 auto-joypad wait spins: the same $4212 poll shape as the three
     * above, but the loop tests bit0 (AND #$01 / BNE), not bit7. The replay
     * answer-check now keys on a per-declaration mask, so these declare 0x01.
     * C02BD9 is an LDA long; CFFE75/CFFF2F are LDA absolute.
     * All read $4212 and spin until bit0 rises (measured via --coverage on the
     * 8000-frame TAS: pages 0xC02B00 ~1.25%, 0xCFFE00 ~0.85% of interpreter). */
    interp_bridge_set_idle_poll_mask(0xC02BD9u, 0x01u);
    interp_bridge_set_idle_poll_mask(0xCFFE75u, 0x01u);
    interp_bridge_set_idle_poll_mask(0xCFFF2Fu, 0x01u);
}

void GameRunOneFrame(void)
{
    /* One frame = one PPU field, cut at the beam's vblank edge (V=225); the
     * driver runs the guest against the real beam, takes NMI/IRQ where the beam
     * latches them, and rasterizes the field from the raster journal. SoM's
     * main loops park on blank_wanted ($7E:00EC), which the VBlank handler
     * clears — the field boundary is the yield point, so no title pre/post work
     * is needed here (evertopia's jukebox/room-transition/custom-music calls are
     * desktop enrichment this title does not carry; analysis §2,§4). */
    snes_beam_frame_driver_run_frame();
}

void GameDrawPpuFrame(void)
{
    snes_beam_frame_driver_draw_ppu_frame();
}

void GameSessionReset(void)
{
    /* Rematch / soft-return: clear anything that must not survive a new
     * session. Sticky state that "has always
     * been fine" is the usual desync culprit, because single-player never
     * re-enters the boot path twice in one process. */
    snes_beam_frame_driver_reset();
}

/* Snapshot chunk: the beam driver's chunk, then the APU re-anchor offset
 * (framework patch 0008; the lesson is cybernator's
 * docs/status/2026-12-21-softlock-scene10.md). Older snapshots end after the
 * beam driver's chunk; the peek-based loader tolerates that. The bound is wired
 * because RtlRollbackSnapshotBound refuses rollback/run-ahead snapshots when
 * state_save_extra is set without state_extra_bound. */
#define APU_CHUNK_MAGIC 0x31435041u /* "APC1" */
typedef struct ApuChunk {
    uint32_t magic, size;
    int64_t spc_offset;
} ApuChunk;

static bool ApuChunkValid(const void *data)
{
    ApuChunk c;
    memcpy(&c, data, sizeof c);
    return c.magic == APU_CHUNK_MAGIC && c.size == sizeof c;
}

static void GameStateSave(SaveLoadInfo *sli)
{
    snes_beam_frame_driver_state_save(sli);
    ApuChunk c = { APU_CHUNK_MAGIC, sizeof c, RtlApuSpcOffset() };
    sli->func(sli, &c, sizeof c);
}

static size_t GameStateBound(void)
{
    return snes_beam_frame_driver_state_bound() + sizeof(ApuChunk);
}

/* Whether the next n bytes of the stream are a chunk that `valid` accepts. */
static bool next_chunk(SaveLoadInfo *sli, size_t n, bool (*valid)(const void *))
{
    size_t left = RtlStateBytesRemaining(sli);
    uint8_t probe[64];
    if (left != SIZE_MAX) {
        if (left < n) return false;
        if (!sli->peek) return true;
    }
    return sli->peek && n <= sizeof probe && sli->peek(sli, 0, probe, n) && valid(probe);
}

static void GameStateLoad(SaveLoadInfo *sli, uint32_t version)
{
    snes_beam_frame_driver_state_load(sli, version);
    if (next_chunk(sli, sizeof(ApuChunk), ApuChunkValid)) {
        ApuChunk c;
        sli->func(sli, &c, sizeof c);
        if (!ApuChunkValid(&c)) { RtlStateStreamFail(sli); return; }
        RtlApuSetSpcOffset(c.spc_offset);
    }
}

static bool GameStatePreflight(const void *data, size_t size)
{
    size_t a = sizeof(ApuChunk);
    const uint8_t *d = data;
    if (!data) return false;
    if (snes_beam_frame_driver_state_preflight(data, size)) return true; /* beam only */
    return size > a && snes_beam_frame_driver_state_preflight(data, size - a) &&
           ApuChunkValid(d + size - a);
}

/* The machine record. Shape: ff3 src/game_rtl.c:263-277 (the newer titles'
 * field set) over evertopia's base (src/game_rtl.c:67-80).
 *
 * state_save/load/bound/preflight are title wrappers that append the APC1 APU
 * offset chunk after the beam driver's chunk (Phase-D item 2). on_state_loaded
 * and snapshot_guard_identity stay the beam driver's: the chunk adds state but
 * no identity change. */
const RtlGameInfo kGameInfo = {
    .title = "secretofmana",
    .initialize = &GameInitialize,
    .run_frame = &GameRunOneFrame,
    .draw_ppu_frame = &GameDrawPpuFrame,
    .save_name_prefix = "save",
    .session_reset = &GameSessionReset,
    .hardware_reset = &GameSessionReset,
    .state_save_extra = &GameStateSave,
    .state_extra_bound = &GameStateBound,
    .state_load_extra = &GameStateLoad,
    .on_state_loaded = &snes_beam_frame_driver_state_loaded,
    .snapshot_guard_identity = &snes_beam_frame_driver_state_identity,
    .snapshot_preflight = &GameStatePreflight,
};
