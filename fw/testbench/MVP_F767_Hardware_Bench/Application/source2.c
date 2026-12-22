#include "hmi_register_map.h"
#include "source2.h"
#include "source2_port.h"
#include "bench_config.h"
#include <stdio.h>
#include <string.h>
volatile source2_debug_t g_source2_debug;
static uint8_t ready;
#ifndef THERMA_PRODUCTION
static int32_t command_offset_ua;
#endif
#ifdef THERMA_PRODUCTION
static bool session_owned;
#endif
int32_t source2_get_offset_ua(void){
#ifdef THERMA_PRODUCTION
 return 0;
#else
 return command_offset_ua;
#endif
}
bool source2_set_offset_ua(int32_t offset){
#ifdef THERMA_PRODUCTION
 (void)offset;return false;
#else
 if(g_source2_debug.enabled || offset < -BENCH_SOURCE2_MAX_OFFSET_UA ||
    offset > BENCH_SOURCE2_MAX_OFFSET_UA)return false;
 command_offset_ua=offset;return true;
#endif
}
static bool command_in_range(uint16_t milliamps){
 const int64_t ua=(int64_t)milliamps*1000+source2_get_offset_ua();
 return milliamps && ua>0 && ua*1100<=((int64_t)BENCH_SOURCE2_MAX_MV*1000000);
}
uint16_t source2_code_for_ma(uint16_t milliamps){
 /* Nominal circuit: Vdac[uV]=1100*I[mA]. Reference remains VDDA, not 2 V.
  * Floor the ceiling so rounding can NEVER command >2 V nominal. */
 uint64_t reference=(uint64_t)BENCH_SOURCE2_REFERENCE_MV*1000U;
 uint32_t ceiling=(uint32_t)((uint64_t)BENCH_SOURCE2_MAX_MV*4095U/BENCH_SOURCE2_REFERENCE_MV);
 if(!milliamps || !command_in_range(milliamps))return 0;
 uint64_t ua=(uint64_t)((int64_t)milliamps*1000+source2_get_offset_ua());
 uint64_t denominator=reference*1000U;
 uint32_t code=(uint32_t)((ua*1100U*4095U+denominator/2U)/denominator);
 return (uint16_t)(code>ceiling?ceiling:code);
}
static int apply(uint16_t code){
 uint32_t status=source2_port_write(code);g_source2_debug.hal_status=status;
 if(status){
  g_source2_debug.state=SOURCE2_FAULT;g_source2_debug.last_error=SOURCE2_DAC_ERROR;
  g_source2_debug.enabled=0;return 0;
 }
 g_source2_debug.dac_code=code;
 g_source2_debug.command_mv=((uint32_t)code*BENCH_SOURCE2_REFERENCE_MV+2047U)/4095U;
 return 1;
}
static int stop(unsigned reason){
 g_source2_debug.enabled=0;
 if(ready && !apply(0))return 0;
 if(g_source2_debug.state!=SOURCE2_FAULT)g_source2_debug.state=BENCH_SOURCE2_DAC_UNLOCKED?SOURCE2_OFF:SOURCE2_LOCKED;
 g_source2_debug.last_error=reason;return g_source2_debug.state!=SOURCE2_FAULT;
}
void source2_init(uint32_t now){
 memset((void *)&g_source2_debug,0,sizeof(g_source2_debug));ready=0;
#ifndef THERMA_PRODUCTION
 command_offset_ua=0;
#endif
#ifdef THERMA_PRODUCTION
 session_owned=false;
#endif
 g_source2_debug.last_link_ms=now;
 g_source2_debug.state=BENCH_SOURCE2_DAC_UNLOCKED?SOURCE2_OFF:SOURCE2_LOCKED;
 if(BENCH_SOURCE2_DAC_UNLOCKED){
  g_source2_debug.hal_status=source2_port_init();
  if(g_source2_debug.hal_status){g_source2_debug.state=SOURCE2_FAULT;g_source2_debug.last_error=SOURCE2_DAC_ERROR;}
  else ready=1;
 }
}
void source2_link_seen(uint32_t now){g_source2_debug.last_link_ms=now;}
#ifdef THERMA_PRODUCTION
bool source2_session_start(uint16_t milliamps){
 if(!BENCH_SOURCE2_DAC_UNLOCKED || !ready || session_owned ||
    g_source2_debug.state==SOURCE2_FAULT || !milliamps ||
    milliamps>BENCH_SOURCE2_MAX_MA)return false;
 session_owned=true;
 if(!apply(source2_code_for_ma(milliamps)))return false;
 g_source2_debug.requested_ma=milliamps;
 g_source2_debug.enabled=1;
 g_source2_debug.state=SOURCE2_ON;
 g_source2_debug.last_error=SOURCE2_OK;
 return true;
}

bool source2_session_ready(void){
 return session_owned && g_source2_debug.enabled &&
        g_source2_debug.state==SOURCE2_ON && !g_source2_debug.hal_status;
}

bool source2_session_stop(void){
 if(!session_owned)return true;
 const bool stopped=stop(SOURCE2_OK);
 if(stopped)session_owned=false;
 return stopped;
}
#endif

void source2_step(uint32_t now){
#ifdef THERMA_PRODUCTION
 if(session_owned)return;
#endif
 if(g_source2_debug.enabled && (uint32_t)(now-g_source2_debug.last_link_ms)>=BENCH_SOURCE2_LINK_TIMEOUT_MS){
  g_source2_debug.link_timeouts++;(void)stop(SOURCE2_TIMEOUT);
 }
}
uint8_t source2_write(uint16_t offset,uint16_t value,uint32_t now){
#ifdef THERMA_PRODUCTION
 (void)offset; (void)value; (void)now;
 return 4;
#else
 if(offset==HMI_REG_SOURCE2_REQUEST_MA){
  if(value>BENCH_SOURCE2_MAX_MA){g_source2_debug.last_error=SOURCE2_RANGE;return 3;}
  /* Idempotent retry must not disturb an already enabled setpoint. */
  if(value!=g_source2_debug.requested_ma){
   if(!stop(SOURCE2_OK))return 4;
   g_source2_debug.requested_ma=value;g_source2_debug.changes++;
  }
  return 0;
 }
 if(offset!=HMI_REG_SOURCE2_ENABLE)return 2;
 if(value>1U){g_source2_debug.last_error=SOURCE2_RANGE;return 3;}
 if(!value)return stop(SOURCE2_OK)?0:4;
 if(!BENCH_SOURCE2_DAC_UNLOCKED){g_source2_debug.last_error=SOURCE2_INTERLOCK;return 4;}
 if(!ready || g_source2_debug.state==SOURCE2_FAULT)return 4;
 if(!g_source2_debug.requested_ma){g_source2_debug.last_error=SOURCE2_ZERO_REQUEST;return 3;}
 if(!command_in_range((uint16_t)g_source2_debug.requested_ma)){g_source2_debug.last_error=SOURCE2_RANGE;return 3;}
 if(!apply(source2_code_for_ma((uint16_t)g_source2_debug.requested_ma)))return 4;
 g_source2_debug.enabled=1;g_source2_debug.state=SOURCE2_ON;g_source2_debug.last_error=SOURCE2_OK;
 source2_link_seen(now);return 0;
#endif
}
int source2_json(char *out,size_t capacity){
 if(!out || !capacity)return -1;
 int n=snprintf(out,capacity,"{\"pin\":\"PA4\",\"unlocked\":%u,\"reference_mv_nominal\":%u,\"max_mv_nominal\":%u,\"max_requested_ma\":%u,\"requested_ma\":%lu,\"enabled\":%lu,\"dac_code\":%lu,\"command_mv_nominal\":%lu,\"state\":%lu,\"last_error\":%lu,\"hal_status\":%lu,\"link_timeouts\":%lu,\"offset_ua\":%ld,\"max_offset_ua\":%d,\"current_telemetry\":false}",
 BENCH_SOURCE2_DAC_UNLOCKED,BENCH_SOURCE2_REFERENCE_MV,BENCH_SOURCE2_MAX_MV,BENCH_SOURCE2_MAX_MA,
 (unsigned long)g_source2_debug.requested_ma,(unsigned long)g_source2_debug.enabled,(unsigned long)g_source2_debug.dac_code,
 (unsigned long)g_source2_debug.command_mv,(unsigned long)g_source2_debug.state,(unsigned long)g_source2_debug.last_error,
 (unsigned long)g_source2_debug.hal_status,(unsigned long)g_source2_debug.link_timeouts,
 (long)source2_get_offset_ua(),BENCH_SOURCE2_MAX_OFFSET_UA);
 if(n<0 || (size_t)n>=capacity){out[0]=0;return -1;}return n;
}
