#include "platform/board.h"

#include "bsp_pins.h"
#include "driver/gpio.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "gpio_output.h"

namespace platform {
namespace {

constexpr char kTag[] = "board";
constexpr TickType_t kRailSettleTime = pdMS_TO_TICKS(100);

// 顺序有意义：供电锁存在最前。
// 麦克风和 SD 卡不使用，保持断电；SD 的 CS 拉高，避免干扰共用的 SPI2。
constexpr OutputPin kBootOutputs[] = {
    {BSP_PIN_PWR_HOLD, 1},
    {BSP_PIN_PWR_LOCK, 1},
    {BSP_PIN_CHARGER_EN, 0},
    {BSP_PIN_SD_CS, 1},
    {BSP_PIN_SD_PWR, 0},
    {BSP_PIN_PDM_EN, 0},
};

// 深睡期间被保持、之后由第三方驱动直接配置的引脚。
// 其余被保持的引脚在 drive_output() 中解除。
constexpr int kHeldPins[] = {BSP_PIN_TOUCH_RST, BSP_PIN_BUZZER, BSP_PIN_KEY_AI};

}  // namespace

esp_err_t board_init()
{
    for (const OutputPin &output : kBootOutputs) {
        ESP_RETURN_ON_ERROR(drive_output(output.pin, output.level), kTag, "drive GPIO%d",
                            output.pin);
    }
    // 供电锁存已重新输出高电平，此时才能解除深睡的全局保持。
    gpio_deep_sleep_hold_dis();
    for (const int pin : kHeldPins) {
        ESP_RETURN_ON_ERROR(gpio_hold_dis(static_cast<gpio_num_t>(pin)), kTag, "release GPIO%d",
                            pin);
    }
    vTaskDelay(kRailSettleTime);

    // 屏幕驱动通过 GPIO 中断等待 BUSY。
    return gpio_install_isr_service(0);
}

}  // namespace platform
