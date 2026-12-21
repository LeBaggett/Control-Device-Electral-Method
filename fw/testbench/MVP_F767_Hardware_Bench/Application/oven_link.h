#ifndef OVEN_LINK_H
#define OVEN_LINK_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { OVEN_IDLE, OVEN_WAIT, OVEN_STABLE, OVEN_CONFIRMING, OVEN_CONFIRMED, OVEN_ERROR };
bool oven_request(uint16_t target);
bool oven_confirm(void);
void oven_cancel(void);
unsigned oven_status(int16_t *temperature);
size_t oven_frame(uint8_t *out);
void oven_reply(const uint8_t *frame,size_t length);
void oven_transport_error(void);
#ifdef THERMA_BENCH_IO
bool oven_bench_read(int16_t *temperature,uint16_t *state,uint16_t *target);
#endif
#endif
