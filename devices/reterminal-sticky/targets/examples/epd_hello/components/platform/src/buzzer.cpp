#include "platform/buzzer.h"

#include "bsp_pins.h"
#include "driver/ledc.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

namespace platform {
namespace {

constexpr char kTag[] = "buzzer";
constexpr ledc_mode_t kSpeedMode = LEDC_LOW_SPEED_MODE;
constexpr ledc_timer_t kTimer = LEDC_TIMER_0;
constexpr ledc_channel_t kChannel = LEDC_CHANNEL_0;
constexpr uint32_t kDuty = 256;  // 10 位分辨率下的 25%，与官方固件相同
constexpr uint32_t kTaskStack = 2560;
constexpr UBaseType_t kTaskPriority = 6;

constexpr uint32_t kTapHz = 2400;
constexpr uint32_t kTapMs = 10;
constexpr uint32_t kAlertHz = 1800;
constexpr uint32_t kAlertMs = 18;
constexpr uint32_t kAlertGapMs = 20;

QueueHandle_t s_queue = nullptr;

void set_duty(uint32_t duty)
{
    ESP_ERROR_CHECK_WITHOUT_ABORT(ledc_set_duty(kSpeedMode, kChannel, duty));
    ESP_ERROR_CHECK_WITHOUT_ABORT(ledc_update_duty(kSpeedMode, kChannel));
}

void play_tone(uint32_t frequency_hz, uint32_t duration_ms)
{
    ESP_ERROR_CHECK_WITHOUT_ABORT(ledc_set_freq(kSpeedMode, kTimer, frequency_hz));
    set_duty(kDuty);
    vTaskDelay(pdMS_TO_TICKS(duration_ms));
    set_duty(0);
}

void buzzer_task(void *)
{
    while (true) {
        Beep beep;
        xQueueReceive(s_queue, &beep, portMAX_DELAY);
        if (beep == Beep::kTap) {
            play_tone(kTapHz, kTapMs);
        } else {
            play_tone(kAlertHz, kAlertMs);
            vTaskDelay(pdMS_TO_TICKS(kAlertGapMs));
            play_tone(kAlertHz, kAlertMs);
        }
    }
}

}  // namespace

esp_err_t buzzer_init()
{
    ledc_timer_config_t timer = {};
    timer.speed_mode = kSpeedMode;
    timer.timer_num = kTimer;
    timer.duty_resolution = LEDC_TIMER_10_BIT;
    timer.freq_hz = kTapHz;
    timer.clk_cfg = LEDC_AUTO_CLK;
    ESP_RETURN_ON_ERROR(ledc_timer_config(&timer), kTag, "configure timer");

    ledc_channel_config_t channel = {};
    channel.gpio_num = BSP_PIN_BUZZER;
    channel.speed_mode = kSpeedMode;
    channel.channel = kChannel;
    channel.timer_sel = kTimer;
    ESP_RETURN_ON_ERROR(ledc_channel_config(&channel), kTag, "configure channel");

    s_queue = xQueueCreate(1, sizeof(Beep));
    ESP_RETURN_ON_FALSE(s_queue != nullptr, ESP_ERR_NO_MEM, kTag, "create queue");
    ESP_RETURN_ON_FALSE(xTaskCreate(buzzer_task, "buzzer", kTaskStack, nullptr, kTaskPriority,
                                    nullptr) == pdPASS,
                        ESP_ERR_NO_MEM, kTag, "create task");
    return ESP_OK;
}

void buzzer_play(Beep beep)
{
    if (s_queue != nullptr) {
        xQueueOverwrite(s_queue, &beep);
    }
}

}  // namespace platform
