idf_component_register(SRCS "app_main.c" "lv_port_disp.c" "lv_port_indev.c" "compass_ui.c" "voice_ui.c"
                    INCLUDE_DIRS "." 
                    REQUIRES lvgl__lvgl esp_driver_gpio esp_driver_spi esp_lcd esp_lcd_st77916 qmi8658c audio)

target_include_directories(${COMPONENT_LIB} PRIVATE
    "${PROJECT_DIR}/managed_components/lvgl__lvgl"
    "${PROJECT_DIR}/managed_components/lvgl__lvgl/src")