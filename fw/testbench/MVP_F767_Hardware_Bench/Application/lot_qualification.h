#ifndef LOT_QUALIFICATION_H
#define LOT_QUALIFICATION_H
#ifdef THERMA_PRODUCTION
#include "bench_config.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t lot, partnumber, target;
    unsigned count;
    uint16_t dut[MVP_K_REQUIRED_DUTS];
    double k[MVP_K_REQUIRED_DUTS];
} lot_qualification_t;

unsigned lot_plan_points(uint16_t target);
uint16_t lot_plan_temperature(uint16_t target,unsigned point);
bool lot_matches(const lot_qualification_t *q,uint16_t lot,uint16_t pn,uint16_t target);
bool lot_accept(lot_qualification_t *q,uint16_t lot,uint16_t pn,uint16_t target,
                uint16_t dut,double k);
bool lot_quality(const lot_qualification_t *q,double *mean,double *cv_percent);
#endif
#endif
