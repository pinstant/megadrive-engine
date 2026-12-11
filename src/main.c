/* SPDX-License-Identifier: AGPL-3.0-or-later */
#include <pinstant/pin.h>
#include <pinstant/pin_engine.h>
#include "emulator.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
static MDEngine emu;
static struct pin_fb fb;
static int audio_opened;
static struct pin_audio_config audio_cfg = {48000, 2, PIN_AUDIO_S16, 4096};
static uint32_t battery_hash;
static void audio_restart(void) {
    if(audio_opened) pin_abi()->audio_close();
    audio_opened=PIN_ABI_HAS(pin_abi(),audio_open) && PIN_ABI_HAS(pin_abi(),audio_write) && PIN_ABI_HAS(pin_abi(),audio_close) && pin_abi()->audio_open(&audio_cfg)>=0;
    if(audio_cfg.rate<4000 || audio_cfg.rate>96000 || audio_cfg.channels!=2 || audio_cfg.format!=PIN_AUDIO_S16) {
        if(audio_opened) pin_abi()->audio_close();
        audio_opened=0; audio_cfg.rate=48000;
    }
}
static void lifecycle(const struct pin_event *ev) {
    if(ev->type==PIN_EV_PAUSED && audio_opened) { pin_abi()->audio_close(); audio_opened=0; }
    if(ev->type==PIN_EV_RESUMED) audio_restart();
}
static uint32_t hash(const void *data, size_t n) {
    const unsigned char *p = data; uint32_t h = 2166136261u;
    while (n--) h = (h ^ *p++) * 16777619u;
    return h;
}
static void battery_save(void) {
    size_t n = emu.core.state.external_ram.size;
    if (!emu.core.state.external_ram.non_volatile || !n || n > 65536) return;
    uint32_t h = hash(emu.core.state.external_ram.buffer, n);
    if (h != battery_hash && pin_save_write("battery.sav", emu.core.state.external_ram.buffer, n) >= 0) battery_hash = h;
}
static char slots[80];
static struct pin_overlay_item items[] = {
    {.id=1, .kind=PIN_OVI_SLOTS, .max=4, .label="Save states", .text=slots},
    {.id=2, .kind=PIN_OVI_BUTTON, .flags=PIN_OVF_CONFIRM|PIN_OVF_RESUMES, .label="Reset cartridge"},
    {.id=3, .kind=PIN_OVI_INFO, .label="Keyboard", .text="Arrows / Z X C / A S D / Enter"},
    {.id=4, .kind=PIN_OVI_INFO, .label="Compatibility", .text="Cartridges only; no CD or 32X"},
};
static void slot_labels(void) {
    slots[0] = 0;
    for (int i=0; i<4; ++i) {
        strcat(slots, pin_state_exists(i) ? "Saved" : "");
        if (i != 3) strcat(slots, "\n");
        pin_state_show_thumb(1, i);
    }
    pin_overlay_update(&items[0]);
}
/* Zero runs keep the large unused Mega CD RAM out of cloud saves. */
static void state_save(int slot) {
    MDState *s = malloc(sizeof(*s));
    unsigned char *out = malloc(sizeof(*s)*2+8);
    if (!s || !out) { free(s); free(out); return; }
    md_capture(&emu, s);
    memcpy(out, "MDZ2", 4);
    uint32_t checksum=hash(s,sizeof(*s));
    for(unsigned i=0;i<4;++i)out[4+i]=(checksum>>(i*8))&255;
    const unsigned char *p = (const void *)s;
    size_t k=8;
    for (size_t i=0; i<sizeof(*s);) {
        unsigned n=1;
        if (p[i] == 0) {
            while (n<255 && i+n<sizeof(*s) && !p[i+n]) ++n;
            out[k++]=0; out[k++]=n; i+=n;
        } else out[k++]=p[i++];
    }
    uint32_t thumb[160*120];
    for (unsigned y=0;y<120;++y) for(unsigned x=0;x<160;++x)
        thumb[y*160+x]=emu.pixels[(y*emu.height/120)*MD_WIDTH+x*emu.width/160];
    if (pin_state_write(slot,out,k,thumb,160,120)<0) pin_log("State write failed");
    free(out); free(s); slot_labels();
}
static void state_load(int slot) {
    size_t n; unsigned char *p=pin_state_load(slot,&n);
    MDState *s=calloc(1,sizeof(*s));
    if (p && s && n>=8 && !memcmp(p,"MDZ2",4)) {
        uint32_t checksum=0;
        for(unsigned j=0;j<4;++j)checksum|=(uint32_t)p[4+j]<<(j*8);
        size_t i=8,k=0; unsigned char *out=(void *)s;
        while(i<n && k<sizeof(*s)) {
            unsigned v=p[i++];
            if (v) out[k++]=v;
            else { if(i>=n || !p[i] || p[i]>sizeof(*s)-k) break; k+=p[i++]; }
        }
        if(i==n && k==sizeof(*s) && hash(s,sizeof(*s))==checksum && md_restore(&emu,s)) {
            if(!pin_paused()) audio_restart();
        } else pin_log("State rejected: incompatible or damaged");
    }
    free(p); free(s);
}
static void notice(const char *message) {
    for(int i=0;i<180 && !pin_quit_requested();++i) {
        pin_input_update();
        pin_fb_clear(&fb,PIN_RGB(12,17,30));
        pin_fb_text(&fb,32,70,2,PIN_RGB(80,220,220),"MEGA DRIVE ENGINE");
        pin_fb_text(&fb,32,130,1,PIN_RGB(240,240,240),message);
        pin_fb_present(&fb);
        if(pin_key_pressed(PIN_KEY_ESCAPE)||pin_pad_pressed(0,PIN_PAD_B)) break;
    }
}
static void controls(void) {
    static const int keys[]={PIN_KEY_UP,PIN_KEY_DOWN,PIN_KEY_LEFT,PIN_KEY_RIGHT,PIN_KEY_Z,PIN_KEY_X,PIN_KEY_C,PIN_KEY_A,PIN_KEY_S,PIN_KEY_D,PIN_KEY_ENTER,PIN_KEY_RIGHTSHIFT};
    static const int pads[]={PIN_PAD_UP,PIN_PAD_DOWN,PIN_PAD_LEFT,PIN_PAD_RIGHT,PIN_PAD_X,PIN_PAD_A,PIN_PAD_B,PIN_PAD_LB,PIN_PAD_Y,PIN_PAD_RB,PIN_PAD_START,PIN_PAD_BACK};
    for(int p=0;p<2;++p) {
        emu.buttons[p]=0;
        for(unsigned b=0;b<12;++b) if(pin_pad_down(p,pads[b]) || (p==0 && pin_key_down(keys[b]))) emu.buttons[p]|=1u<<b;
        int x=pin_pad_axis(p,PIN_PAD_AXIS_LX), y=pin_pad_axis(p,PIN_PAD_AXIS_LY);
        if(x<-12000) emu.buttons[p]|=1u<<CLOWNMDEMU_BUTTON_LEFT;
        if(x>12000) emu.buttons[p]|=1u<<CLOWNMDEMU_BUTTON_RIGHT;
        if(y<-12000) emu.buttons[p]|=1u<<CLOWNMDEMU_BUTTON_UP;
        if(y>12000) emu.buttons[p]|=1u<<CLOWNMDEMU_BUTTON_DOWN;
    }
}
int pin_main(int argc, char **argv) {
    (void)argc; (void)argv;
    if(pin_fb_init(&fb,640,480)<0) return 1;
    if(!pin_engine_launch() || !pin_engine_content(0)) { notice("Start a Mega Drive game from the dashboard."); pin_fb_free(&fb); return 0; }
    size_t size=0; uint8_t *rom=pin_game_load(pin_engine_content(0),&size);
    int pal=rom && size>=512 && !memchr(rom+0x1f0,'U',16) && memchr(rom+0x1f0,'E',16);
    if(!md_init(&emu,rom,size,pal)) { free(rom); notice("Unsupported ROM: use a raw .bin/.md/.gen cartridge."); pin_fb_free(&fb); return 1; }
    free(rom);
    size_t save_size; void *save=pin_save_load("battery.sav",&save_size);
    if(save && save_size==emu.core.state.external_ram.size && save_size<=65536) memcpy(emu.core.state.external_ram.buffer,save,save_size);
    free(save);
    battery_hash=hash(emu.core.state.external_ram.buffer,emu.core.state.external_ram.size);
    audio_restart(); pin_input_event_hook=lifecycle;
    pin_overlay_set("Mega Drive",items,sizeof(items)/sizeof(items[0])); slot_labels();
    uint64_t next=pin_time_us(), battery_at=next;
    unsigned remainder=0;
    while(!pin_quit_requested()) {
        pin_input_update();
        if(pin_save_requested()) battery_save();
        if(pin_quit_requested()) break;
        struct pin_event ev;
        while(pin_overlay_next(&ev)) {
            if(ev.code==2) { md_reset(&emu); if(!pin_paused()) audio_restart(); }
            if(ev.code==1 && ev.value>=0 && ev.value<4) {
                if(ev.value2==PIN_OVSLOT_SAVE) state_save(ev.value);
                if(ev.value2==PIN_OVSLOT_LOAD) state_load(ev.value);
                if(ev.value2==PIN_OVSLOT_DELETE) { pin_state_delete(ev.value); slot_labels(); }
            }
        }
        uint64_t now=pin_time_us();
        if(pin_paused()) { next=now; pin_fb_present(&fb); continue; }
        if(now>next && now-next>100000) next=now;
        if(now>=next) {
            controls(); md_frame(&emu,audio_cfg.rate);
            remainder += pal ? 20000*3 : 50050;
            next += remainder/3; remainder%=3;
            if(audio_opened) {
                unsigned sent=0;
                while(sent<emu.audio_frames) {
                    int n=pin_abi()->audio_write(emu.audio+sent*2,emu.audio_frames-sent);
                    if(n<=0) break;
                    sent+=n;
                }
            }
            if(now-battery_at>2000000) { battery_save(); battery_at=now; }
        }
        pin_fb_clear(&fb,0xff000000);
        /* Cached software image -> write-only framebuffer; fixed 4:3 display. */
        for(unsigned y=0;y<480;++y) for(unsigned x=0;x<640;++x)
            fb.pixels[y*fb.pitch+x]=emu.pixels[(y*emu.height/480)*MD_WIDTH+x*emu.width/640];
        pin_fb_present(&fb);
    }
    battery_save(); pin_overlay_clear();
    if(audio_opened) pin_abi()->audio_close();
    pin_input_event_hook=NULL; md_free(&emu); pin_fb_free(&fb); return 0;
}
