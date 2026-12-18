#ifndef HISTORY_BRIDGE_H
#define HISTORY_BRIDGE_H

#include <stddef.h>
#include <stdint.h>

enum { HISTORY_IDLE, HISTORY_PENDING, HISTORY_READY, HISTORY_MISSING,
       HISTORY_FAILED, HISTORY_BUSY };
enum { HISTORY_LIST=1, HISTORY_DETAIL=2 };
void history_snapshot(uint16_t *registers,uint32_t now);
uint8_t history_submit(const uint8_t *words,size_t count,uint32_t now);
unsigned history_request(unsigned kind,uint32_t id,uint32_t now,
                         const uint8_t **data,size_t *length);

#endif
