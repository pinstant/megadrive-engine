/* SPDX-License-Identifier: AGPL-3.0-or-later */
#include "emulator.h"
#include <stdlib.h>
#include <string.h>
static void colour(void *u, cc_u16f i, cc_u16f c) {
    MDEngine *e = u;
    if (i < 192) e->palette[i] = 0xFF000000u | ((c & 15) * 17u << 16) |
        (((c >> 4) & 15) * 17u << 8) | (((c >> 8) & 15) * 17u);
}
static void line(void *u, cc_u16f y, const cc_u8l *p, cc_u16f l, cc_u16f r, cc_u16f w, cc_u16f h) {
    MDEngine *e = u;
    if (w > MD_WIDTH || h > MD_HEIGHT || y >= h) return;
    e->width = w; e->height = h;
    if (r > w) r = w;
    for (unsigned x = l; x < r; ++x) e->pixels[y * MD_WIDTH + x] = e->palette[p[x] % 192];
}
static cc_bool input(void *u, cc_u8f player, ClownMDEmu_Button b) {
    return player < 2 && b < CLOWNMDEMU_BUTTON_MAX && ((((MDEngine *)u)->buttons[player] >> b) & 1);
}
static void fm(void *u, ClownMDEmu *c, size_t n, void (*gen)(ClownMDEmu *, cc_s16l *, size_t)) {
    MDEngine *e = u;
    if (n <= MD_AUDIO_MAX - e->fm_count) { gen(c, e->fm + e->fm_count * 2, n); e->fm_count += n; }
}
static void psg(void *u, ClownMDEmu *c, size_t n, void (*gen)(ClownMDEmu *, cc_s16l *, size_t)) {
    MDEngine *e = u;
    if (n <= MD_AUDIO_MAX - e->psg_count) { gen(c, e->psg + e->psg_count, n); e->psg_count += n; }
}
/* CD hardware is disabled. The core still calls these at frame end. */
static void discard_cd(void *u, ClownMDEmu *c, size_t n, void (*gen)(ClownMDEmu *, cc_s16l *, size_t)) {
    (void)u; (void)c; (void)n; (void)gen;
}
int md_init(MDEngine *e, const uint8_t *rom, size_t size, int pal) {
    if (!rom || size < 512 || size > 4 * 1024 * 1024 || (size & 1) || memcmp(rom + 0x100, "SEGA", 4)) return 0;
    memset(e, 0, sizeof(*e));
    e->rom = calloc(size / 2, sizeof(*e->rom));
    if (!e->rom) return 0;
    e->rom_hash = 2166136261u;
    for (size_t i = 0; i < size; ++i) e->rom_hash = (e->rom_hash ^ rom[i]) * 16777619u;
    for (size_t i = 0; i < size / 2; ++i) e->rom[i] = (rom[2*i] << 8) | rom[2*i+1];
    e->callbacks.user_data = e;
    e->callbacks.colour_updated = colour; e->callbacks.scanline_rendered = line;
    e->callbacks.input_requested = input;
    e->callbacks.fm_audio_to_be_generated = fm; e->callbacks.psg_audio_to_be_generated = psg;
    e->callbacks.pcm_audio_to_be_generated = discard_cd; e->callbacks.cdda_audio_to_be_generated = discard_cd;
    ClownMDEmu_InitialConfiguration config = {0};
    config.general.region = CLOWNMDEMU_REGION_OVERSEAS;
    config.general.tv_standard = pal ? CLOWNMDEMU_TV_STANDARD_PAL : CLOWNMDEMU_TV_STANDARD_NTSC;
    ClownMDEmu_Constant_Initialise();
    ClownMDEmu_Initialise(&e->core, &config, &e->callbacks);
    ClownMDEmu_SetCartridge(&e->core, e->rom, size / 2);
    e->width = 320; e->height = 224;
    md_reset(e);
    return 1;
}
void md_reset(MDEngine *e) { ClownMDEmu_HardReset(&e->core, cc_true, cc_false); e->audio_remainder = 0; }
void md_frame(MDEngine *e, unsigned rate) {
    e->fm_count = e->psg_count = 0;
    ClownMDEmu_Iterate(&e->core);
    unsigned divisor = e->core.configuration.tv_standard == CLOWNMDEMU_TV_STANDARD_PAL ? 50 : 60000;
    e->audio_remainder += rate * (divisor == 50 ? 1 : 1001);
    unsigned n = e->audio_remainder / divisor;
    e->audio_remainder %= divisor;
    if (n > 2048) n = 2048;
    e->audio_frames = n;
    for (unsigned i = 0; i < n; ++i) for (unsigned ch = 0; ch < 2; ++ch) {
        int v = e->fm_count ? e->fm[(i * e->fm_count / n) * 2 + ch] : 0;
        if (e->psg_count) v += e->psg[i * e->psg_count / n] / 8;
        e->audio[i*2+ch] = v > 32767 ? 32767 : v < -32768 ? -32768 : v;
    }
}
void md_capture(MDEngine *e, MDState *s) {
    memset(s, 0, sizeof(*s));
    s->magic = 0x4d445331; s->version = 1; s->rom_hash = e->rom_hash;
    s->pal = e->core.configuration.tv_standard;
    ClownMDEmu_SaveState(&e->core, &s->core);
    s->controllers = e->core.controller_manager.state;
    memcpy(s->palette, e->palette, sizeof(s->palette));
}
int md_restore(MDEngine *e, const MDState *s) {
    if (s->magic != 0x4d445331 || s->version != 1 || s->rom_hash != e->rom_hash || s->pal != (uint32_t)e->core.configuration.tv_standard) return 0;
    ClownMDEmu_LoadState(&e->core, &s->core);
    e->core.controller_manager.state = s->controllers;
    memcpy(e->palette, s->palette, sizeof(e->palette));
    e->audio_remainder = 0;
    return 1;
}
void md_free(MDEngine *e) { free(e->rom); e->rom = NULL; }
