#pragma once

#include <cstdint>

#include "esp_err.h"
#include "platform/screen_geometry.h"

namespace platform {

enum class RefreshMode : uint8_t {
    kFast,  // 黑白快刷，会逐渐积累残影
    kFull,  // 黑白全刷，清除残影
};

// 初始化 SPI2 并自动识别 SSD1677 或 SSD2677。
esp_err_t display_init();

// 显示一帧（kFrameBytes 字节，格式见 screen_geometry.h），刷新完成后返回。
// 首帧、上次刷新失败或连续快刷达到上限时，快刷会自动改为全刷。
// 只能由同一个任务调用。
esp_err_t display_show(const uint8_t *frame, RefreshMode mode);

// 空闲时关闭面板高压。没有待处理的刷新时直接返回。
esp_err_t display_standby();

// 让面板进入深度休眠，画面保留。之后须重新启动才能再次显示。
esp_err_t display_sleep();

}  // namespace platform
