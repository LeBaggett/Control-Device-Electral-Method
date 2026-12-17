#ifndef BENCH_SOURCE2_PORT_H
#define BENCH_SOURCE2_PORT_H
#include <stdint.h>
/* Zero success; HAL status otherwise. Only this port touches the DAC. */
uint32_t source2_port_init(void);
uint32_t source2_port_write(uint16_t code);
#endif
