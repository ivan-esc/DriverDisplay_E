#pragma once

#include "driver/twai.h"  // Include the TWAI (CAN) driver library
#include "driver/gpio.h"
#include "esp_log.h"      // Include ESP logging library

#ifdef __cplusplus
extern "C" {
#endif

#define TAG "CAN_DRIVER"  // Define a tag for logging messages
void CAN_init(void);

void send_TWAI_sample_message(void);
void transmit_TWAI_msg(twai_message_t *tx_message);
void receive_TWAI_msg(twai_message_t *rx_message);
void handle_can_message(const twai_message_t *msg);

void can_rx_task(void *arg);

extern twai_message_t sample_msg;
extern twai_message_t rx_msg;
extern bool can_ready;

#define DISP_START_ATTEMPT 0x001
#define DISP_RESET_ALL 0x002
#define DISP_SET_LAP_INFO 0x003
#define DISP_SET_RPM_INFO 0x004
#define DISP_SEND_RPM 0x005
#define MAP_SET_TRACK 0x006
#define MAP_SET_VIEW 0x007
#define MAP_SET_COORDS 0x008
#define MAP_SET_HEADING 0x009
#define MAP_ADD_POI_1 0x010
#define MAP_ADD_POI_2 0x011
#define MAP_ADD_POI_3 0x012
#define MAP_REMOVE_POI 0x013
#define MAP_ADD_DEF_POI 0x014
#define DISP_MSG_TEMPLATE 0x015
#define DISP_MSG_CUSTOM 0x016
#define DISP_SET_BASE_POWER 0x017
#define DISP_SEND_POWER 0x018

#define CUSTOM_MSG_MAX_LEN 40
#define CUSTOM_CHUNK_SIZE 6
#define CUSTOM_MAX_FRAMES ((CUSTOM_MSG_MAX_LEN + CUSTOM_CHUNK_SIZE - 1) / CUSTOM_CHUNK_SIZE) // =7


#ifdef __cplusplus
}
#endif