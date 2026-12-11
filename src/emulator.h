#ifndef MD_ENGINE_H
#define MD_ENGINE_H
#include "clownmdemu.h"
#include <stdint.h>
#define MD_WIDTH 320
#define MD_HEIGHT 480
#define MD_AUDIO_MAX 8192
typedef struct {
    ClownMDEmu core;
    ClownMDEmu_Callbacks callbacks;
    uint32_t pixels[MD_WIDTH * MD_HEIGHT], palette[192];
    uint16_t buttons[2];
    unsigned width, height, fm_count, psg_count, audio_remainder;
    cc_s16l fm[MD_AUDIO_MAX * 2], psg[MD_AUDIO_MAX];
    int16_t audio[2048 * 2];
    unsigned audio_frames;
    cc_u16l *rom;
    uint32_t rom_hash;
} MDEngine;
typedef struct {
    uint32_t magic, version, rom_hash, pal;
    ClownMDEmu_StateBackup core;
    ControllerManager_State controllers;
    uint32_t palette[192];
} MDState;
int md_init(MDEngine *e, const uint8_t *rom, size_t size, int pal);
void md_frame(MDEngine *e, unsigned rate);
void md_reset(MDEngine *e);
void md_capture(MDEngine *e, MDState *s);
int md_restore(MDEngine *e, const MDState *s);
void md_free(MDEngine *e);
#endif
