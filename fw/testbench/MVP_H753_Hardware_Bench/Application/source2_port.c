#include "source2_port.h"
#include "bench_config.h"
#include "pinout.h"
#if BENCH_SOURCE2_DAC_UNLOCKED
static DAC_HandleTypeDef dac;
#endif
uint32_t source2_port_init(void){
#if BENCH_SOURCE2_DAC_UNLOCKED
 BENCH_SOURCE2_DAC_GPIO_CLOCK_ENABLE();__HAL_RCC_DAC12_CLK_ENABLE();
 GPIO_InitTypeDef gpio={0};gpio.Pin=BENCH_SOURCE2_DAC_PIN;gpio.Mode=GPIO_MODE_ANALOG;gpio.Pull=GPIO_NOPULL;
 HAL_GPIO_Init(BENCH_SOURCE2_DAC_PORT,&gpio);
 dac.Instance=DAC1;
 HAL_StatusTypeDef status=HAL_DAC_Init(&dac);if(status!=HAL_OK)return status;
 DAC_ChannelConfTypeDef config={0};config.DAC_SampleAndHold=DAC_SAMPLEANDHOLD_DISABLE;
 config.DAC_Trigger=DAC_TRIGGER_NONE;config.DAC_OutputBuffer=DAC_OUTPUTBUFFER_ENABLE;
 config.DAC_ConnectOnChipPeripheral=DAC_CHIPCONNECT_DISABLE;config.DAC_UserTrimming=DAC_TRIMMING_FACTORY;
 status=HAL_DAC_ConfigChannel(&dac,&config,BENCH_SOURCE2_DAC_CHANNEL);if(status!=HAL_OK)return status;
 /* Load zero BEFORE connecting the DAC output. No relay or heater is enabled. */
 status=HAL_DAC_SetValue(&dac,BENCH_SOURCE2_DAC_CHANNEL,DAC_ALIGN_12B_R,0);if(status!=HAL_OK)return status;
 return HAL_DAC_Start(&dac,BENCH_SOURCE2_DAC_CHANNEL);
#else
 /* Locked build leaves PA4 untouched. Physical isolation is external. */
 return 0;
#endif
}
uint32_t source2_port_write(uint16_t code){
#if BENCH_SOURCE2_DAC_UNLOCKED
 return HAL_DAC_SetValue(&dac,BENCH_SOURCE2_DAC_CHANNEL,DAC_ALIGN_12B_R,code);
#else
 return code?1U:0U;
#endif
}
