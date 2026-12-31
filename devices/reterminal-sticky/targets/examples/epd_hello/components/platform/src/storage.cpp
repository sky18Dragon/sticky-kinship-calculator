#include "platform/storage.h"

#include "esp_check.h"
#include "esp_log.h"
#include "nvs.h"
#include "nvs_flash.h"

namespace platform {
namespace {

constexpr char kTag[] = "storage";
constexpr char kNamespace[] = "kinship";
constexpr char kKey[] = "settings";

nvs_handle_t s_handle = 0;

}  // namespace

esp_err_t storage_init()
{
    // 出错时不擦除分区，避免丢失已有数据。
    ESP_RETURN_ON_ERROR(nvs_flash_init(), kTag, "initialize NVS");
    return nvs_open(kNamespace, NVS_READWRITE, &s_handle);
}

std::vector<uint8_t> storage_load()
{
    size_t size = 0;
    esp_err_t result = nvs_get_blob(s_handle, kKey, nullptr, &size);
    std::vector<uint8_t> data(result == ESP_OK ? size : 0);
    if (result == ESP_OK) {
        result = nvs_get_blob(s_handle, kKey, data.data(), &size);
    }
    if (result != ESP_OK) {
        if (result != ESP_ERR_NVS_NOT_FOUND) {
            ESP_LOGE(kTag, "Load failed: %s", esp_err_to_name(result));
        }
        return {};
    }
    return data;
}

esp_err_t storage_save(std::span<const uint8_t> data)
{
    ESP_RETURN_ON_ERROR(nvs_set_blob(s_handle, kKey, data.data(), data.size()), kTag,
                        "write settings");
    return nvs_commit(s_handle);
}

}  // namespace platform
