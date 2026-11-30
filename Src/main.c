/*
 * Passive ranging tag: pilot-tone test firmware (STM32U031K8).
 *
 * Toggles the ADG902 RF switch (SW_CTRL, PB3) at ~2.13 kHz with 1/3 duty, forever,
 * so the scanner sees the tag's backscatter as a 2.13 kHz tone. No downlink/ID yet.
 * The LED (PA9) gives a short blink once a second so you can see it is running.
 *
 * Pins (tag netlist, UFQFPN32):
 *   PB3  pin 26  SW_CTRL -> ADG902 IN   (high = switch closed)
 *   PA9  pin 19  LED_C   -> red LED -> 10k -> GND   (high = LED on, ~80 uA)
 *   PB4  pin 27  DATA    <- TLV7031 comparator (downlink, unused here)
 *   PB5  pin 28  ID_SET  <- SW1 (unused here)
 *   PA13/PA14    SWDIO/SWCLK (left alone so the debugger keeps working)
 *
 * Timing: the CPU stays on the reset clock (MSI 4 MHz). SysTick fires at 6400 Hz;
 * every 3rd tick starts a period, and PB3 is high for 1 of the 3 ticks:
 *   4 MHz / 625 = 6400 Hz,  6400 / 3 = 2133.3 Hz,  duty 1/3 (156 us high, 312 us low).
 * MSI is only accurate to about +/-1 %, which is fine for a bench test. The final
 * firmware uses LPTIM on the 32 kHz LSI with period 15 / high 5 (same 2.13 kHz, 1/3).
 *
 * The CPU never sleeps here (keeps SWD hot-plug reliable); draw is about 1 mA.
 */

#include "stm32u0xx.h"

#define SYSCLK_HZ        4000000u
#define TICK_HZ          6400u                 /* 3 ticks per pilot period */
#define TICKS_PER_PERIOD 3u
#define TICKS_HIGH       1u
#define LED_PERIOD_TICKS TICK_HZ               /* 1 s */
#define LED_ON_TICKS     (TICK_HZ / 20u)       /* 50 ms blink */

#define SW_PIN   3u    /* PB3 */
#define LED_PIN  9u    /* PA9 */

static volatile uint32_t s_led_ticks;

void SysTick_Handler(void)
{
    static uint32_t phase;

    if (phase < TICKS_HIGH) {
        GPIOB->BSRR = 1u << SW_PIN;
    } else {
        GPIOB->BRR = 1u << SW_PIN;
    }
    if (++phase >= TICKS_PER_PERIOD) {
        phase = 0;
    }

    if (++s_led_ticks >= LED_PERIOD_TICKS) {
        s_led_ticks = 0;
    }
    if (s_led_ticks < LED_ON_TICKS) {
        GPIOA->BSRR = 1u << LED_PIN;
    } else {
        GPIOA->BRR = 1u << LED_PIN;
    }
}

/* Push-pull output, low speed, no pull, starting low. */
static void gpio_output(GPIO_TypeDef *port, uint32_t pin)
{
    port->BRR = 1u << pin;
    port->OTYPER &= ~(1u << pin);
    port->OSPEEDR &= ~(3u << (2u * pin));
    port->PUPDR &= ~(3u << (2u * pin));
    port->MODER = (port->MODER & ~(3u << (2u * pin))) | (1u << (2u * pin));
}

int main(void)
{
    RCC->IOPENR |= RCC_IOPENR_GPIOAEN | RCC_IOPENR_GPIOBEN;
    (void)RCC->IOPENR;                          /* let the clock enable take effect */

    gpio_output(GPIOB, SW_PIN);
    gpio_output(GPIOA, LED_PIN);

    SysTick->LOAD = SYSCLK_HZ / TICK_HZ - 1u;   /* 624 */
    SysTick->VAL = 0;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_ENABLE_Msk;

    for (;;) {
        /* everything happens in SysTick_Handler */
    }
}
