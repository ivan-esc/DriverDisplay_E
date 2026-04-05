#include "init_helper_ELYOS.h"
#include "touch.h"

/* ---------- Backlight pin ---------- */
#define TFT_BL 2

/* ---------- LVGL buffers ---------- */
//static lv_color_t elyos_disp_buf[ELYOS_WIDTH * ELYOS_HEIGHT / 15];
static lv_color_t *elyos_disp_buf = nullptr; // puntero, se asigna en init

lv_disp_draw_buf_t elyos_draw_buf;
lv_disp_drv_t elyos_disp_drv;

uint32_t elyos_screen_width;
uint32_t elyos_screen_height;

/* Global display object (defined ONCE) */
LGFX lcd;

#if defined(DISPLAY_7INCH)
LGFX::LGFX()
{
    {
        auto cfg = _bus.config();
        cfg.panel = &_panel;

        cfg.pin_d0  = GPIO_NUM_15;
        cfg.pin_d1  = GPIO_NUM_7;
        cfg.pin_d2  = GPIO_NUM_6;
        cfg.pin_d3  = GPIO_NUM_5;
        cfg.pin_d4  = GPIO_NUM_4;

        cfg.pin_d5  = GPIO_NUM_9;
        cfg.pin_d6  = GPIO_NUM_46;
        cfg.pin_d7  = GPIO_NUM_3;
        cfg.pin_d8  = GPIO_NUM_8;
        cfg.pin_d9  = GPIO_NUM_16;
        cfg.pin_d10 = GPIO_NUM_1;

        cfg.pin_d11 = GPIO_NUM_14;
        cfg.pin_d12 = GPIO_NUM_21;
        cfg.pin_d13 = GPIO_NUM_47;
        cfg.pin_d14 = GPIO_NUM_48;
        cfg.pin_d15 = GPIO_NUM_45;

        cfg.pin_henable = GPIO_NUM_41;
        cfg.pin_vsync   = GPIO_NUM_40;
        cfg.pin_hsync   = GPIO_NUM_39;
        cfg.pin_pclk    = GPIO_NUM_0;

        cfg.freq_write = 15000000;

        cfg.hsync_polarity    = 0;
        cfg.hsync_front_porch = 40;
        cfg.hsync_pulse_width = 48;
        cfg.hsync_back_porch  = 40;

        cfg.vsync_polarity    = 0;
        cfg.vsync_front_porch = 1;
        cfg.vsync_pulse_width = 31;
        cfg.vsync_back_porch  = 13;

        cfg.pclk_active_neg = 1;

        _bus.config(cfg);
    }

    {
        auto cfg = _panel.config();
        cfg.panel_width   = ELYOS_WIDTH;
        cfg.panel_height  = ELYOS_HEIGHT;
        cfg.memory_width  = ELYOS_WIDTH;
        cfg.memory_height = ELYOS_HEIGHT;
        _panel.config(cfg);
    }

    _panel.setBus(&_bus);
    setPanel(&_panel);
}
#endif

#if defined(DISPLAY_5INCH)
LGFX::LGFX()
{
    {
      auto cfg = _bus.config();
      cfg.panel = &_panel;

      cfg.pin_d0  = GPIO_NUM_8; // B0
      cfg.pin_d1  = GPIO_NUM_3;  // B1
      cfg.pin_d2  = GPIO_NUM_46;  // B2
      cfg.pin_d3  = GPIO_NUM_9;  // B3
      cfg.pin_d4  = GPIO_NUM_1;  // B4

      cfg.pin_d5  = GPIO_NUM_5;  // G0
      cfg.pin_d6  = GPIO_NUM_6; // G1
      cfg.pin_d7  = GPIO_NUM_7;  // G2
      cfg.pin_d8  = GPIO_NUM_15;  // G3
      cfg.pin_d9  = GPIO_NUM_16; // G4
      cfg.pin_d10 = GPIO_NUM_4;  // G5

      cfg.pin_d11 = GPIO_NUM_45; // R0
      cfg.pin_d12 = GPIO_NUM_48; // R1
      cfg.pin_d13 = GPIO_NUM_47; // R2
      cfg.pin_d14 = GPIO_NUM_21; // R3
      cfg.pin_d15 = GPIO_NUM_14; // R4

      cfg.pin_henable = GPIO_NUM_40;
      cfg.pin_vsync   = GPIO_NUM_41;
      cfg.pin_hsync   = GPIO_NUM_39;
      cfg.pin_pclk    = GPIO_NUM_0;
      cfg.freq_write  = 15000000;

      cfg.hsync_polarity    = 0;
      cfg.hsync_front_porch = 8;
      cfg.hsync_pulse_width = 4;
      cfg.hsync_back_porch  = 43;

      cfg.vsync_polarity    = 0;
      cfg.vsync_front_porch = 8;
      cfg.vsync_pulse_width = 4;
      cfg.vsync_back_porch  = 12;

      cfg.pclk_active_neg   = 1;
      cfg.de_idle_high      = 0;
      cfg.pclk_idle_high    = 0;

      _bus.config(cfg);
    }


    {
        auto cfg = _panel.config();
        cfg.panel_width   = ELYOS_WIDTH;
        cfg.panel_height  = ELYOS_HEIGHT;
        cfg.memory_width  = ELYOS_WIDTH;
        cfg.memory_height = ELYOS_HEIGHT;
        _panel.config(cfg);
    }

    _panel.setBus(&_bus);
    setPanel(&_panel);
}
#endif

/* ---------- LVGL Flush Callback ---------- */
// static void elyos_disp_flush(lv_disp_drv_t *disp,
//                             const lv_area_t *area,
//                             lv_color_t *color_p)
// {
//     uint32_t w = area->x2 - area->x1 + 1;
//     uint32_t h = area->y2 - area->y1 + 1;

//     lcd.pushImageDMA(area->x1, area->y1, w, h,
//                      (lgfx::rgb565_t *)&color_p->full);
//     lcd.waitDMA();  
//     lv_disp_flush_ready(disp);
// }

// static void elyos_disp_flush(lv_disp_drv_t *disp,
//                               const lv_area_t *area,
//                               lv_color_t *color_p)
// {
//     // Para Panel RGB, pushImageDMA escribe directamente al framebuffer
//     // que el hardware está escaneando. Con partial buffer y regiones pequeñas
//     // (como el mapa 340×200 o un label) la ventana de tearing es mínima.
//     // No usar waitDisplay() — es la función incorrecta para RGB.

//     uint32_t w = area->x2 - area->x1 + 1;
//     uint32_t h = area->y2 - area->y1 + 1;

//     lcd.pushImageDMA(area->x1, area->y1, w, h,
//                      (lgfx::rgb565_t *)&color_p->full);
//     lcd.waitDMA();

//     lv_disp_flush_ready(disp);
// }

static void elyos_disp_flush(lv_disp_drv_t *disp,
                             const lv_area_t *area,
                             lv_color_t *color_p)
{
    uint32_t w = area->x2 - area->x1 + 1;
    uint32_t h = area->y2 - area->y1 + 1;

    if (!lcd.dmaBusy()) {
        lcd.pushImageDMA(area->x1, area->y1, w, h,
                         (lgfx::rgb565_t *)&color_p->full);
    }

    lv_disp_flush_ready(disp);
}



/* ---------- Touch Callback (external driver) ---------- */
static void elyos_touch_read(lv_indev_drv_t *indev,
                             lv_indev_data_t *data)
{
    if (touch_has_signal() && touch_touched())
    {
        data->state = LV_INDEV_STATE_PR;
        data->point.x = touch_last_x;
        data->point.y = touch_last_y;
    }
    else
    {
        data->state = LV_INDEV_STATE_REL;
    }
}

/* ---------- Init Functions ---------- */

void elyos_display_init(void)
{
    lcd.begin();
    lcd.fillScreen(TFT_BLACK);

    elyos_screen_width  = lcd.width();
    elyos_screen_height = lcd.height();
}

// void elyos_lvgl_init(void)
// {
//     lv_init();

//     lv_disp_draw_buf_init(&elyos_draw_buf,
//                           elyos_disp_buf,
//                           NULL,
//                           ELYOS_WIDTH * ELYOS_HEIGHT / 15);

//     lv_disp_drv_init(&elyos_disp_drv);
//     elyos_disp_drv.hor_res  = elyos_screen_width;
//     elyos_disp_drv.ver_res  = elyos_screen_height;
//     elyos_disp_drv.flush_cb = elyos_disp_flush;
//     elyos_disp_drv.draw_buf = &elyos_draw_buf;

//     lv_disp_drv_register(&elyos_disp_drv);
// }

// init_helper_ELYOS.cpp
void elyos_lvgl_init(void)
{
    lv_init();

    // LVGL draw buffer: must be in internal RAM (not PSRAM)
    // 1/4 screen is a good balance between RAM usage and flush frequency
    static lv_color_t lvgl_draw_buf[ELYOS_WIDTH * ELYOS_HEIGHT / 4];

    lv_disp_draw_buf_init(&elyos_draw_buf,
                          lvgl_draw_buf, NULL,
                          ELYOS_WIDTH * ELYOS_HEIGHT / 4);

    lv_disp_drv_init(&elyos_disp_drv);
    elyos_disp_drv.hor_res      = elyos_screen_width;
    elyos_disp_drv.ver_res      = elyos_screen_height;
    elyos_disp_drv.flush_cb     = elyos_disp_flush;
    elyos_disp_drv.draw_buf     = &elyos_draw_buf;
    elyos_disp_drv.full_refresh = 0;
    lv_disp_drv_register(&elyos_disp_drv);
}


void elyos_touch_init(void)
{
    touch_init();

    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = elyos_touch_read;
    lv_indev_drv_register(&indev_drv);
}

void elyos_backlight_init(uint8_t brightness)
{
    ledcSetup(1, 300, 8);
    ledcAttachPin(TFT_BL, 1);
    ledcWrite(1, brightness);
}