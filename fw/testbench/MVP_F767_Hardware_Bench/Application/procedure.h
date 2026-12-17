#ifndef PROCEDURE_H
#define PROCEDURE_H
#include <stddef.h>
#include <stdint.h>

void procedure_init(void);
void procedure_step(uint32_t now);
uint8_t procedure_write(uint16_t address,uint16_t value,uint32_t now);
void procedure_snapshot(uint16_t *registers);
int procedure_json(char *out,size_t capacity);
int procedure_csv(char *out,size_t capacity);
#endif
