#include "platform/power.h"

#include "bsp_pins.h"
#include "driver/gpio.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "gpio_output.h"

namespace platform {
namespace {

constexpr char kTag[] = "power";
constexpr gpio_num_t kWakePin = static_cast<gpio_num_t>(BSP_PIN_KEY_AI);
constexpr TickType_t kReleasePollInterval = pdMS_TO_TICKS(20);
constexpr TickType_t kReleaseDebounceTime = pdMS_TO_TICKS(60);

// 深睡期间须保持的电平。未列出的数字引脚会被 IDF 置为高阻。
// 供电锁存必须为高，否则整机断电。面板已进入自身的休眠模式，按官方固件保持供电。
constexpr OutputPin kSleepOutputs[] = {
    {BSP_PIN_PWR_HOLD, 1},
    {BSP_PIN_PWR_LOCK, 1},
    {BSP_PIN_CHARGER_EN, 0},  // 休眠时仍可充电
    {BSP_PIN_EPD_EN, 1},
    {BSP_PIN_TOUCH_PWR, 0},
    {BSP_PIN_TOUCH_RST, 0},
    {BSP_PIN_PDM_EN, 0},
    {BSP_PIN_SD_PWR, 0},
    {BSP_PIN_BUZZER, 0},
};

// 按键未松开时进入深睡会立即被唤醒。
void wait_for_wake_key_release()
{
    while (gpio_get_level(kWakePin) == 0) {
        vTaskDelay(kReleasePollInterval);
    }
    vTaskDelay(kReleaseDebounceTime);
}

}  // namespace

void power_sleep()
{
    wait_for_wake_key_release();
    ESP_LOGI(kTag, "Entering deep sleep");

    for (const OutputPin &output : kSleepOutputs) {
        ESP_ERROR_CHECK(drive_output(output.pin, output.level));
        ESP_ERROR_CHECK(gpio_hold_en(static_cast<gpio_num_t>(output.pin)));
    }

    // 保持唤醒键的内部上拉。
    gpio_config_t wake_config = {};
    wake_config.pin_bit_mask = 1ULL << kWakePin;
    wake_config.mode = GPIO_MODE_INPUT;
    wake_config.pull_up_en = GPIO_PULLUP_ENABLE;
    ESP_ERROR_CHECK(gpio_config(&wake_config));
    ESP_ERROR_CHECK(gpio_hold_en(kWakePin));
    ESP_ERROR_CHECK(esp_sleep_enable_ext1_wakeup_io(1ULL << kWakePin, ESP_EXT1_WAKEUP_ANY_LOW));

    gpio_deep_sleep_hold_en();
    esp_deep_sleep_start();
}

}  // namespace platform
