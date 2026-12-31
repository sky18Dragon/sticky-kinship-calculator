#pragma once

#include <cstdint>
#include <span>
#include <vector>

#include "esp_err.h"

namespace platform {

// 打开 NVS。失败时后续读取返回空、保存返回错误，应用仍可使用。
esp_err_t storage_init();

// 没有保存过数据或读取失败时返回空。
std::vector<uint8_t> storage_load();

// 返回 ESP_OK 时数据已写入 Flash。
esp_err_t storage_save(std::span<const uint8_t> data);

}  // namespace platform
