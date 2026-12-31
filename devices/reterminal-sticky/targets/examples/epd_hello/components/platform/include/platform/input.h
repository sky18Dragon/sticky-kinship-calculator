#pragma once

#include <cstdint>

#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "platform/screen_geometry.h"

namespace platform {

// OK 键短按在松开时产生 kKeyOk；按住 2 秒产生 kKeyOkLong，松开时不再产生 kKeyOk。
struct InputEvent {
    enum class Type : uint8_t { kTap, kKeyUp, kKeyOk, kKeyDown, kKeyOkLong };

    Type type;
    Point point;      // 仅 kTap 有效，竖屏坐标
    int64_t time_us;  // 产生时刻，esp_timer 时间
};

// 启动按键和触摸。按键或队列失败时返回错误；
// 触摸失败只记录日志，设备仍可用按键操作。
esp_err_t input_init();

// 等待下一个输入，超时返回 false。未及时取走的输入会排队。
bool input_wait(InputEvent &event, TickType_t timeout);

}  // namespace platform
