#pragma once

#include <cstdint>

#include "esp_err.h"

namespace platform {

enum class Beep : uint8_t {
    kTap,    // 一声短音
    kAlert,  // 两声
};

esp_err_t buzzer_init();

// 立即返回，由后台任务播放。初始化失败时不发声。
void buzzer_play(Beep beep);

}  // namespace platform
