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
enum { ADC_BLOCK_SCANS = 32, ADC_INPUTS = BENCH_CURRENT_ADC_ENABLED ? 2 : 1 };
static uint16_t dma_samples[2 * ADC_BLOCK_SCANS * ADC_INPUTS] __attribute__((aligned(32)));
static volatile uint16_t mailbox[ADC_INPUTS][ADC_BLOCK_SCANS];
#if BENCH_CURRENT_ADC_ENABLED
static adc_stats_t shared_current;
#endif
static volatile uint32_t sequence,block_ms;
static uint32_t consumed;
#ifdef THERMA_PRODUCTION
_Static_assert(MVP_TSP_SCAN_COUNT == ADC_BLOCK_SCANS, "TSP uses one DMA half");
static volatile adc_tsp_state_t tsp_state;
static uint32_t tsp_start_ms;
#endif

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
void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *adc){
#ifdef THERMA_PRODUCTION
 if(adc==&g_adc_handle && tsp_state==ADC_TSP_BUSY){
  CLEAR_BIT(TIM2->CR1,TIM_CR1_CEN);
  __DMB();
  tsp_state=ADC_TSP_READY;
  return;
 }
#endif
 publish(adc,0);
}
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *adc){publish(adc,ADC_BLOCK_SCANS*ADC_INPUTS);}
void HAL_ADC_ErrorCallback(ADC_HandleTypeDef *adc){
 if(adc==&g_adc_handle){
  g_adc_debug.error|=HAL_ADC_GetError(adc);g_adc_debug.valid=0;
#ifdef THERMA_PRODUCTION
  if(tsp_state==ADC_TSP_BUSY || tsp_state==ADC_TSP_READY){
   CLEAR_BIT(TIM2->CR1,TIM_CR1_CEN);
   tsp_state=ADC_TSP_FAILED;
  }
#endif
 }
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
 gpio.Pin=BENCH_CURRENT_PIN;
 HAL_GPIO_Init(GPIOA,&gpio);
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
 channel.Channel=BENCH_CURRENT_CHANNEL;channel.Rank=2U;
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
#ifdef THERMA_PRODUCTION
/* TIM2 MMS is update. Mask TRGO while loading ARR with UG. */
static void tsp_timer_load(uint32_t period_us,uint32_t count)
{
 CLEAR_BIT(TIM2->CR1,TIM_CR1_CEN);
 MODIFY_REG(TIM2->CR2,TIM_CR2_MMS,TIM_TRGO_ENABLE);
 TIM2->ARR=period_us-1U;
 TIM2->EGR=TIM_EGR_UG;
 TIM2->SR=0U;
 TIM2->CNT=count;
 MODIFY_REG(TIM2->CR2,TIM_CR2_MMS,TIM_TRGO_UPDATE);
}

bool adc_tsp_start(adc_tsp_commutate_fn commutate)
{
 if(!commutate || tsp_state!=ADC_TSP_IDLE || g_adc_debug.phase!=7 || g_adc_debug.error)
  return false;
 g_adc_debug.valid=0;
 (void)HAL_TIM_Base_Stop(&timer);
 if(HAL_ADC_Stop_DMA(&g_adc_handle)!=HAL_OK)goto fail;
 tsp_timer_load(MVP_TSP_PERIOD_US,MVP_TSP_PERIOD_US-BENCH_TSP_FIRST_VF_DELAY_US);
 tsp_state=ADC_TSP_BUSY;
 if(HAL_ADC_Start_DMA(&g_adc_handle,(uint32_t *)dma_samples,2U*ADC_BLOCK_SCANS*ADC_INPUTS)!=HAL_OK)
  goto fail;
 tsp_start_ms=HAL_GetTick();
 const uint32_t mask=__get_PRIMASK();
 __disable_irq();
 commutate();
 __DSB();
 SET_BIT(TIM2->CR1,TIM_CR1_CEN);
 __set_PRIMASK(mask);
 return true;
fail:
 tsp_state=ADC_TSP_FAILED;
 return false;
}

adc_tsp_state_t adc_tsp_status(void)
{
 return tsp_state;
}

bool adc_tsp_raw(unsigned index,uint16_t *vf,uint16_t *current)
{
 if(tsp_state!=ADC_TSP_READY || index>=ADC_BLOCK_SCANS || !vf)return false;
#if !BENCH_CURRENT_ADC_ENABLED
 if(current)return false;
#endif
 __DMB();
 *vf=dma_samples[index*ADC_INPUTS];
#if BENCH_CURRENT_ADC_ENABLED
 if(current)*current=dma_samples[index*ADC_INPUTS+1U];
#endif
 return true;
}

bool adc_tsp_abort(void)
{
 const uint32_t mask=__get_PRIMASK();
 __disable_irq();
 if(tsp_state!=ADC_TSP_IDLE){
  CLEAR_BIT(TIM2->CR1,TIM_CR1_CEN);
  tsp_state=ADC_TSP_FAILED;
 }
 __set_PRIMASK(mask);
 return tsp_state==ADC_TSP_IDLE || adc_tsp_resume();
}

bool adc_tsp_resume(void)
{
 if(tsp_state==ADC_TSP_IDLE || tsp_state==ADC_TSP_BUSY)return false;
 CLEAR_BIT(TIM2->CR1,TIM_CR1_CEN);
 if(HAL_ADC_Stop_DMA(&g_adc_handle)!=HAL_OK)goto fail;
 tsp_timer_load(1000000U/BENCH_ADC_SAMPLE_HZ,0);
 consumed=sequence;
 g_adc_debug.blocks=0;
 g_adc_debug.valid=0;
 g_adc_debug.error=0;
 if(HAL_ADC_Start_DMA(&g_adc_handle,(uint32_t *)dma_samples,2U*ADC_BLOCK_SCANS*ADC_INPUTS)!=HAL_OK)
  goto fail;
 tsp_state=ADC_TSP_IDLE;
 if(HAL_TIM_Base_Start(&timer)!=HAL_OK)goto fail;
 return true;
fail:
 tsp_state=ADC_TSP_FAILED;
 return false;
}
#endif

void adc_step(uint32_t now){
#ifdef THERMA_PRODUCTION
 if(tsp_state!=ADC_TSP_IDLE){
  if(g_adc_debug.error || (tsp_state==ADC_TSP_BUSY &&
      now-tsp_start_ms>(MVP_TSP_PERIOD_US*MVP_TSP_SCAN_COUNT)/1000U+20U)){
   CLEAR_BIT(TIM2->CR1,TIM_CR1_CEN);
   tsp_state=ADC_TSP_FAILED;
  }
  return;
 }
#endif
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
   shared_current=adc_block_stats(values[1],BENCH_ADC_REFERENCE_MV);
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
static bool current_from_uv(uint32_t measured_uv,uint32_t scale,uint32_t zero,uint32_t *ua)
{
 if(!scale || !ua)return false;
 const uint32_t signal=measured_uv>zero?measured_uv-zero:0U;
 const uint64_t value=((uint64_t)signal*1000000U+scale/2U)/scale;
 if(value>UINT32_MAX)return false;
 *ua=(uint32_t)value;
 return true;
}

static uint32_t current_scale(void)
{
#if defined(THERMA_BENCH_IO)
 if(!BENCH_CURRENT_UV_PER_A)return BENCH_CURRENT_NOMINAL_UV_PER_A;
#endif
 return BENCH_CURRENT_UV_PER_A;
}

static uint32_t current_zero(void)
{
 return BENCH_CURRENT_UV_PER_A?BENCH_CURRENT_ZERO_UV:0U;
}

static bool current_from_block(uint32_t *ua)
{
 if(!g_adc_debug.valid || shared_current.maximum>=4095U)return false;
 return current_from_uv((uint32_t)(shared_current.volts*1000000.0f+0.5f),
                        current_scale(),current_zero(),ua);
}
#endif

#if defined(THERMA_PRODUCTION) || defined(THERMA_BENCH_IO)
bool adc_current_read_ua(uint32_t *ua)
{
#if BENCH_CURRENT_ADC_ENABLED
 return current_from_block(ua);
#else
 (void)ua;
 return false;
#endif
}

#endif

#ifdef THERMA_BENCH_IO
bool adc_current_read_mv(uint16_t *mv)
{
#if BENCH_CURRENT_ADC_ENABLED
 if(!mv || !g_adc_debug.valid || shared_current.maximum>=4095U)return false;
 *mv=(uint16_t)shared_current.millivolts;
 return true;
#else
 (void)mv;
 return false;
#endif
}
#endif

int adc_current_json(char *out,size_t capacity){
 if(!out || !capacity)return -1;
#if BENCH_CURRENT_ADC_ENABLED
 char ua[24]="null";
 uint32_t current;
 if(current_from_block(&current))(void)snprintf(ua,sizeof(ua),"%lu",(unsigned long)current);
 int n=snprintf(out,capacity,
  "{\"enabled\":true,\"samples_valid\":%s,\"sample_hz\":%u,"
  "\"phase\":null,\"pin\":\"PA3\",\"raw\":%lu,\"mv\":%lu,\"ua\":%s,"
  "\"scale_uv_per_a\":%lu,\"zero_uv\":%lu,\"estimated\":%s,\"saturated\":%s}",
  g_adc_debug.valid?"true":"false",BENCH_ADC_SAMPLE_HZ,
  (unsigned long)shared_current.mean,(unsigned long)shared_current.millivolts,ua,
  (unsigned long)current_scale(),(unsigned long)current_zero(),
  !BENCH_CURRENT_UV_PER_A && current_scale()?"true":"false",
  shared_current.maximum==4095U?"true":"false");
#else
 int n=snprintf(out,capacity,"{\"enabled\":false}");
#endif
 if(n<0 || (size_t)n>=capacity){out[0]=0;return -1;}
 return n;
}
