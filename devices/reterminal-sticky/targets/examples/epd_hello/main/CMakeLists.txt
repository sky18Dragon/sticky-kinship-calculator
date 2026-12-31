idf_component_register(SRCS "main.cpp" "screen_task.cpp"
                       PRIV_REQUIRES app kinship platform ui codecraft_config esp_psram
                                     esp_timer freertos heap log)
