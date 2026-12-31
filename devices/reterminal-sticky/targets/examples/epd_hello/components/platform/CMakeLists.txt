idf_component_register(
    SRCS "src/battery.cpp" "src/board.cpp" "src/buzzer.cpp" "src/display.cpp" "src/gpio_output.cpp" "src/input.cpp" "src/power.cpp" "src/storage.cpp"
    INCLUDE_DIRS "include"
    REQUIRES freertos
    PRIV_REQUIRES bsp seeed_epaper gt911
                  esp_driver_gpio esp_driver_i2c esp_driver_ledc esp_driver_spi
                  esp_psram esp_timer heap log nvs_flash
)
