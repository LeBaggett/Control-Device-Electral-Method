#include "board.h"
#include "pinout.h"
#include "main.h"
#include "bench_diag.h"
void bench_board_leds(uint32_t green,uint32_t yellow,uint32_t red) {
 HAL_GPIO_WritePin(BENCH_LED_GREEN_PORT,BENCH_LED_GREEN_PIN,green?GPIO_PIN_SET:GPIO_PIN_RESET);
 HAL_GPIO_WritePin(BENCH_LED_YELLOW_PORT,BENCH_LED_YELLOW_PIN,yellow?GPIO_PIN_SET:GPIO_PIN_RESET);
 HAL_GPIO_WritePin(BENCH_LED_RED_PORT,BENCH_LED_RED_PIN,red?GPIO_PIN_SET:GPIO_PIN_RESET);
}
static void clock_init(void) {
 RCC_OscInitTypeDef osc = {0};
 RCC_ClkInitTypeDef clk = {0};
 __HAL_RCC_PWR_CLK_ENABLE();
 __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
 /* Internal HSI16; 16 / 16 * 336 / 2 = 168 MHz, without overdrive. */
 osc.OscillatorType = RCC_OSCILLATORTYPE_HSI;
 osc.HSIState = RCC_HSI_ON;
 osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
 osc.PLL.PLLState = RCC_PLL_ON;
 osc.PLL.PLLSource = RCC_PLLSOURCE_HSI;
 osc.PLL.PLLM = 16;
 osc.PLL.PLLN = 336;
 osc.PLL.PLLP = RCC_PLLP_DIV2;
 osc.PLL.PLLQ = 7;
 if (HAL_RCC_OscConfig(&osc) != HAL_OK) bench_fatal(3);
 clk.ClockType = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK |
                 RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
 clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
 clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
 clk.APB1CLKDivider = RCC_HCLK_DIV4;
 clk.APB2CLKDivider = RCC_HCLK_DIV2;
 if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_5) != HAL_OK) bench_fatal(4);
 SystemCoreClockUpdate();
 g_bench_debug.core_hz = SystemCoreClock;
 g_bench_debug.hclk_hz = HAL_RCC_GetHCLKFreq();
}
void bench_board_init(void) {
 __HAL_RCC_GPIOB_CLK_ENABLE();
 bench_board_leds(0, 0, 0);
 GPIO_InitTypeDef gpio = {0};
 gpio.Pin = BENCH_LED_GREEN_PIN | BENCH_LED_YELLOW_PIN | BENCH_LED_RED_PIN;
 gpio.Mode = GPIO_MODE_OUTPUT_PP;
 gpio.Speed = GPIO_SPEED_FREQ_LOW;
 HAL_GPIO_Init(GPIOB, &gpio);
 clock_init();
}
