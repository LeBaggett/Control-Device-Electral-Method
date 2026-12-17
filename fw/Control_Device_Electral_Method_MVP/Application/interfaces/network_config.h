#ifndef THERMA_NETWORK_CONFIG_H
#define THERMA_NETWORK_CONFIG_H

#include <stdbool.h>
#include <stdint.h>

/* Holding register offsets. DOPSoft uses W40001 + offset. */
enum {
    NET_FORM_FIRST=105, NET_APPLY_SEQUENCE=117, NET_APPLY_STATUS=118,
    NET_ACTIVE_FIRST=119, NET_REGISTER_LAST=130
};

typedef enum {
    NET_IDLE, NET_PENDING, NET_APPLIED, NET_INVALID, NET_BUSY, NET_APPLY_FAILED
} net_config_status_t;

typedef struct {
    uint8_t ip[4];
    uint8_t mask[4];
    uint8_t gateway[4];
} net_ipv4_t;

typedef struct {
    net_ipv4_t pending, active;
    uint16_t form[12];
    uint16_t sequence;
    net_config_status_t status;
    bool waiting_reply;
} network_config_t;

/* Called in the superloop after the Modbus response has left the wire.
 * The callback returns false if it cannot install the complete configuration. */
typedef bool (*network_apply_fn)(const net_ipv4_t *config, void *context);

void network_config_init(network_config_t *service);
uint8_t network_config_write(network_config_t *service, uint16_t offset,
                             uint16_t value, bool equipment_idle);
bool network_config_read(const network_config_t *service, uint16_t offset, uint16_t *value);
void network_config_after_reply(network_config_t *service, bool equipment_idle,
                                network_apply_fn apply, void *context);
#endif
