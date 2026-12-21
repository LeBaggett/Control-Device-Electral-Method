#include "hmi_service.h"
#include "hmi_uart.h"
#include "modbus_slave.h"
#include "bench_config.h"
#include "pinout.h"
#include "bench_diag.h"
#include "n1040.h"
#include "adc_service.h"
#include "source2.h"
#include "procedure.h"
#include "history_bridge.h"
#include "oven_link.h"
#include <stdio.h>
#include <string.h>
volatile hmi_debug_t g_hmi_debug;
static uint16_t registers[HMI_REGISTER_COUNT];
static uint16_t saturated_age(unsigned seen,uint32_t age){return !seen || age>65535U?65535U:(uint16_t)age;}
void hmi_register_snapshot(uint16_t r[HMI_REGISTER_COUNT],uint32_t now){
 memset(r,0,HMI_REGISTER_COUNT*sizeof(*r));
 r[HMI_REG_SIGNATURE]=0xca15;r[HMI_REG_MAP_VERSION]=HMI_MAP_VERSION;r[HMI_REG_FIRMWARE_VERSION]=BENCH_VERSION_WORD;r[HMI_REG_UPTIME_S]=(uint16_t)(now/1000U);
 r[HMI_REG_FLAGS]=(uint16_t)(g_bench_debug.link_up?1U:0U);r[HMI_REG_FLAGS]|=(uint16_t)(BENCH_SOURCE2_DAC_UNLOCKED?0U:0x0100U); /* Bit8 DAC locked; bit9 now clear (limited writes). */
 r[HMI_REG_NOVUS_COUNT]=(uint16_t)g_n1040_debug.count;r[HMI_REG_NOVUS_UART_ERRORS]=(uint16_t)g_rs485_debug.uart_errors;
 r[HMI_REG_HMI_REQUESTS]=(uint16_t)g_hmi_debug.requests;r[HMI_REG_BOOT_STAGE]=(uint16_t)g_bench_debug.boot_stage;
 for(unsigned i=0;i<g_n1040_debug.count && i<N1040_MAX_NODES;i++){
  n1040_node_t n=g_n1040_debug.node[i];unsigned b=HMI_NOVUS_BASE+HMI_NOVUS_STRIDE*i;
  r[b+HMI_NOVUS_ADDRESS]=(uint16_t)n.address;
  int32_t temperature=n.pv_tenths;
#ifdef THERMA_PRODUCTION
  if(n.valid && !n.unit_fahrenheit && n.address>=245U && n.address<=247U)
   temperature+=procedure_temperature_offset(247U-n.address);
#endif
  r[b+HMI_NOVUS_TEMPERATURE]=(uint16_t)temperature;r[b+HMI_NOVUS_VALID]=(uint16_t)n.valid;
  r[b+HMI_NOVUS_ONLINE]=(uint16_t)n.online;r[b+HMI_NOVUS_STATUS]=(uint16_t)n.status3;r[b+HMI_NOVUS_ERROR]=(uint16_t)n.last_error;
  r[b+HMI_NOVUS_AGE]=saturated_age(n.pv_seen,now-n.last_pv_ms);r[b+HMI_NOVUS_TIMEOUTS]=(uint16_t)n.timeouts;
  r[b+HMI_NOVUS_RESPONSES]=(uint16_t)n.responses;r[b+HMI_NOVUS_FAHRENHEIT]=(uint16_t)n.unit_fahrenheit;
  if(n.valid){r[HMI_REG_NOVUS_VALID_COUNT]++;r[HMI_REG_FLAGS]|=(uint16_t)(1U<<(i+1));}
 }
 r[HMI_REG_NOVUS_POLL_MS]=BENCH_N1040_POLL_MS;r[HMI_REG_MAX_LOOP_GAP_MS]=(uint16_t)g_bench_debug.max_gap_ms;
 r[HMI_REG_HMI_UART_ERROR]=(uint16_t)g_hmi_uart_debug.uart_error;r[HMI_REG_HMI_UART_ERRORS]=(uint16_t)g_hmi_uart_debug.uart_errors;
 r[HMI_REG_LINK_CHANGES]=(uint16_t)g_bench_debug.link_changes;r[HMI_REG_FATAL_CODE]=(uint16_t)g_bench_debug.fatal_code;
 r[HMI_REG_ETH_LINK]=(uint16_t)(g_bench_debug.link_up!=0U);
 r[HMI_REG_ADC_VALID]=(uint16_t)g_adc_debug.valid;r[HMI_REG_ADC_MEAN_RAW]=(uint16_t)g_adc_debug.mean_raw;
 r[HMI_REG_ADC_MIN_RAW]=(uint16_t)g_adc_debug.min_raw;r[HMI_REG_ADC_MAX_RAW]=(uint16_t)g_adc_debug.max_raw;
 r[HMI_REG_ADC_MV]=(uint16_t)g_adc_debug.millivolts;r[HMI_REG_ADC_SAMPLE_HZ]=BENCH_ADC_SAMPLE_HZ;
 r[HMI_REG_ADC_BLOCKS]=(uint16_t)g_adc_debug.blocks;r[HMI_REG_ADC_ERROR]=(uint16_t)g_adc_debug.error;
 r[HMI_REG_ADC_PHASE]=(uint16_t)g_adc_debug.phase;r[HMI_REG_ADC_REFERENCE_MV]=BENCH_ADC_REFERENCE_MV;
 r[HMI_REG_ADC_SKIPPED_BLOCKS]=(uint16_t)g_adc_debug.skipped_blocks;
 r[HMI_REG_SOURCE2_REQUEST_MA]=(uint16_t)g_source2_debug.requested_ma;r[HMI_REG_SOURCE2_ENABLE]=(uint16_t)g_source2_debug.enabled;
 r[HMI_REG_SOURCE2_DAC_CODE]=(uint16_t)g_source2_debug.dac_code;r[HMI_REG_SOURCE2_COMMAND_MV]=(uint16_t)g_source2_debug.command_mv;
 r[HMI_REG_SOURCE2_STATE]=(uint16_t)g_source2_debug.state;r[HMI_REG_SOURCE2_ERROR]=(uint16_t)g_source2_debug.last_error;
 procedure_snapshot(r);
#ifdef THERMA_BENCH_IO
 uint16_t mv=0,oven_state=0,oven_target=0,flags=0;
 uint32_t ua=0;
 int16_t oven_pv=0;
 if(adc_current_read_mv(&mv)){r[HMI_REG_BENCH_CURRENT_MV]=mv;flags|=1U;}
 if(adc_current_read_ua(&ua)){
  const uint32_t ma=ua/1000U+(ua%1000U>=500U);
  r[HMI_REG_BENCH_CURRENT_MA]=(uint16_t)(ma>65535U?65535U:ma);
  r[HMI_REG_BENCH_CURRENT_UA_LO]=(uint16_t)ua;
  r[HMI_REG_BENCH_CURRENT_UA_HI]=(uint16_t)(ua>>16);
  flags|=2U;
  if(!BENCH_CURRENT_UV_PER_A)flags|=8U;
 }
 if(oven_bench_read(&oven_pv,&oven_state,&oven_target)){
  r[HMI_REG_BENCH_OVEN_PV]=(uint16_t)oven_pv;
  r[HMI_REG_BENCH_OVEN_STATE]=oven_state;
  r[HMI_REG_BENCH_OVEN_TARGET]=oven_target;
  flags|=4U;
 }
 r[HMI_REG_BENCH_SENSOR_FLAGS]=flags;
#endif
#ifdef THERMA_PRODUCTION
 history_snapshot(r,now);
#endif
}
static uint8_t hmi_write(uint16_t offset,uint16_t value,uint32_t now){
 if(offset==HMI_REG_SOURCE2_REQUEST_MA || offset==HMI_REG_SOURCE2_ENABLE){
#ifdef THERMA_PRODUCTION
  return 4;
#else
  return source2_write(offset,value,now);
#endif
 }
 return procedure_write(offset,value,now);
}
void hmi_init(uint32_t now){
 memset((void *)&g_hmi_debug,0,sizeof(g_hmi_debug));
 if(BENCH_HMI_ENABLED)hmi_uart_init(now);
}
void hmi_step(uint32_t now){
 if(!BENCH_HMI_ENABLED)return;
 hmi_uart_step(now);
 uint8_t request[256],reply[133];size_t n=hmi_uart_take_frame(request,sizeof(request));
 if(!n)return;
 hmi_register_snapshot(registers,now);slave_result_t result;
 size_t length=mb_slave_handle(request,n,BENCH_HMI_ADDRESS,registers,HMI_REGISTER_COUNT,hmi_write,now,reply,sizeof(reply),&result);
 if(result==SLAVE_IGNORED){g_hmi_debug.ignored++;return;}
 if(result==SLAVE_CRC_ERROR){g_hmi_debug.crc_errors++;return;}
 if(result==SLAVE_BAD_FRAME){g_hmi_debug.bad_frames++;return;}
 g_hmi_debug.requests++;g_hmi_debug.last_request_ms=now;
 if(result==SLAVE_OK)source2_link_seen(now);
 if(result==SLAVE_EXCEPTION)g_hmi_debug.exceptions++;
 if(length && !hmi_uart_busy() && hmi_uart_send(reply,length))g_hmi_debug.responses++;
 else g_hmi_debug.tx_failures++;
}
int hmi_json(char *out,size_t capacity){
 if(!out || !capacity)return -1;
 int n=snprintf(out,capacity,"{\"enabled\":%u,\"uart\":\"UART4\",\"tx_pin\":\"%s\",\"rx_pin\":\"%s\",\"baud\":%u,\"address\":%u,\"parity\":%u,\"readonly\":false,\"write_offsets\":[58,59],\"procedure_write_ranges\":[[64,75],[96,97],[102,102]],\"map_version\":4,\"init_status\":%lu,\"requests\":%lu,\"responses\":%lu,\"exceptions\":%lu,\"crc_errors\":%lu,\"bad_frames\":%lu,\"ignored\":%lu,\"tx_failures\":%lu,\"last_request_ms\":%lu,\"rx_bytes\":%lu,\"uart_error\":%lu,\"uart_errors\":%lu,\"restarts\":%lu,\"tx_timeouts\":%lu}",
 BENCH_HMI_ENABLED,BENCH_HMI_TX_NAME,BENCH_HMI_RX_NAME,BENCH_HMI_BAUD,BENCH_HMI_ADDRESS,BENCH_HMI_PARITY,
 (unsigned long)g_hmi_uart_debug.init_status,(unsigned long)g_hmi_debug.requests,
 (unsigned long)g_hmi_debug.responses,(unsigned long)g_hmi_debug.exceptions,
 (unsigned long)g_hmi_debug.crc_errors,(unsigned long)g_hmi_debug.bad_frames,
 (unsigned long)g_hmi_debug.ignored,(unsigned long)g_hmi_debug.tx_failures,
 (unsigned long)g_hmi_debug.last_request_ms,(unsigned long)g_hmi_uart_debug.rx_bytes,
 (unsigned long)g_hmi_uart_debug.uart_error,(unsigned long)g_hmi_uart_debug.uart_errors,
 (unsigned long)g_hmi_uart_debug.restarts,(unsigned long)g_hmi_uart_debug.tx_timeouts);
 if(n<0 || (size_t)n>=capacity){out[0]=0;return -1;}return n;
}
