#include "stm32u0xx.h"
#include "bench_link.h"

/* First three words are the host command interface. Modes 0/1/2 = quiet/pilot/ID. */
volatile struct {
    uint32_t magic, mode, requested_id, ticks, edges, pb4, vdd_mv, min_mv, max_mv;
    uint32_t adc_raw, errors, frames, active_id, revision;
    uint32_t window_count, rises[32];
} tag_diag = { .magic = 0x54444731, .mode = 1, .requested_id = 101, .revision = 2 };

enum { TICKS_PER_UNIT = 2048, PIN = 1u << 3 };
static volatile uint32_t high_tone, remaining, segment;
static uint32_t tx_word;
static void next_segment(void)
{
    if (segment == 66) {
        segment = 0;
        ++tag_diag.frames;
    }
    if (!segment) {
        tag_diag.active_id = (uint16_t)tag_diag.requested_id;
        tx_word = (tag_diag.active_id << 16) | id_crc((uint16_t)tag_diag.active_id);
    }
    /* Sync B x4, A x1. Then 32 bits, B x1 or x2 followed by A x1. */
    high_tone = (segment & 1u) == 0;
    unsigned units = 1;
    if (!segment) units = 4;
    else if (high_tone) units += (tx_word >> (31 - (segment - 2)/2)) & 1u;
    remaining = units * TICKS_PER_UNIT;
    ++segment;
}
/* PB4 = AF2 TIM3_CH1. Count rising edges on TI1FP1 with the timer's
 * external clock mode 1. PB4 remains an input to avoid driving U2 DATA. */
static void downlink_counter_init(void)
{
    RCC->APBENR1 |= RCC_APBENR1_TIM3EN;
    (void)RCC->APBENR1;
    TIM3->PSC = 0;
    TIM3->ARR = UINT16_MAX;
    TIM3->CCMR1 = TIM_CCMR1_CC1S_0;   /* Direct TI1, no filtering or prescaling. */
    TIM3->CCER = TIM_CCER_CC1E;        /* Noninverted input. */
    TIM3->SMCR = (5u << TIM_SMCR_TS_Pos) | (7u << TIM_SMCR_SMS_Pos);
    GPIOB->AFR[0] = (GPIOB->AFR[0] & ~(15u << 16)) | (2u << 16);
    GPIOB->MODER = (GPIOB->MODER & ~(3u << 8)) | (2u << 8);
    TIM3->EGR = TIM_EGR_UG;
    TIM3->SR = 0;
    TIM3->CR1 = TIM_CR1_CEN;
}
void SysTick_Handler(void)
{
    static unsigned phase, previous_mode = 99;
    unsigned mode = tag_diag.mode;
    if (mode != previous_mode) {
        segment = remaining = high_tone = phase = 0;
        previous_mode = mode;
    }
    static uint16_t previous_count;
    static uint32_t sample_count, rises;
    uint16_t count = (uint16_t)TIM3->CNT;
    /* Unsigned subtraction covers a timer wrap between SysTicks. */
    uint16_t delta = (uint16_t)(count - previous_count);
    previous_count = count;
    tag_diag.edges += delta;
    rises += delta;
    tag_diag.pb4 = (GPIOB->IDR >> 4) & 1u;
    if (++sample_count == 1280) {
        tag_diag.rises[tag_diag.window_count % 32] = rises;
        ++tag_diag.window_count;
        sample_count = rises = 0;
    }
    ++tag_diag.ticks;
    if (mode != 1 && mode != 2) { GPIOB->BRR = PIN; return; }
    if (mode == 2) {
        if (!remaining) next_segment();
        --remaining;
    }
    unsigned period = mode == 2 && high_tone ? 4 : 6;
    if (++phase >= period) phase = 0;
    GPIOB->BSRR = phase < 2 ? PIN : PIN << 16;
}
static void adc_init(void)
{
    RCC->APBENR2 |= RCC_APBENR2_ADCEN;
    (void)RCC->APBENR2;
    ADC1->CFGR2 = ADC_CFGR2_CKMODE_0;
    ADC1_COMMON->CCR |= ADC_CCR_VREFEN;
    ADC1->CR = ADC_CR_ADVREGEN;
    for (volatile unsigned i=0; i<500; ++i) __NOP();
    ADC1->CR |= ADC_CR_ADCAL;
    unsigned limit = 100000;
    while ((ADC1->CR & ADC_CR_ADCAL) && --limit) {}
    if (!limit) { ++tag_diag.errors; return; }
    for (volatile unsigned i=0; i<32; ++i) __NOP();
    ADC1->SMPR = ADC_SMPR_SMP1;
    ADC1->CHSELR = ADC_CHSELR_CHSEL12;
    ADC1->ISR = ADC_ISR_ADRDY;
    ADC1->CR |= ADC_CR_ADEN;
}
static void read_vdd(void)
{
    if (!(ADC1->ISR & ADC_ISR_ADRDY)) { ++tag_diag.errors; return; }
    ADC1->CR |= ADC_CR_ADSTART;
    unsigned limit = 100000;
    while (!(ADC1->ISR & ADC_ISR_EOC) && --limit) {}
    if (!limit) { ++tag_diag.errors; return; }
    unsigned raw = ADC1->DR;
    unsigned cal = *(const uint16_t *)0x1fff6ea4u;
    if (!raw || !cal || cal > 4095) { ++tag_diag.errors; return; }
    unsigned mv = (3000u * cal + raw/2) / raw;
    tag_diag.adc_raw = raw;
    tag_diag.vdd_mv = mv;
    if (!tag_diag.min_mv || mv < tag_diag.min_mv) tag_diag.min_mv = mv;
    if (mv > tag_diag.max_mv) tag_diag.max_mv = mv;
}
int main(void)
{
    RCC->IOPENR |= RCC_IOPENR_GPIOBEN;
    (void)RCC->IOPENR;
    GPIOB->BRR = PIN;
    GPIOB->MODER = (GPIOB->MODER & ~((3u<<6)|(3u<<8))) | (1u<<6);
    GPIOB->PUPDR &= ~((3u<<6)|(3u<<8));
    downlink_counter_init();
    adc_init();
    SysTick_Config(312);
    unsigned last_adc=0;
    for (;;) {
        uint32_t now = tag_diag.ticks;
        if (now - last_adc >= 1280) { last_adc = now; read_vdd(); }
    }
}
