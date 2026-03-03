#include "helper_functions.h"

// ================= HELPERS =================
float bytesToFloat(const uint8_t *b){
    float d;
    memcpy(&d, b, sizeof(d));
    return d;
}

double bytesToDouble(const uint8_t *b){
    double d;
    memcpy(&d, b, sizeof(d));
    return d;
}

uint16_t bytesToU16(const uint8_t *b) {
    return (b[0] << 8) | b[1];
}

int16_t bytestoI16(const uint8_t *b){
    return (int16_t)bytesToU16(b);
}

uint32_t bytestoU32(const uint8_t *b){
    return ((uint32_t)b[0] << 24) | (((uint32_t)b[1] << 16)) | ((uint32_t)b[2] << 8) | (uint32_t)b[3];
}

int32_t bytestoI32(const uint8_t *b){
    return (int32_t)bytestoU32(b);
}

void format_time_mmsshh(uint32_t elapsed_ms, char *buf, size_t len)
{
    uint32_t tenths = (elapsed_ms / 100) % 10;
    uint32_t seconds    = (elapsed_ms / 1000) % 60;
    uint32_t minutes    = elapsed_ms / 60000;
    if (minutes > 99) minutes = 99;

    snprintf(buf, len, "%02lu:%02lu.%1lu",
             minutes, seconds, tenths);
}