#ifndef MVP_SOURCES_H
#define MVP_SOURCES_H

#include <stdbool.h>
#include <stdint.h>

bool mvp_source1_mask(uint16_t milliamps, uint8_t *mask);
void mvp_sources_init(void);
void mvp_sources_stop(void);
bool mvp_sources_ready(void);
bool mvp_sources_begin(unsigned source, uint16_t milliamps, uint32_t now);
/* Call only while the selected source command and safety checks remain valid.
 * For source 2, dac_ready must represent a successfully programmed DAC. */
bool mvp_sources_step(uint32_t now, bool dac_ready);

#endif
