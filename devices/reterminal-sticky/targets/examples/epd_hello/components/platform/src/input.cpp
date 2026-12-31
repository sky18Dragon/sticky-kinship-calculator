#include "platform/input.h"

#include "bsp_button.h"
#include "bsp_pins.h"
#include "driver/i2c_master.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "gpio_output.h"
#include "gt911.h"

namespace platform {
namespace {

constexpr char kTag[] = "input";
constexpr UBaseType_t kQueueLength = 32;
constexpr TickType_t kTouchPowerOnDelay = pdMS_TO_TICKS(250);  // 官方固件取值
constexpr TickType_t kTouchPollInterval = pdMS_TO_TICKS(20);
constexpr uint32_t kTouchTaskStack = 4096;
constexpr UBaseType_t kTouchTaskPriority = 5;

constexpr int64_t kLongPressUs = 2'000'000;
// 开机或唤醒时 OK 键可能还按着，启动后这段时间内的按下不算操作。
constexpr int64_t kStartupKeyGuardUs = 200'000;

QueueHandle_t s_queue = nullptr;
esp_timer_handle_t s_long_press_timer = nullptr;
int64_t s_buttons_started_us = 0;
GT911 s_touch;

void post(InputEvent::Type type, Point point = {})
{
    const InputEvent event{type, point, esp_timer_get_time()};
    if (xQueueSend(s_queue, &event, 0) != pdTRUE) {
        ESP_LOGW(kTag, "Input queue full, event dropped");
    }
}

void on_long_press(void *)
{
    post(InputEvent::Type::kKeyOkLong);
}

void on_ok_button(bool pressed)
{
    if (!pressed) {
        // 定时器仍在运行才是短按；已触发长按或忽略了按下时，停止会失败。
        if (esp_timer_stop(s_long_press_timer) == ESP_OK) {
            post(InputEvent::Type::kKeyOk);
        }
    } else if (esp_timer_get_time() - s_buttons_started_us >= kStartupKeyGuardUs) {
        ESP_ERROR_CHECK_WITHOUT_ABORT(esp_timer_start_once(s_long_press_timer, kLongPressUs));
    }
}

void on_button(bsp_button_id_t id, bool pressed, void *)
{
    if (id == BSP_BUTTON_AI) {
        on_ok_button(pressed);
        return;
    }
    if (!pressed) {
        return;
    }
    switch (id) {
    case BSP_BUTTON_UP:
        post(InputEvent::Type::kKeyUp);
        break;
    case BSP_BUTTON_DOWN:
        post(InputEvent::Type::kKeyDown);
        break;
    default:
        break;
    }
}

// 手指按下时立即产生一次点击，抬起前不再重复。
void touch_task(void *)
{
    bool touching = false;
    while (true) {
        GTPoint point = {};
        const int8_t count = s_touch.read_points(&point, 1);
        if (count > 0) {
            if (!touching) {
                post(InputEvent::Type::kTap, touch_to_screen(point.x, point.y));
            }
            touching = true;
        } else if (count != GT911::kNoUpdate) {
            // 0 表示抬起，负值表示读取失败；kNoUpdate 只是没有新数据，不算抬起。
            touching = false;
        }
        vTaskDelay(kTouchPollInterval);
    }
}

esp_err_t touch_init()
{
    ESP_RETURN_ON_ERROR(drive_output(BSP_PIN_TOUCH_PWR, 1), kTag, "enable touch power");
    vTaskDelay(kTouchPowerOnDelay);

    i2c_master_bus_config_t config = {};
    config.i2c_port = I2C_NUM_0;
    config.sda_io_num = static_cast<gpio_num_t>(BSP_PIN_I2C0_SDA);
    config.scl_io_num = static_cast<gpio_num_t>(BSP_PIN_I2C0_SCL);
    config.clk_source = I2C_CLK_SRC_DEFAULT;
    config.glitch_ignore_cnt = 7;
    config.flags.enable_internal_pullup = 1;
    i2c_master_bus_handle_t bus = nullptr;
    ESP_RETURN_ON_ERROR(i2c_new_master_bus(&config, &bus), kTag, "create touch I2C bus");

    ESP_RETURN_ON_FALSE(
        s_touch.begin(BSP_PIN_TOUCH_INT, BSP_PIN_TOUCH_RST, kScreenWidth, kScreenHeight, bus),
        ESP_ERR_NOT_FOUND, kTag, "GT911 not found");
    ESP_RETURN_ON_FALSE(xTaskCreate(touch_task, "touch", kTouchTaskStack, nullptr,
                                    kTouchTaskPriority, nullptr) == pdPASS,
                        ESP_ERR_NO_MEM, kTag, "create touch task");
    ESP_LOGI(kTag, "GT911 ready at 0x%02X", s_touch.address());
    return ESP_OK;
}

}  // namespace

esp_err_t input_init()
{
    s_queue = xQueueCreate(kQueueLength, sizeof(InputEvent));
    ESP_RETURN_ON_FALSE(s_queue != nullptr, ESP_ERR_NO_MEM, kTag, "create input queue");

    esp_timer_create_args_t timer = {};
    timer.callback = on_long_press;
    timer.name = "long_press";
    ESP_RETURN_ON_ERROR(esp_timer_create(&timer, &s_long_press_timer), kTag,
                        "create long press timer");
    s_buttons_started_us = esp_timer_get_time();
    ESP_RETURN_ON_ERROR(bsp_button_init(on_button, nullptr), kTag, "start buttons");

    const esp_err_t touch_result = touch_init();
    if (touch_result != ESP_OK) {
        ESP_LOGE(kTag, "Touch unavailable: %s", esp_err_to_name(touch_result));
    }
    return ESP_OK;
}

bool input_wait(InputEvent &event, TickType_t timeout)
{
    return xQueueReceive(s_queue, &event, timeout) == pdTRUE;
}

}  // namespace platform
