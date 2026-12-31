#include "gpio_output.h"

#include "driver/gpio.h"
#include "esp_check.h"

namespace platform {

esp_err_t drive_output(int pin, int level)
{
    constexpr char kTag[] = "gpio_output";
    const gpio_num_t gpio = static_cast<gpio_num_t>(pin);

    // 先写电平再使能输出，最后解除保持，避免供电锁存出现低脉冲。
    ESP_RETURN_ON_ERROR(gpio_set_level(gpio, level), kTag, "set GPIO%d", pin);
    gpio_config_t config = {};
    config.pin_bit_mask = 1ULL << pin;
    config.mode = GPIO_MODE_OUTPUT;
    ESP_RETURN_ON_ERROR(gpio_config(&config), kTag, "configure GPIO%d", pin);
    return gpio_hold_dis(gpio);
}

}  // namespace platform
