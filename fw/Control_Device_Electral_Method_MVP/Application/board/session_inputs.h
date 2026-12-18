#ifndef MVP_SESSION_INPUTS_H
#define MVP_SESSION_INPUTS_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t timestamp_ms;
    uint32_t vf_mv;
    uint32_t vf_block;
    int32_t temperature_tenths[3];
    uint8_t valid_temperature_mask;
    bool vf_valid;
} mvp_session_inputs_t;

extern volatile mvp_session_inputs_t g_mvp_session_inputs;
void mvp_session_inputs_step(uint32_t now_ms);

#endif
