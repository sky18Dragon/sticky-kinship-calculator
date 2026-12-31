#pragma once

#include "esp_err.h"

namespace platform {

struct OutputPin {
    int pin;
    int level;
};

// 把引脚配置为输出并设为指定电平，同时解除休眠期间的保持。
esp_err_t drive_output(int pin, int level);

}  // namespace platform
