 #include "main.h"
#include "board.h"
#include "bench_diag.h"
#include "bench_config.h"
#include "net_service.h"
#include "n1040.h"
#include "hmi_service.h"
#include "adc_service.h"
#include "source2.h"
#include "procedure.h"
#ifdef THERMA_PRODUCTION
#include "mvp_sources.h"
#include "mvp_tsp_switch.h"
#endif
int main(void) {
 /* Stage 1 uses I-cache only. D-cache deliberately OFF to isolate DMA issues.
  * DMA descriptors/RX pool/heap are still explicitly placed in dedicated SRAM1 regions.
  * Enabling D-cache requires its own cache/MPU validation in the next stage. */
 SCB_EnableICache();HAL_Init();bench_diag_init(HAL_GetTick());g_bench_debug.boot_stage=1;
 bench_board_init();g_bench_debug.boot_stage=3;
#ifdef THERMA_PRODUCTION
 mvp_sources_init();
 mvp_tsp_switch_init();
#endif
 /* Load the optional DAC's zero command immediately after clocks, before
  * network initialization. Locked builds do not configure the DAC pin. */
 source2_init(HAL_GetTick());procedure_init();adc_init();n1040_init(HAL_GetTick());hmi_init(HAL_GetTick());bench_net_init();
 uint32_t led_ms=HAL_GetTick(),green=0;
 for(;;){
  source2_step(HAL_GetTick());adc_step(HAL_GetTick());bench_diag_step(HAL_GetTick());n1040_step(HAL_GetTick());hmi_step(HAL_GetTick());procedure_step(HAL_GetTick());bench_net_step();uint32_t now=HAL_GetTick();
  if((uint32_t)(now-led_ms)>=BENCH_HEARTBEAT_MS){led_ms=now;green=!green;g_bench_debug.led_toggles++;}
  bench_board_leds(green,g_bench_debug.link_up,0);
 }
}
void bench_fatal(uint32_t code){
 g_bench_debug.fatal_code=code;g_bench_debug.boot_stage=99;
 g_bench_debug.cfsr=SCB->CFSR;g_bench_debug.hfsr=SCB->HFSR;
 g_bench_debug.bfar=SCB->BFAR;g_bench_debug.mmfar=SCB->MMFAR;
 __disable_irq();bench_board_leds(0,0,1);for(;;)__NOP();
}
void Error_Handler(void){bench_fatal(100);}
