SET(SOURCES ui_Screen1.c
    ui.c
    ui_comp_hook.c
    ui_helpers.c
    ui_events.c
    ui_img_ui_v3_empty_png.c
    fonts/ui_font_OpenSansBold_20.c
    fonts/ui_font_OpenSansBold_26.c
    fonts/ui_font_OpenSansBold_32.c
    fonts/ui_font_OpenSansBold60.c)

add_library(ui ${SOURCES})
