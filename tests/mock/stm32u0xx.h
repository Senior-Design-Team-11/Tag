#include <stdint.h>
struct Mock { uint32_t AFR[2],APBENR1,APBENR2,ARR,BRR,BSRR,CCER,CCMR1,CCR,CFGR2,CHSELR,CNT,CR,CR1,DR,EGR,IDR,IOPENR,ISR,MODER,PSC,PUPDR,SMCR,SMPR,SR; };
static struct Mock vGPIOA;
#define GPIOA (&vGPIOA)
static struct Mock vGPIOB;
#define GPIOB (&vGPIOB)
static struct Mock vTIM3;
#define TIM3 (&vTIM3)
static struct Mock vRCC;
#define RCC (&vRCC)
static struct Mock vADC1;
#define ADC1 (&vADC1)
static struct Mock vADC1_COMMON;
#define ADC1_COMMON (&vADC1_COMMON)
#define ADC_CCR_VREFEN 1u
#define ADC_CFGR2_CKMODE_0 1u
#define ADC_CHSELR_CHSEL12 1u
#define ADC_CR_ADCAL 1u
#define ADC_CR_ADEN 1u
#define ADC_CR_ADSTART 1u
#define ADC_CR_ADVREGEN 1u
#define ADC_ISR_ADRDY 1u
#define ADC_ISR_EOC 1u
#define ADC_SMPR_SMP1 1u
#define RCC_APBENR1_TIM3EN 1u
#define RCC_APBENR2_ADCEN 1u
#define RCC_IOPENR_GPIOAEN 1u
#define RCC_IOPENR_GPIOBEN 1u
#define TIM_CCER_CC1E 1u
#define TIM_CCMR1_CC1S_0 1u
#define TIM_CR1_CEN 1u
#define TIM_EGR_UG 1u
#define TIM_SMCR_SMS_Pos 1u
#define TIM_SMCR_TS_Pos 1u
#define __NOP() ((void)0)
#define SysTick_Config(x) ((void)0)


