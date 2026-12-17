#ifndef BENCH_PINOUT_H
#define BENCH_PINOUT_H
#include "stm32f7xx_hal.h"
/* NUCLEO-F767ZI / MB1137, UM1974. LD1 PB0, LD2 PB7, LD3 PB14. */
#define BENCH_LED_GREEN_PORT GPIOB
#define BENCH_LED_GREEN_PIN GPIO_PIN_0
#define BENCH_LED_YELLOW_PORT GPIOB
#define BENCH_LED_YELLOW_PIN GPIO_PIN_7
#define BENCH_LED_RED_PORT GPIOB
#define BENCH_LED_RED_PIN GPIO_PIN_14
#define BENCH_ETH_PA_PINS (GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_7)
#define BENCH_ETH_PC_PINS (GPIO_PIN_1|GPIO_PIN_4|GPIO_PIN_5)
#define BENCH_ETH_PG_PINS (GPIO_PIN_11|GPIO_PIN_13)
#define BENCH_ETH_PB_PINS GPIO_PIN_13
/* PD4 is reserved only for BENCH_RS485_MANUAL_DIRECTION=1.
 * Automatic-direction modules use no DE/RE GPIO.
 * USART2: independent of USART3/ST-LINK virtual COM and RMII pins.
 * PD4 drives DE and /RE tied together: LOW=receive, HIGH=transmit. */
#define BENCH_RS485_TX_PIN GPIO_PIN_5
#define BENCH_RS485_RX_PIN GPIO_PIN_6
#define BENCH_RS485_DIR_PORT GPIOD
#define BENCH_RS485_DIR_PIN GPIO_PIN_4
/* Actual IHM wiring confirmed 2026-11-27: PD1=TX, PD0=RX, AF8.
 * Keep port, clock and diagnostic names together when remapping. */
#define BENCH_HMI_PORT GPIOD
#define BENCH_HMI_GPIO_CLOCK_ENABLE() __HAL_RCC_GPIOD_CLK_ENABLE()
#define BENCH_HMI_TX_PIN GPIO_PIN_1
#define BENCH_HMI_RX_PIN GPIO_PIN_0
#define BENCH_HMI_TX_NAME "PD1"
#define BENCH_HMI_RX_NAME "PD0"
/* ADC1 input 6, single-ended: PA6. No front-end gain assumed. */
#define BENCH_ADC_PORT GPIOA
#define BENCH_ADC_PIN GPIO_PIN_6
#define BENCH_ADC_CHANNEL ADC_CHANNEL_6
#define BENCH_ADC_PIN_NAME "PA6"
#define BENCH_ADC_GPIO_CLOCK_ENABLE() __HAL_RCC_GPIOA_CLK_ENABLE()
/* MAX471 output after voltage conditioning. CN9-1. */
#define BENCH_CURRENT_PIN GPIO_PIN_3
#define BENCH_CURRENT_CHANNEL ADC_CHANNEL_3
/* Optional source 2 DAC only; relay/SELECT/heater pins are still undefined. */
#define BENCH_SOURCE2_DAC_PORT GPIOA
#define BENCH_SOURCE2_DAC_PIN GPIO_PIN_4
#define BENCH_SOURCE2_DAC_CHANNEL DAC_CHANNEL_1
#define BENCH_SOURCE2_DAC_NAME "PA4"
#define BENCH_SOURCE2_DAC_GPIO_CLOCK_ENABLE() __HAL_RCC_GPIOA_CLK_ENABLE()
#endif
