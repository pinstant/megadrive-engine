/* Execute the actual Pinstant frontend against a deterministic mock ABI. */
#include <pinstant/pin.h>
#include <pinstant/pin_engine.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int frame, opened, opens, closes, writes, rejected;
static unsigned char *state; static size_t state_size;
static const char *rom_path;
static struct pin_engine_launch launch;
static struct pin_abi abi;
const struct pin_abi *__pin_abi=&abi;
void (*pin_input_event_hook)(const struct pin_event *);
static int audio_open(struct pin_audio_config *cfg) { (void)cfg; opened=1; ++opens; return 0; }
static int audio_close(void) { opened=0; ++closes; return 0; }
static int audio_write(const void *p,uint32_t n) { (void)p; if(!opened)exit(31); ++writes; return n>128?128:n; }
const struct pin_engine_launch *pin_engine_launch(void) { return &launch; }
const char *pin_engine_content(int i) { return i==0?rom_path:NULL; }
void *pin_game_load(const char *path,size_t *size) {
    FILE *f=fopen(path,"rb"); if(!f)return NULL;
    fseek(f,0,SEEK_END); *size=ftell(f); rewind(f); void *p=malloc(*size);
    if(fread(p,1,*size,f)!=*size)exit(32); fclose(f); return p;
}
void *pin_save_load(const char *p,size_t *n) { (void)p; *n=0; return NULL; }
int pin_save_write(const char *p,const void *d,size_t n) { (void)p;(void)d;(void)n;return 0; }
int pin_fb_init(struct pin_fb *f,int w,int h) { memset(f,0,sizeof(*f));f->width=w;f->height=h;f->pitch=w;f->pixels=calloc(w*h,4);return 0; }
void pin_fb_free(struct pin_fb *f) { free(f->pixels); }
void pin_fb_clear(struct pin_fb *f,uint32_t c) { for(int i=0;i<f->width*f->height;++i)f->pixels[i]=c; }
int pin_fb_text(struct pin_fb *f,int x,int y,int s,uint32_t c,const char *t) { (void)f;(void)x;(void)y;(void)s;(void)c;(void)t;return 0; }
void pin_fb_present(struct pin_fb *f) { (void)f; }
uint64_t pin_time_us(void) { return (uint64_t)frame*16684; }
int pin_quit_requested(void) { return frame>=140; }
int pin_paused(void) { return frame>=80 && frame<84; }
int pin_save_requested(void) { return frame==140; }
void pin_input_update(void) {
    ++frame;
    struct pin_event ev={0};
    if(frame==80)ev.type=PIN_EV_PAUSED;
    if(frame==84)ev.type=PIN_EV_RESUMED;
    if(ev.type && pin_input_event_hook)pin_input_event_hook(&ev);
}
int pin_key_pressed(int k) { (void)k;return 0; }
int pin_key_down(int k) { return k==PIN_KEY_ENTER && frame>=30 && frame<35; }
int pin_pad_down(int s,int b) { (void)s;(void)b;return 0; }
int pin_pad_pressed(int s,int b) { (void)s;(void)b;return 0; }
int pin_pad_axis(int s,int a) { (void)s;(void)a;return 0; }
void pin_log(const char *fmt,...) { if(strstr(fmt,"rejected"))++rejected; }
int pin_overlay_set(const char *t,const struct pin_overlay_item *i,uint32_t n) { (void)t;(void)i;(void)n;return 0; }
int pin_overlay_update(const struct pin_overlay_item *i) { (void)i;return 0; }
int pin_overlay_clear(void) { return 0; }
int pin_state_exists(int s) { return s==0 && state!=NULL; }
int pin_state_show_thumb(uint32_t i,int s) { (void)i;(void)s;return 0; }
int pin_state_delete(int s) { (void)s;free(state);state=NULL;return 0; }
int pin_state_write(int s,const void *d,size_t n,const void *t,uint32_t w,uint32_t h) {
    (void)s;(void)t;(void)w;(void)h;
    state=malloc(n);memcpy(state,d,n);state_size=n;return 0;
}
void *pin_state_load(int s,size_t *n) { (void)s;*n=state_size;void *p=malloc(*n);memcpy(p,state,*n);if(frame==75)((unsigned char *)p)[4]^=1;return p; }
int pin_overlay_next(struct pin_event *e) {
    static int sent_frame;
    if(sent_frame==frame)return 0;
    sent_frame=frame;memset(e,0,sizeof(*e));e->code=1;e->value=0;e->type=PIN_EV_OVERLAY_ACTIVATE;
    if(frame==60)e->value2=PIN_OVSLOT_SAVE;
    else if(frame==70 || frame==75)e->value2=PIN_OVSLOT_LOAD;
    else if(frame==100)e->code=2;
    else return 0;
    return 1;
}
int main(int argc,char **argv) {
    if(argc!=2)return 2;rom_path=argv[1];
    memset(&abi,0,sizeof(abi));abi.size=sizeof(abi);
    abi.audio_open=audio_open;abi.audio_close=audio_close;abi.audio_write=audio_write;
    int result=pin_main(0,NULL);
    printf("Frontend: result=%d, frames=%d, audio opens/closes=%d/%d, partial writes=%d, compressed state=%zu, corruption rejects=%d\n",result,frame,opens,closes,writes,state_size,rejected);
    free(state);
    return result || opens!=closes || writes<100 || state_size>=1000000 || rejected!=1;
}
