#include "mvp_tsp_switch.h"

#ifdef THERMA_PRODUCTION
#include "adc_service.h"
#include "mvp_sources.h"
#include "pinout.h"

#if MVP_TSP_SWITCH_GPIO_ENABLED
static bool heating;

static void select_measurement(void)
{
    HAL_GPIO_WritePin(MVP_TSP_SWITCH_PORT,MVP_TSP_SWITCH_PIN,
                      MVP_TSP_SWITCH_HEAT_HIGH?GPIO_PIN_RESET:GPIO_PIN_SET);
    heating=false;
}
#endif

void mvp_tsp_switch_init(void)
{
#if MVP_TSP_SWITCH_GPIO_ENABLED
    MVP_TSP_SWITCH_CLOCK_ENABLE();
    select_measurement();
    GPIO_InitTypeDef config={.Pin=MVP_TSP_SWITCH_PIN,.Mode=GPIO_MODE_OUTPUT_PP,
                             .Pull=GPIO_NOPULL,.Speed=GPIO_SPEED_FREQ_LOW};
    HAL_GPIO_Init(MVP_TSP_SWITCH_PORT,&config);
#endif
}

bool mvp_tsp_switch_heat(void)
{
#if MVP_TSP_SWITCH_GPIO_ENABLED && MVP_SOURCES_GPIO_ENABLED
    if(!mvp_sources_ready() || adc_tsp_status()!=ADC_TSP_IDLE)return false;
    HAL_GPIO_WritePin(MVP_TSP_SWITCH_PORT,MVP_TSP_SWITCH_PIN,
                      MVP_TSP_SWITCH_HEAT_HIGH?GPIO_PIN_SET:GPIO_PIN_RESET);
    heating=true;
    return true;
#else
    return false;
#endif
}

bool mvp_tsp_switch_capture(void)
{
#if MVP_TSP_SWITCH_GPIO_ENABLED
    if(heating && adc_tsp_start(select_measurement))return true;
    (void)mvp_tsp_switch_stop();
#endif
    return false;
}

bool mvp_tsp_switch_stop(void)
{
    mvp_sources_stop();
#if MVP_TSP_SWITCH_GPIO_ENABLED
    select_measurement();
#endif
    return adc_tsp_abort();
}
#endif
