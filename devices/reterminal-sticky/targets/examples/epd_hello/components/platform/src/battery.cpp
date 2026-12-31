#include "platform/battery.h"

#include <algorithm>
#include <cstdint>

#include "bsp_pins.h"
#include "driver/i2c_master.h"
#include "esp_check.h"
#include "esp_log.h"

namespace platform {
namespace {

constexpr char kTag[] = "battery";
constexpr int kTimeoutMs = 50;

i2c_master_dev_handle_t s_gauge = nullptr;

}  // namespace

esp_err_t battery_init()
{
    i2c_master_bus_config_t bus_config = {};
    bus_config.i2c_port = I2C_NUM_1;
    bus_config.sda_io_num = static_cast<gpio_num_t>(BSP_PIN_I2C1_SDA);
    bus_config.scl_io_num = static_cast<gpio_num_t>(BSP_PIN_I2C1_SCL);
    bus_config.clk_source = I2C_CLK_SRC_DEFAULT;
    bus_config.glitch_ignore_cnt = 7;
    bus_config.flags.enable_internal_pullup = 1;
    i2c_master_bus_handle_t bus = nullptr;
    ESP_RETURN_ON_ERROR(i2c_new_master_bus(&bus_config, &bus), kTag, "create sensor I2C bus");
    ESP_RETURN_ON_ERROR(i2c_master_probe(bus, BSP_I2C_ADDR_BQ27220, kTimeoutMs), kTag,
                        "BQ27220 not found");

    i2c_device_config_t device_config = {};
    device_config.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    device_config.device_address = BSP_I2C_ADDR_BQ27220;
    device_config.scl_speed_hz = BSP_I2C1_FREQ_HZ;
    return i2c_master_bus_add_device(bus, &device_config, &s_gauge);
}

std::optional<int> battery_percent()
{
    if (s_gauge == nullptr) {
        return std::nullopt;
    }
    const uint8_t command = BSP_BQ27220_STATE_OF_CHARGE;
    uint8_t raw[2] = {};
    const esp_err_t result = i2c_master_transmit_receive(s_gauge, &command, sizeof(command), raw,
                                                         sizeof(raw), kTimeoutMs);
    if (result != ESP_OK) {
        ESP_LOGW(kTag, "Read failed: %s", esp_err_to_name(result));
        return std::nullopt;
    }
    return std::clamp(raw[0] | raw[1] << 8, 0, 100);
}

}  // namespace platform
