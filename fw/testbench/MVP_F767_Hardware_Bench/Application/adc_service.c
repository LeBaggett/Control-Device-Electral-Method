#include "adc_service.h"
#include "adc_stats.h"
#include "bench_config.h"
#include "pinout.h"
#include <stdio.h>

ADC_HandleTypeDef g_adc_handle;
DMA_HandleTypeDef g_adc_dma;
volatile adc_debug_t g_adc_debug;
static TIM_HandleTypeDef timer;
/* SRAM1 (.bss), reachable by DMA2. D-cache remains disabled globally.
 * Each completed half is copied before DMA wraps; no float/HTTP work in ISR. */
enum { ADC_BLOCK_SCANS = 32, ADC_INPUTS = BENCH_CURRENT_ADC_ENABLED ? 3 : 1 };
static uint16_t dma_samples[2 * ADC_BLOCK_SCANS * ADC_INPUTS] __attribute__((aligned(32)));
static volatile uint16_t mailbox[ADC_INPUTS][ADC_BLOCK_SCANS];
#if BENCH_CURRENT_ADC_ENABLED
static adc_stats_t measurement_current, heating_current;
#endif
static volatile uint32_t sequence,block_ms;
static uint32_t consumed;

static void publish(ADC_HandleTypeDef *adc,unsigned offset){
 if(adc!=&g_adc_handle)return;
 sequence++;__DMB();
 for(unsigned scan=0;scan<ADC_BLOCK_SCANS;scan++){
  for(unsigned rank=0;rank<ADC_INPUTS;rank++){
   mailbox[rank][scan]=dma_samples[offset+scan*ADC_INPUTS+rank];
  }
 }
 block_ms=HAL_GetTick();__DMB();sequence++;
}
void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *adc){publish(adc,0);}
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *adc){publish(adc,ADC_BLOCK_SCANS*ADC_INPUTS);}
void HAL_ADC_ErrorCallback(ADC_HandleTypeDef *adc){
 if(adc==&g_adc_handle){g_adc_debug.error|=HAL_ADC_GetError(adc);g_adc_debug.valid=0;}
}
static int checked(HAL_StatusTypeDef status){
 g_adc_debug.init_status=(uint32_t)status;
 return status==HAL_OK;
}
void adc_init(void){
 g_adc_debug.phase=1;
 BENCH_ADC_GPIO_CLOCK_ENABLE();__HAL_RCC_ADC1_CLK_ENABLE();
 __HAL_RCC_DMA2_CLK_ENABLE();__HAL_RCC_TIM2_CLK_ENABLE();
 GPIO_InitTypeDef gpio={0};gpio.Pin=BENCH_ADC_PIN;gpio.Mode=GPIO_MODE_ANALOG;gpio.Pull=GPIO_NOPULL;
 HAL_GPIO_Init(BENCH_ADC_PORT,&gpio);
#if BENCH_CURRENT_ADC_ENABLED
 __HAL_RCC_GPIOC_CLK_ENABLE();
 gpio.Pin=BENCH_CURRENT_MEASURE_PIN;
 HAL_GPIO_Init(GPIOA,&gpio);
 gpio.Pin=BENCH_CURRENT_HEAT_PIN;
 HAL_GPIO_Init(GPIOC,&gpio);
#endif
 g_adc_dma.Instance=DMA2_Stream0;g_adc_dma.Init.Channel=DMA_CHANNEL_0;
 g_adc_dma.Init.Direction=DMA_PERIPH_TO_MEMORY;g_adc_dma.Init.PeriphInc=DMA_PINC_DISABLE;
 g_adc_dma.Init.MemInc=DMA_MINC_ENABLE;g_adc_dma.Init.PeriphDataAlignment=DMA_PDATAALIGN_HALFWORD;
 g_adc_dma.Init.MemDataAlignment=DMA_MDATAALIGN_HALFWORD;g_adc_dma.Init.Mode=DMA_CIRCULAR;
 g_adc_dma.Init.Priority=DMA_PRIORITY_HIGH;g_adc_dma.Init.FIFOMode=DMA_FIFOMODE_DISABLE;
 g_adc_debug.phase=2;if(!checked(HAL_DMA_Init(&g_adc_dma)))return;
 g_adc_handle.Instance=ADC1;__HAL_LINKDMA(&g_adc_handle,DMA_Handle,g_adc_dma);
 g_adc_handle.Init.ClockPrescaler=ADC_CLOCK_SYNC_PCLK_DIV4;
 g_adc_handle.Init.Resolution=ADC_RESOLUTION_12B;
 g_adc_handle.Init.ScanConvMode=BENCH_CURRENT_ADC_ENABLED?ENABLE:DISABLE;g_adc_handle.Init.EOCSelection=ADC_EOC_SINGLE_CONV;
 g_adc_handle.Init.NbrOfConversion=ADC_INPUTS;g_adc_handle.Init.ExternalTrigConv=ADC_EXTERNALTRIGCONV_T2_TRGO;
 g_adc_handle.Init.ExternalTrigConvEdge=ADC_EXTERNALTRIGCONVEDGE_RISING;
 g_adc_handle.Init.DMAContinuousRequests=ENABLE;
 g_adc_debug.phase=3;if(!checked(HAL_ADC_Init(&g_adc_handle)))return;
 ADC_ChannelConfTypeDef channel={0};channel.Channel=BENCH_ADC_CHANNEL;channel.Rank=1U;
 channel.SamplingTime=ADC_SAMPLETIME_480CYCLES;

 if(!checked(HAL_ADC_ConfigChannel(&g_adc_handle,&channel)))return;
#if BENCH_CURRENT_ADC_ENABLED
 channel.Channel=BENCH_CURRENT_MEASURE_CHANNEL;channel.Rank=2U;
 if(!checked(HAL_ADC_ConfigChannel(&g_adc_handle,&channel)))return;
 channel.Channel=BENCH_CURRENT_HEAT_CHANNEL;channel.Rank=3U;
 if(!checked(HAL_ADC_ConfigChannel(&g_adc_handle,&channel)))return;
#endif
 /* F767 ADC has no H7-style user calibration. APB1 = HCLK/4,
  * TIMPRE=0, therefore TIM2 advances at 2 x PCLK1. */
 uint32_t hz=HAL_RCC_GetPCLK1Freq()*2U;
 g_adc_debug.phase=5;
 if (hz != 84000000U || (RCC->DCKCFGR1 & RCC_DCKCFGR1_TIMPRE)) {
  g_adc_debug.init_status=HAL_ERROR;return;
 }
 timer.Instance=TIM2;timer.Init.Prescaler=hz/1000000U-1U;
 timer.Init.Period=1000000U/BENCH_ADC_SAMPLE_HZ-1U;timer.Init.CounterMode=TIM_COUNTERMODE_UP;
 if(!checked(HAL_TIM_Base_Init(&timer)))return;
 TIM_MasterConfigTypeDef trigger={0};trigger.MasterOutputTrigger=TIM_TRGO_UPDATE;
 trigger.MasterSlaveMode=TIM_MASTERSLAVEMODE_DISABLE;
 if(!checked(HAL_TIMEx_MasterConfigSynchronization(&timer,&trigger)))return;
 HAL_NVIC_SetPriority(DMA2_Stream0_IRQn,7,0);HAL_NVIC_EnableIRQ(DMA2_Stream0_IRQn);
 HAL_NVIC_SetPriority(ADC_IRQn,7,0);HAL_NVIC_EnableIRQ(ADC_IRQn);
 g_adc_debug.phase=6;
 /* DMA is armed first. Timer starts last, after complete setup. */
 if(!checked(HAL_ADC_Start_DMA(&g_adc_handle,(uint32_t *)dma_samples,2U*ADC_BLOCK_SCANS*ADC_INPUTS)))return;
 if(!checked(HAL_TIM_Base_Start(&timer))){(void)HAL_ADC_Stop_DMA(&g_adc_handle);return;}
 g_adc_debug.phase=7;
}
void adc_step(uint32_t now){
 if(g_adc_debug.error){
  if(g_adc_debug.phase==7){(void)HAL_TIM_Base_Stop(&timer);(void)HAL_ADC_Stop_DMA(&g_adc_handle);g_adc_debug.phase=8;}
  g_adc_debug.valid=0;return;
 }
 uint32_t first=sequence;
 if(first!=consumed && !(first&1U)){
  uint16_t values[ADC_INPUTS][ADC_BLOCK_SCANS];__DMB();
  for(unsigned rank=0;rank<ADC_INPUTS;rank++){
   for(unsigned i=0;i<ADC_BLOCK_SCANS;i++)values[rank][i]=mailbox[rank][i];
  }
  uint32_t timestamp=block_ms;__DMB();
  if(first==sequence){
   adc_stats_t stats=adc_block_stats(values[0],BENCH_ADC_REFERENCE_MV);
   uint32_t delta=(first-consumed)/2U;
   g_adc_debug.skipped_blocks+=delta-1U;consumed=first;
   g_adc_debug.blocks+=delta;g_adc_debug.last_block_ms=timestamp;
   g_adc_debug.mean_raw=stats.mean;g_adc_debug.min_raw=stats.minimum;g_adc_debug.max_raw=stats.maximum;
   g_adc_debug.last_raw=values[0][ADC_BLOCK_SCANS-1];
#if BENCH_CURRENT_ADC_ENABLED
   measurement_current=adc_block_stats(values[1],BENCH_ADC_REFERENCE_MV);
   heating_current=adc_block_stats(values[2],BENCH_ADC_REFERENCE_MV);
#endif
   /* Nominal ADC input voltage, not calibrated DUT Vf. Use unrounded block mean. */
   g_adc_debug.millivolts=stats.millivolts;
   g_adc_debug.input_voltage=stats.volts;
  }
 }
 g_adc_debug.valid=g_adc_debug.phase==7 && g_adc_debug.blocks && (uint32_t)(now-g_adc_debug.last_block_ms)<=BENCH_ADC_STALE_MS;
}
int adc_json(char *out,size_t capacity){
 if(!out || !capacity)return -1;
 int n=snprintf(out,capacity,"{\"pin\":\"%s\",\"bits\":12,\"sample_hz\":%u,\"reference_mv_nominal\":%u,\"phase\":%lu,\"init_status\":%lu,\"error\":%lu,\"valid\":%lu,\"mean_raw\":%lu,\"min_raw\":%lu,\"max_raw\":%lu,\"input_mv\":%lu,\"blocks\":%lu,\"skipped_blocks\":%lu}",BENCH_ADC_PIN_NAME,BENCH_ADC_SAMPLE_HZ,BENCH_ADC_REFERENCE_MV,
 (unsigned long)g_adc_debug.phase,(unsigned long)g_adc_debug.init_status,(unsigned long)g_adc_debug.error,
 (unsigned long)g_adc_debug.valid,(unsigned long)g_adc_debug.mean_raw,(unsigned long)g_adc_debug.min_raw,
 (unsigned long)g_adc_debug.max_raw,(unsigned long)g_adc_debug.millivolts,(unsigned long)g_adc_debug.blocks,
 (unsigned long)g_adc_debug.skipped_blocks);
 if(n<0 || (size_t)n>=capacity){out[0]=0;return -1;}
 return n;
}

#if BENCH_CURRENT_ADC_ENABLED
static void current_microamps(char out[24], const adc_stats_t *stats,
                              uint32_t uv_per_a, uint32_t zero_uv){
 if(!g_adc_debug.valid || !uv_per_a || stats->maximum==4095U){
  (void)snprintf(out,24,"null");
  return;
 }
 uint32_t measured_uv=(uint32_t)(stats->volts*1000000.0f+0.5f);
 uint32_t signal_uv=measured_uv>zero_uv?measured_uv-zero_uv:0U;
 uint64_t ua=((uint64_t)signal_uv*1000000U+uv_per_a/2U)/uv_per_a;
 if(ua>UINT32_MAX){(void)snprintf(out,24,"null");return;}
 (void)snprintf(out,24,"%lu",(unsigned long)ua);
}
#endif

int adc_current_json(char *out,size_t capacity){
 if(!out || !capacity)return -1;
#if BENCH_CURRENT_ADC_ENABLED
 char measurement_ua[24],heating_ua[24];
 current_microamps(measurement_ua,&measurement_current,
                   BENCH_CURRENT_MEASURE_UV_PER_A,BENCH_CURRENT_MEASURE_ZERO_UV);
 current_microamps(heating_ua,&heating_current,
                   BENCH_CURRENT_HEAT_UV_PER_A,BENCH_CURRENT_HEAT_ZERO_UV);
 int n=snprintf(out,capacity,
  "{\"enabled\":true,\"samples_valid\":%s,\"sample_hz\":%u,"
  "\"measurement\":{\"pin\":\"PA3\",\"raw\":%lu,\"mv\":%lu,\"ua\":%s},"
  "\"heating\":{\"pin\":\"PC0\",\"raw\":%lu,\"mv\":%lu,\"ua\":%s}}",
  g_adc_debug.valid?"true":"false",BENCH_ADC_SAMPLE_HZ,
  (unsigned long)measurement_current.mean,(unsigned long)measurement_current.millivolts,measurement_ua,
  (unsigned long)heating_current.mean,(unsigned long)heating_current.millivolts,heating_ua);
#else
 int n=snprintf(out,capacity,"{\"enabled\":false}");
#endif
 if(n<0 || (size_t)n>=capacity){out[0]=0;return -1;}
 return n;
}
