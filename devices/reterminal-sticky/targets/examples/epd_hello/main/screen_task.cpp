#include "screen_task.h"

#include <cstring>
#include <utility>

#include "esp_err.h"
#include "esp_heap_caps.h"

namespace {

constexpr TickType_t kStandbyIdleTime = pdMS_TO_TICKS(1000);
constexpr uint32_t kStackSize = 8192;
constexpr UBaseType_t kPriority = 1;
constexpr BaseType_t kCore = 1;  // 主任务在核心 0

template <typename Handle>
Handle check_created(Handle handle)
{
    ESP_ERROR_CHECK(handle != nullptr ? ESP_OK : ESP_ERR_NO_MEM);
    return handle;
}

}  // namespace

uint8_t *allocate_frame()
{
    return check_created(static_cast<uint8_t *>(
        heap_caps_malloc(platform::kFrameBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)));
}

ScreenTask::ScreenTask()
    : mutex_(check_created(xSemaphoreCreateMutex())), pending_frame_(allocate_frame()),
      frame_(allocate_frame()), shown_frame_(allocate_frame()),
      finished_(check_created(xSemaphoreCreateBinary()))
{
    const BaseType_t created = xTaskCreatePinnedToCore(
        [](void *self) { static_cast<ScreenTask *>(self)->run(); }, "screen", kStackSize, this,
        kPriority, &task_, kCore);
    ESP_ERROR_CHECK(created == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
}

void ScreenTask::submit(const uint8_t *frame, platform::RefreshMode mode)
{
    post(frame, mode, false);
}

void ScreenTask::show_last(const uint8_t *frame)
{
    post(frame, platform::RefreshMode::kFull, true);
    xSemaphoreTake(finished_, portMAX_DELAY);
}

void ScreenTask::post(const uint8_t *frame, platform::RefreshMode mode, bool last)
{
    xSemaphoreTake(mutex_, portMAX_DELAY);
    std::memcpy(pending_frame_, frame, platform::kFrameBytes);
    if (mode == platform::RefreshMode::kFull) {
        pending_mode_ = mode;
    }
    pending_last_ = last;
    xSemaphoreGive(mutex_);
    xTaskNotifyGive(task_);
}

void ScreenTask::run()
{
    while (true) {
        if (ulTaskNotifyTake(pdTRUE, kStandbyIdleTime) == 0) {
            ESP_ERROR_CHECK_WITHOUT_ABORT(platform::display_standby());
        } else {
            show_pending();
        }
    }
}

void ScreenTask::show_pending()
{
    xSemaphoreTake(mutex_, portMAX_DELAY);
    std::memcpy(frame_, pending_frame_, platform::kFrameBytes);
    const platform::RefreshMode mode =
        std::exchange(pending_mode_, platform::RefreshMode::kFast);
    const bool last = pending_last_;
    xSemaphoreGive(mutex_);

    if (mode == platform::RefreshMode::kFull || !shown_ ||
        std::memcmp(frame_, shown_frame_, platform::kFrameBytes) != 0) {
        shown_ = platform::display_show(frame_, mode) == ESP_OK;
        std::swap(frame_, shown_frame_);
    }
    if (last) {
        // 显示失败也要休眠，以免耗尽电量。
        ESP_ERROR_CHECK_WITHOUT_ABORT(platform::display_sleep());
        xSemaphoreGive(finished_);
        vTaskSuspend(nullptr);
    }
}
