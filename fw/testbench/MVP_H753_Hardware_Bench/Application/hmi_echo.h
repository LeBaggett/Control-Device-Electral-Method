#ifndef BENCH_HMI_ECHO_H
#define BENCH_HMI_ECHO_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
/* FC06 replies duplicate requests byte-for-byte. Only suppress our own last
 * frame inside its bounded turnaround window; later master retries are valid. */
static inline int hmi_is_local_echo(const uint8_t *frame,size_t length,
 const uint8_t *sent,size_t sent_length,uint32_t elapsed_ms,uint32_t window_ms){
 return frame && sent && length && length==sent_length && elapsed_ms<=window_ms && memcmp(frame,sent,length)==0;
}
#endif
