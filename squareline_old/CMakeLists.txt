SET(SOURCES ui_Screen1.c
    ui.c
    ui_comp_hook.c
    ui_helpers.c
    ui_events.c
    ui_img_116448960.c
    fonts/ui_font_OpenSansBold_20.c
    fonts/ui_font_OpenSansBold_26.c
    fonts/ui_font_OpenSansBold_32.c
    fonts/ui_font_OpenSansBold_52.c
    fonts/ui_font_OpenSansBold_72.c)

add_library(ui ${SOURCES})
