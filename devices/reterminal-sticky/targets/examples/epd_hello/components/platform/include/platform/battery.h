#pragma once

#include <optional>

#include "esp_err.h"

namespace platform {

esp_err_t battery_init();

// 剩余电量，0–100。未初始化或读取失败时返回空。
std::optional<int> battery_percent();

}  // namespace platform
