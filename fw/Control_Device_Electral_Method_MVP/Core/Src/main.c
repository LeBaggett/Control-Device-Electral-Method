#include "main.h"
#include "board.h"
#include "bench_config.h"
#include "bench_diag.h"
#include "net_service.h"
#include "n1040.h"
#include "hmi_service.h"
#include "adc_service.h"
#include "source2.h"
#include "session_inputs.h"

int main(void)
{
    SCB_EnableICache();
    HAL_Init();
    bench_diag_init(HAL_GetTick());
    g_bench_debug.boot_stage = 1;
    bench_board_init();
    g_bench_debug.boot_stage = 3;
    source2_init(HAL_GetTick());
    adc_init();
    n1040_init(HAL_GetTick());
    hmi_init(HAL_GetTick());
    bench_net_init();

    for (;;) {
        uint32_t now = HAL_GetTick();
        source2_step(now);
        adc_step(now);
        n1040_step(now);
        mvp_session_inputs_step(HAL_GetTick());
        hmi_step(HAL_GetTick());
        bench_net_step();
        bench_diag_step(HAL_GetTick());
        bench_board_leds((HAL_GetTick()/BENCH_HEARTBEAT_MS) & 1U,
                         g_bench_debug.link_up, 0);
    }
}

void bench_fatal(uint32_t code){
 g_bench_debug.fatal_code=code;g_bench_debug.boot_stage=99;
 g_bench_debug.cfsr=SCB->CFSR;g_bench_debug.hfsr=SCB->HFSR;
 g_bench_debug.bfar=SCB->BFAR;g_bench_debug.mmfar=SCB->MMFAR;
 __disable_irq();bench_board_leds(0,0,1);for(;;)__NOP();
}
void Error_Handler(void){bench_fatal(100);}
