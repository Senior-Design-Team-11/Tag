#include <assert.h>
#include <stdio.h>
#define main firmware_main
#include "../Src/tag_diag.c"
#undef main
static void run(unsigned ticks) {while(ticks--) SysTick_Handler();}
static void button(int on,unsigned ticks){GPIOB->IDR=on?32:0;run(ticks);}
static void envelope(int ms,int hz){
    static double phase;
    for(int i=0;i<(int)(ms*12.8205128+.5);i++){
        phase+=hz/12820.5128;
        if(phase>=1){TIM3->CNT+=(unsigned)phase;phase-=(unsigned)phase;}
        SysTick_Handler();
    }
}
static void frame(unsigned id,int corrupt,int hz){
    uint32_t word=(id<<16)|id_crc(id);
    if(corrupt)word^=1;
    envelope(32,hz);envelope(8,0);
    for(int i=0;i<32;i++){envelope(word>>31?16:8,hz);envelope(8,0);word<<=1;}
}
static void check_uplink(void)
{
    uint32_t expected=((uint32_t)TAG_ID<<16)|id_crc(TAG_ID);
    for (unsigned k=0;k<80;k++) {
        next_segment();
        assert(remaining==128);
        if (k<8) assert(high_tone==!(k&1u));
        else if (k<16) assert(high_tone==(k<13));
        else {
            assert(high_tone==((expected>>31)^(k&1u)));
            if (k&1u) expected<<=1;
        }
    }
    next_segment();
    assert(tag_diag.frames==1 && segment==1 && tag_diag.active_id==TAG_ID);
}
int main(void){
    check_uplink();
    assert(tag_diag.requested_id==TAG_ID && tag_diag.mode==0);
    button(1,25);button(0,40);assert(!tag_diag.mode);
    button(1,321);assert(tag_diag.mode==2);run(13000);assert(tag_diag.mode==2 && GPIOA->BSRR==(1u<<9));
    button(0,330);button(1,330);assert(tag_diag.mode==1);
    int lit=0,dark=0;
    for(int i=0;i<13000;i++){run(1);if(GPIOA->BSRR==(1u<<9))lit++;else dark++;}
    assert(lit>3000 && dark>9000);
    button(0,330);button(1,330);button(0,330);assert(!tag_diag.mode);
    frame(TAG_ID^1,0,10000);frame(TAG_ID,1,10000);frame(TAG_ID,0,1000);frame(TAG_ID,0,50000);
    assert(tag_diag.rx_matches==0 && tag_diag.rx_frames==1);
    frame(TAG_ID,0,10000);
    assert(tag_diag.rx_matches==1 && tag_diag.last_rx_id==TAG_ID && ack_ticks);
    unsigned flashes=0; int previous=0;
    for(int i=0;i<8000;i++){run(1);int on=GPIOA->BSRR==(1u<<9);if(on&&!previous)++flashes;previous=on;assert(tag_diag.mode==0 && GPIOB->BRR==PIN);}
    /* The first acknowledgement pulse is already on when frame() returns. */
    assert(flashes==3);
    printf("%d: bounce, held press, three modes, CRC, wrong ID/rate, 10 kHz match and three quiet-mode flashes PASS\n",TAG_ID);
}
