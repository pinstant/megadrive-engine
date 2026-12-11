#include "emulator.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static MDEngine e;
int main(int argc,char **argv) {
    if(argc!=3) return 2;
    FILE *f=fopen(argv[1],"rb"); if(!f)return 3;
    fseek(f,0,SEEK_END); long n=ftell(f); rewind(f);
    unsigned char *rom=malloc(n); if(fread(rom,1,n,f)!=(size_t)n)return 4; fclose(f);
    fprintf(stderr,"initialise\n");
    if(!md_init(&e,rom,n,0))return 5; free(rom);
    fprintf(stderr,"run\n");
    for(int i=0;i<180;++i) {
        e.buttons[0]=(i>=60 && i<65)?(1u<<CLOWNMDEMU_BUTTON_START):0;
        md_frame(&e,48000);
        if(e.audio_frames<800 || e.audio_frames>801)return 6;
    }
    fprintf(stderr,"capture\n");
    MDState *s=malloc(sizeof(*s)); md_capture(&e,s);
    md_frame(&e,48000); uint32_t expected[MD_WIDTH*MD_HEIGHT]; memcpy(expected,e.pixels,sizeof(expected));
    if(!md_restore(&e,s))return 7;
    md_frame(&e,48000); if(memcmp(expected,e.pixels,sizeof(expected)))return 8;
    s->rom_hash^=1; if(md_restore(&e,s))return 9;
    char path[1024]; snprintf(path,sizeof(path),"%s.ppm",argv[2]);
    f=fopen(path,"wb"); fprintf(f,"P6\n%u %u\n255\n",e.width,e.height);
    unsigned nonblack=0;
    for(unsigned y=0;y<e.height;++y)for(unsigned x=0;x<e.width;++x) {
        uint32_t c=e.pixels[y*MD_WIDTH+x]; unsigned char rgb[]={c>>16,c>>8,c};
        fwrite(rgb,1,3,f); nonblack+=(c&0xffffff)!=0;
    }
    fclose(f);
    printf("%s: %ux%u, lit pixels %u, state %zu bytes, deterministic state restore OK\n",argv[1],e.width,e.height,nonblack,sizeof(*s));
    free(s); md_free(&e); return nonblack?0:10;
}
