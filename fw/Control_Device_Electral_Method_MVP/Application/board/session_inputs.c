#include "session_inputs.h"
#include "adc_service.h"
#include "n1040.h"
#include "session_config.h"

volatile mvp_session_inputs_t g_mvp_session_inputs;

void mvp_session_inputs_step(uint32_t now_ms)
{
    mvp_session_inputs_t inputs = {0};
    inputs.timestamp_ms = now_ms;
    inputs.vf_block = g_adc_debug.blocks;
    inputs.vf_mv = g_adc_debug.millivolts;
    inputs.vf_valid = g_adc_debug.valid && inputs.vf_block != 0U &&
                      now_ms - g_adc_debug.last_block_ms <= MVP_VF_MAX_AGE_MS;

    for (unsigned channel = 0; channel < 3U; channel++) {
        for (unsigned i = 0; i < g_n1040_debug.count && i < N1040_MAX_NODES; i++) {
            const n1040_node_t node = g_n1040_debug.node[i];
            if (node.address != MVP_NOVUS_FIRST_ADDRESS - channel)
                continue;
            inputs.temperature_tenths[channel] = node.pv_tenths;
            if (node.online && node.valid && node.pv_seen && node.status_seen &&
                !node.unit_fahrenheit && now_ms - node.last_pv_ms <= MVP_PV_MAX_AGE_MS &&
                now_ms - node.last_status_ms <= MVP_STATUS_MAX_AGE_MS)
                inputs.valid_temperature_mask |= (uint8_t)(1U << channel);
            break;
        }
    }
    g_mvp_session_inputs = inputs;
}
