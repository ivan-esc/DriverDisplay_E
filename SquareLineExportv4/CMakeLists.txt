SET(SOURCES ui_Screen1.c
    ui.c
    ui_comp_hook.c
    ui_helpers.c
    ui_events.c
    ui_img_uiv4_empty_png.c
    ui_img_clearnight_png.c
    fonts/ui_font_OpenSansBold20.c
    fonts/ui_font_OpenSansBold26.c
    fonts/ui_font_OpenSansBold32.c
    fonts/ui_font_OpenSansBold40.c
    fonts/ui_font_OpenSansBold60.c)

add_library(ui ${SOURCES})
