/*
 * Secret of Mana — desktop host shim (SCAFFOLD).
 *
 * Identity and hooks, nothing else. The host itself is the framework's
 * (snesrecomp/runner/src/desktop/host_main.h): the pre-boot launcher, ROM
 * resolution and digest checks, config.ini and keybinds.ini, the window and
 * the SDL / OpenGL presenters, audio, gamepads, the in-game save-state
 * browser and rewind filmstrip, the OSD, the pacing clock, crash handlers and
 * the post-mortem report, mod packages, Generate & rebuild, and the netplay
 * barrier when the project is built with it. A fix there reaches this
 * project on a submodule pull; nothing in this file needs to change for it.
 *
 * Phase C grows this file only with what is specific to THIS title: a custom
 * presenter (prepare_frame / draw_frame), an SPC player (create_spc_player —
 * SoM's sound driver uploads through the DSP; see decomp config/som/spc/),
 * a pacing rule (keep_pacing_debt), a Mods provider. See SnesDesktopHostGame
 * for the complete list of hooks and what each is for. Every hook is
 * optional; the scaffold leaves them all unset.
 */

#include "host_main.h"
#include "game_rtl.h"
#include "snesrecomp_rom_identity.h"  /* generated from rom_identity.txt */

/*
 * Secret of Mana Desktop Host Configuration — identity only. Presentation,
 * audio and save-state hooks are Phase C.
 */
static const SnesDesktopHostGame kGameHost = {
    /* ── Identity ─────────────────────────────────────────────────────────── */
    .display_name             = "Secret of Mana",
    .window_title             = NULL,  /* "<display_name> (Recompiled)" */
    .launcher_title           = NULL,  /* "<display_name> — Launcher" */
    .region                   = SNESRECOMP_ROM_REGION,
    .rom_file                 = SNESRECOMP_ROM_FILE,
    .expected_sha256_hex      = SNESRECOMP_ROM_EXPECTED_SHA256,
    .expected_crc32_hex       = SNESRECOMP_ROM_EXPECTED_CRC32,
    .game_id                  = SNESRECOMP_ROM_GAME_ID,
    .build_version            = "dev",
    .game_info                = &kGameInfo,
    .num_players              = 2,     /* SoM supports 2-player co-op */
    .sram_path                = "saves/save.srm",
};

#ifndef __ANDROID__
#undef main   /* desktop: keep plain main() even if SDL_main.h remapped it */
int main(int argc, char **argv)
#else
__attribute__((visibility("default"))) int SDL_main(int argc, char **argv)
#endif
{
    return snesrecomp_desktop_main(&kGameHost, argc, argv);
}