#include "CAN_TWAI.h"
#include "ui_squareline/ui.h"
#include "helper_functions.h"
#include "assets_control.h"
#include "map_canvas.h"

bool can_ready = false;
twai_message_t sample_msg;
twai_message_t rx_msg = {};

//#define DISP_START_ATTEMPT 0x001
void start_attempt_CAN(const twai_message_t *msg){
    switch (msg->data[0]){
        case 0x00:
            allow_widget_updates = false;
            break;
        case 0x01:
            allow_widget_updates = true;
            break;
    }
}

// 0x003
void lap_handler_CAN(const twai_message_t *msg){
    uint8_t laps_rx = msg->data[0];
    telemetry_data.laps = laps_rx;
}

//0x004 - 0x005
void velocity_rpms_CAN(const twai_message_t *msg){
    switch(msg->identifier){
        case DISP_SET_RPM_INFO:
            break;
        case DISP_SEND_RPM:
                int32_t rpms_rx = bytestoI32(&msg->data[0]);
                float vel_rx = bytesToFloat(&msg->data[4]);
                telemetry_data.rpms = rpms_rx;
                telemetry_data.velocity = vel_rx;
            break;
    }
}

//0x006 - 0x009
void map_view_CAN(const twai_message_t *msg){
    switch(msg->identifier){
        case MAP_SET_TRACK:{
            if((msg->data[0]) == 0x01) set_active_track(&TRACK_FORTALEZA);
            else if((msg->data[0]) == 0x02) set_active_track(&TRACK_SPEEDWAY);
            break;
        }
        case MAP_SET_VIEW:{
            ///////// ZOOM (0 - 255)
            uint8_t z_rx = msg->data[0];
            if (z_rx < 0) z_rx = 0; if (z_rx > 255) z_rx = 255;
            set_zoom(z_rx);
            //////// PERSPECTIVE (0 - 55)
            uint8_t p_rx = msg->data[1];
            //set_perspective_angle((int)p_rx);
            /////// ARROW SIZE ()
            uint8_t a_px_rx = msg->data[2];
            set_arrow_pixels((int)a_px_rx);
            break;
        }
        case MAP_SET_COORDS:{
            int lat_1e7 = bytestoI32(&msg->data[0]);
            int lon_1e7 = bytestoI32(&msg->data[4]);
            telemetry_data.latitude = ((double)lat_1e7 / 1e7);
            telemetry_data.longitude = ((double)lon_1e7 / 1e7);
            set_coords_from_latlon(telemetry_data.latitude,telemetry_data.longitude);
            break;
        }
        case MAP_SET_HEADING:{
            int h_rx = bytestoI32(&msg->data[0]);
            break;
        }
    }
}

//0x010 - 0x014
void map_poi_CAN(const twai_message_t *msg){
    //pending
}

//0x015 - 0x016
void msg_label_rx_CAN(const twai_message_t *msg){
    //pending
}

void handle_can_message(const twai_message_t *msg)
{
    switch (msg->identifier) {

        case DISP_START_ATTEMPT:
            start_attempt_CAN(msg); //0x001
            break;
        case DISP_RESET_ALL:
            break;
        case DISP_SET_LAP_INFO: //0x003
            lap_handler_CAN(msg);
            break;
        case DISP_SET_RPM_INFO:  //0x004
        case DISP_SEND_RPM:      //0x005
            velocity_rpms_CAN(msg);
            break;
        case MAP_SET_TRACK:      //0x006
        case MAP_SET_VIEW:       //0x007
        case MAP_SET_COORDS:     //0x008
        case MAP_SET_HEADING:    //0x009
            map_view_CAN(msg);
            break;
        case MAP_ADD_POI_1:      //0x010
        case MAP_ADD_POI_2:      //0x011
        case MAP_ADD_POI_3:      //0x012
        case MAP_REMOVE_POI:     //0x013
        case MAP_ADD_DEF_POI:    //0x014
            map_poi_CAN(msg);
            break;
        case DISP_MSG_TEMPLATE:  //0x015
        case DISP_MSG_CUSTOM:    //0x016
            msg_label_rx_CAN(msg);
            break;
        case 0x100:{ //debug stick
            char buf[40];
            snprintf(buf, sizeof(buf), "CAN ID: 0x%X, primer dato [0] = %02X", msg->identifier,msg->data[0]);
            lv_label_set_text(ui_msgLabel, buf);
            lv_obj_set_style_text_color(ui_msgLabel, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
            break;
        }
        default:{
            char buf[20];
            snprintf(buf, sizeof(buf), "Unknown CAN ID: 0x%X", msg->identifier);
            lv_label_set_text(ui_msgLabel, buf);
            break;
        }
    }
}


void CAN_init(void){
    twai_general_config_t g_config = TWAI_GENERAL_CONFIG_DEFAULT(GPIO_NUM_43, GPIO_NUM_44, TWAI_MODE_NORMAL);
    twai_timing_config_t t_config = TWAI_TIMING_CONFIG_500KBITS();
    twai_filter_config_t f_config = TWAI_FILTER_CONFIG_ACCEPT_ALL();

    if (twai_driver_install(&g_config, &t_config, &f_config) != ESP_OK) {
        return;
    }

    if (twai_start() != ESP_OK) {
        return;
    }

    can_ready = true;
}

void send_TWAI_sample_message(void){
    sample_msg.identifier = 0x100;     
    sample_msg.data_length_code = 8;   
    for (int i = 0; i < 8; i++) {      
        sample_msg.data[i] = i;  
    }
    transmit_TWAI_msg(&sample_msg);

}

void transmit_TWAI_msg(twai_message_t *tx_message){
    // Transmit the message
    if (twai_transmit(tx_message, 0) == ESP_OK) {
        lv_label_set_text(ui_msgLabel, "Message transmitted");
        lv_obj_set_style_text_color(ui_msgLabel, MSG_COLOR_IDLE, LV_PART_MAIN | LV_STATE_DEFAULT);
    } else {
        lv_label_set_text(ui_msgLabel, "Message failed to be sent");
        lv_obj_set_style_text_color(ui_msgLabel, MSG_COLOR_IDLE, LV_PART_MAIN | LV_STATE_DEFAULT);
    }
}

void receive_TWAI_msg(twai_message_t *rx_message){
    if (twai_receive(rx_message, 0) == ESP_OK) {
        handle_can_message(rx_message);
    }
}


void can_rx_task(void *arg)
{
    twai_message_t msg;
    for (;;)
    {
        if (twai_receive(&msg, portMAX_DELAY) == ESP_OK)
        {handle_can_message(&msg);}
    }
}