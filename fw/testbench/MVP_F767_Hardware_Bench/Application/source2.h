#ifndef BENCH_SOURCE2_H
#define BENCH_SOURCE2_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
enum {SOURCE2_LOCKED=0,SOURCE2_OFF=1,SOURCE2_ON=2,SOURCE2_FAULT=3};
enum {SOURCE2_OK=0,SOURCE2_RANGE=1,SOURCE2_INTERLOCK=2,SOURCE2_DAC_ERROR=3,SOURCE2_TIMEOUT=4,SOURCE2_ZERO_REQUEST=5};
typedef struct {
 uint32_t requested_ma,enabled,dac_code,command_mv,state,last_error;
 uint32_t hal_status,link_timeouts,last_link_ms,changes;
} source2_debug_t;
extern volatile source2_debug_t g_source2_debug;
void source2_init(uint32_t now);
void source2_step(uint32_t now);
void source2_link_seen(uint32_t now);
/* Modbus exception code: zero success; 2 address; 3 value; 4 blocked/fault. */
uint8_t source2_write(uint16_t offset,uint16_t value,uint32_t now);
uint16_t source2_code_for_ma(uint16_t milliamps);
/* Bench-only, signed command correction in microamperes; never enables output. */
bool source2_set_offset_ua(int32_t offset);
int32_t source2_get_offset_ua(void);
int source2_json(char *out,size_t capacity);
#ifdef THERMA_PRODUCTION
bool source2_session_start(uint16_t milliamps);
bool source2_session_ready(void);
bool source2_session_stop(void);
#endif
#endif
