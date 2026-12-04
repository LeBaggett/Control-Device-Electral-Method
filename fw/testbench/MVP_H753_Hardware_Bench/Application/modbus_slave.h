#ifndef BENCH_MODBUS_SLAVE_H
#define BENCH_MODBUS_SLAVE_H
#include <stdint.h>
#include <stddef.h>
typedef enum { SLAVE_IGNORED=0,SLAVE_OK,SLAVE_EXCEPTION,SLAVE_CRC_ERROR,SLAVE_BAD_FRAME } slave_result_t;
/* Read-only snapshot helper; mb_slave_handle below adds whitelisted commands. */
size_t mb_slave_read(const uint8_t *request,size_t length,uint8_t address,
 const uint16_t *registers,size_t register_count,uint8_t *reply,size_t capacity,
 slave_result_t *result);
/* Whitelisted single-word commands. The callback returns a Modbus exception. */
typedef uint8_t (*mb_write_word_t)(uint16_t offset,uint16_t value,uint32_t now);
size_t mb_slave_handle(const uint8_t *request,size_t length,uint8_t address,
 const uint16_t *registers,size_t register_count,mb_write_word_t write_word,uint32_t now,
 uint8_t *reply,size_t capacity,slave_result_t *result);
#endif
