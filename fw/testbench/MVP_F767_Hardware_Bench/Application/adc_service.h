#ifndef BENCH_ADC_SERVICE_H
#define BENCH_ADC_SERVICE_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
typedef struct {
 uint32_t phase,init_status,error,valid,blocks,skipped_blocks,last_block_ms;
 uint32_t mean_raw,min_raw,max_raw,last_raw,millivolts;
 float input_voltage;
} adc_debug_t;
extern volatile adc_debug_t g_adc_debug;
void adc_init(void);
void adc_step(uint32_t now);
int adc_current_json(char *out,size_t capacity);
int adc_json(char *out,size_t capacity);
#ifdef THERMA_BENCH_IO
bool adc_current_read_mv(uint16_t *mv);
bool adc_current_read_ua(uint32_t *ua);
#endif
#ifdef THERMA_PRODUCTION
/* The commutation callback must only write GPIO. It runs with IRQs masked. */
typedef void (*adc_tsp_commutate_fn)(void);
typedef enum {ADC_TSP_IDLE, ADC_TSP_BUSY, ADC_TSP_READY, ADC_TSP_FAILED} adc_tsp_state_t;
bool adc_tsp_start(adc_tsp_commutate_fn commutate);
adc_tsp_state_t adc_tsp_status(void);
bool adc_tsp_raw(unsigned index, uint16_t *vf, uint16_t *current);
bool adc_tsp_resume(void);
bool adc_tsp_abort(void);
bool adc_current_read_ua(uint32_t *ua);
#endif
#endif
