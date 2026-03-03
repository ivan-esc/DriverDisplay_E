#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

float bytesToFloat(const uint8_t *b);
double bytesToDouble(const uint8_t *b);

uint16_t bytesToU16(const uint8_t *b);
int16_t bytestoI16(const uint8_t *b);

uint32_t bytestoU32(const uint8_t *b);
int32_t bytestoI32(const uint8_t *b);

void format_time_mmsshh(uint32_t elapsed_ms, char *buf, size_t len);

#ifdef __cplusplus
}
#endif