#pragma once

// 在单独的任务中刷新屏幕。刷新需要 0.7 秒以上，放在主任务会推迟按键的蜂鸣。

#include <cstdint>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "platform/display.h"

class ScreenTask {
public:
    ScreenTask();

    // 复制 frame 后立即返回。刷新期间多次提交时，只显示最后一帧。
    void submit(const uint8_t *frame, platform::RefreshMode mode);

    // 全刷显示 frame，然后让面板休眠，完成后返回。之后不能再提交。
    void show_last(const uint8_t *frame);

private:
    void post(const uint8_t *frame, platform::RefreshMode mode, bool last);
    [[noreturn]] void run();
    void show_pending();

    SemaphoreHandle_t mutex_;  // 保护 pending_*
    uint8_t *pending_frame_;
    platform::RefreshMode pending_mode_ = platform::RefreshMode::kFull;
    bool pending_last_ = false;

    // 以下只由屏幕任务访问。
    uint8_t *frame_;
    uint8_t *shown_frame_;
    bool shown_ = false;  // shown_frame_ 与屏幕内容一致

    SemaphoreHandle_t finished_;
    TaskHandle_t task_ = nullptr;
};

// 在 PSRAM 中分配一帧，失败时终止程序。
uint8_t *allocate_frame();
