#ifndef PROCEDURE_H
#define PROCEDURE_H
#include <stddef.h>
#include <stdint.h>

#ifdef THERMA_PRODUCTION
int16_t procedure_temperature_offset(unsigned channel);
/* Zero means the case reading is below the cutoff. Fault 18 is the ceiling, 19 is invalid PV. */
uint16_t procedure_case_interlock(int16_t limit_tenths, uint32_t now);
uint8_t procedure_lot_db_load(const uint8_t *words,size_t count);
uint16_t procedure_report_id(void);
int procedure_report_catalog(char *out,size_t capacity);
int procedure_report_detail(char *out,size_t capacity);
#endif
void procedure_init(void);
void procedure_step(uint32_t now);
uint8_t procedure_write(uint16_t address,uint16_t value,uint32_t now);
void procedure_snapshot(uint16_t *registers);
int procedure_json(char *out,size_t capacity);
int procedure_csv(char *out,size_t capacity);
#endif
