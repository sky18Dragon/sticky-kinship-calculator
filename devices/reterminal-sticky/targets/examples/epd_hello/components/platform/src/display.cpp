#include "platform/display.h"

#include "bsp_pins.h"
#include "driver/spi_master.h"
#include "epaper_panel.h"
#include "esp_check.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "gpio_output.h"

namespace platform {
namespace {

constexpr char kTag[] = "display";

// 以下参数取自官方固件 OSHW-reTerminal-Sticky 7b47ebe，
// examples/esp-idf/dashboard/main/devices/sticky_display.cpp。
constexpr int kSpiClockHz = 10 * 1000 * 1000;
constexpr TickType_t kPowerOnDelay = pdMS_TO_TICKS(100);
constexpr uint32_t kBusyTimeoutMs = 30000;
constexpr uint16_t kResetLowMs = 20;
constexpr uint16_t kResetHighMs = 10;

// 全刷约 1.7 秒，会打断输入，因此只在残影积累较多时自动进行。
constexpr unsigned kMaxConsecutiveFastRefreshes = 60;

seeed_epaper_panel_handle_t s_panel = nullptr;
uint8_t *s_panel_frame = nullptr;
unsigned s_fast_refresh_count = 0;
bool s_full_refresh_required = true;
bool s_standby_pending = false;
bool s_in_standby = false;

esp_err_t power_on_panel()
{
    ESP_RETURN_ON_ERROR(drive_output(BSP_PIN_EPD_EN, 1), kTag, "enable panel power");
    vTaskDelay(kPowerOnDelay);
    return ESP_OK;
}

esp_err_t add_spi_device(spi_device_handle_t &device)
{
    spi_bus_config_t bus = {};
    bus.mosi_io_num = BSP_PIN_EPD_MOSI;
    bus.miso_io_num = BSP_PIN_EPD_MISO;
    bus.sclk_io_num = BSP_PIN_EPD_SCLK;
    // 未使用的数据脚必须为 -1。默认值 0 会占用 GPIO0，即传感器 I2C 的 SCL。
    bus.quadwp_io_num = -1;
    bus.quadhd_io_num = -1;
    bus.data4_io_num = -1;
    bus.data5_io_num = -1;
    bus.data6_io_num = -1;
    bus.data7_io_num = -1;
    bus.max_transfer_sz = kFrameBytes;
    ESP_RETURN_ON_ERROR(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO), kTag,
                        "initialize SPI2");

    spi_device_interface_config_t config = {};
    config.clock_speed_hz = kSpiClockHz;
    config.spics_io_num = BSP_PIN_EPD_CS;
    // 识别控制器型号时需要通过 MOSI 线回读，因此用三线半双工。
    config.flags = SPI_DEVICE_HALFDUPLEX | SPI_DEVICE_3WIRE;
    config.queue_size = 4;
    return spi_bus_add_device(SPI2_HOST, &config, &device);
}

esp_err_t create_panel(spi_device_handle_t device)
{
    seeed_epaper_panel_config_t config = {};
    config.spi_handle = device;
    config.pin_dc = static_cast<gpio_num_t>(BSP_PIN_EPD_DC);
    config.pin_cs = static_cast<gpio_num_t>(BSP_PIN_EPD_CS);
    config.pin_rst = static_cast<gpio_num_t>(BSP_PIN_EPD_RST);
    config.pin_busy = static_cast<gpio_num_t>(BSP_PIN_EPD_BUSY);
    config.pin_enable = GPIO_NUM_NC;
    // 识别阶段的初值；驱动确认型号后会改用该型号的 BUSY 极性和复位时序。
    config.busy_timeout_ms = kBusyTimeoutMs;
    config.reset_low_ms = kResetLowMs;
    config.reset_high_ms = kResetHighMs;
    config.busy_level = 0;
    config.busy_level_valid = true;
    config.enable_level = 1;
    config.enable_level_valid = true;
    config.mirror_x = true;
    ESP_RETURN_ON_ERROR(seeed_epaper_new_panel(SEEED_EPAPER_PANEL_SSD1677, &config, &s_panel),
                        kTag, "create panel");

    seeed_epaper_panel_model_t model;
    ESP_RETURN_ON_ERROR(seeed_epaper_panel_get_model(s_panel, &model), kTag, "read panel model");
    ESP_LOGI(kTag, "Panel controller: %s",
             model == SEEED_EPAPER_PANEL_SSD2677 ? "SSD2677" : "SSD1677");
    return ESP_OK;
}

bool use_fast_refresh(RefreshMode mode)
{
    return !s_full_refresh_required && mode == RefreshMode::kFast &&
           s_fast_refresh_count < kMaxConsecutiveFastRefreshes;
}

// 待机后必须先主动恢复。否则驱动会改用刷新后自动断电的波形：每次快刷慢约 140 毫秒，
// 而且下次待机时面板已经断电，不再响应，要等约 8 秒才超时。
esp_err_t leave_standby()
{
    if (!s_in_standby) {
        return ESP_OK;
    }
    s_in_standby = false;
    return seeed_epaper_panel_resume(s_panel);
}

}  // namespace

esp_err_t display_init()
{
    s_panel_frame =
        static_cast<uint8_t *>(heap_caps_malloc(kFrameBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    ESP_RETURN_ON_FALSE(s_panel_frame != nullptr, ESP_ERR_NO_MEM, kTag, "allocate panel frame");

    ESP_RETURN_ON_ERROR(power_on_panel(), kTag, "power on panel");
    spi_device_handle_t device = nullptr;
    ESP_RETURN_ON_ERROR(add_spi_device(device), kTag, "add panel to SPI2");
    return create_panel(device);
}

esp_err_t display_show(const uint8_t *frame, RefreshMode mode)
{
    ESP_RETURN_ON_FALSE(s_panel != nullptr, ESP_ERR_INVALID_STATE, kTag, "display not ready");

    if (leave_standby() != ESP_OK) {
        ESP_LOGW(kTag, "Resume failed, using full refresh");
        s_full_refresh_required = true;
    }
    const bool fast = use_fast_refresh(mode);
    const int64_t start_us = esp_timer_get_time();
    frame_to_panel(frame, s_panel_frame);
    const int64_t converted_us = esp_timer_get_time();

    const esp_err_t result = seeed_epaper_panel_refresh_area(
        s_panel, nullptr, s_panel_frame, kPanelStride, SEEED_EPAPER_PIXEL_FORMAT_MONO1_MSB,
        fast ? SEEED_EPAPER_REFRESH_PARTIAL : SEEED_EPAPER_REFRESH_FULL);

    s_full_refresh_required = result != ESP_OK;
    ESP_RETURN_ON_ERROR(result, kTag, "refresh failed, next refresh will be full");

    s_fast_refresh_count = fast ? s_fast_refresh_count + 1 : 0;
    s_standby_pending = true;
    ESP_LOGI(kTag, "%s refresh: convert %d ms, total %d ms", fast ? "Fast" : "Full",
             static_cast<int>((converted_us - start_us) / 1000),
             static_cast<int>((esp_timer_get_time() - start_us) / 1000));
    return ESP_OK;
}

esp_err_t display_standby()
{
    if (!s_standby_pending) {
        return ESP_OK;
    }
    s_standby_pending = false;
    const esp_err_t result = seeed_epaper_panel_standby(s_panel);
    s_in_standby = result == ESP_OK;
    s_full_refresh_required = s_full_refresh_required || result != ESP_OK;
    return result;
}

esp_err_t display_sleep()
{
    return seeed_epaper_panel_sleep(s_panel);
}

}  // namespace platform
