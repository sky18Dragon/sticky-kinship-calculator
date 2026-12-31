#pragma once

#include "esp_err.h"

namespace platform {

// 锁定供电并设置各外设的初始电平。必须是 app_main 的第一个调用，
// 否则电源锁存释放后设备会断电。
esp_err_t board_init();

}  // namespace platform
