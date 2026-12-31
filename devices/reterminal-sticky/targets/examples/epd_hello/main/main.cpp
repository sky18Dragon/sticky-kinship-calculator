// 连接计算器状态机与硬件：读取输入、保存设置、刷新屏幕。

#include <optional>
#include <utility>
#include <vector>

#include "app/calculator.h"
#include "codecraft_config.h"
#include "esp_attr.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "platform/battery.h"
#include "platform/board.h"
#include "platform/buzzer.h"
#include "platform/display.h"
#include "platform/input.h"
#include "platform/power.h"
#include "platform/storage.h"
#include "screen_task.h"
#include "ui/screen.h"

namespace {

constexpr char kTag[] = "kinship";
constexpr TickType_t kSleepIdleTime = pdMS_TO_TICKS(2 * 60 * 1000);

// 只在深睡期间保留；上电、复位和重新烧录后恢复为初值。
// constinit 保证不会在唤醒启动时被构造函数重置。
RTC_DATA_ATTR constinit app::Session s_sleep_session;
RTC_DATA_ATTR constinit bool s_has_sleep_session = false;

static_assert(ui::kCanvasWidth == platform::kScreenWidth);
static_assert(ui::kCanvasHeight == platform::kScreenHeight);
static_assert(ui::kCanvasBytes == platform::kFrameBytes);

// 设置只有一个字节：我的性别。没有保存过时默认为男。
kinship::Gender load_gender()
{
    const std::vector<uint8_t> data = platform::storage_load();
    const bool female = data.size() == 1 && data[0] == static_cast<uint8_t>(kinship::Gender::kFemale);
    return female ? kinship::Gender::kFemale : kinship::Gender::kMale;
}

class Controller {
public:
    Controller()
        : saved_gender_(load_gender()), calculator_(kinship::embedded_table(), saved_gender_),
          frame_(allocate_frame())
    {
        if (std::exchange(s_has_sleep_session, false)) {
            calculator_.restore(s_sleep_session);
            ESP_LOGI(kTag, "Restored %d relations", s_sleep_session.chain.size());
        }
        show(platform::RefreshMode::kFull);
    }

    [[noreturn]] void run()
    {
        while (true) {
            platform::InputEvent event;
            if (!platform::input_wait(event, kSleepIdleTime)) {
                ESP_LOGI(kTag, "Idle timeout");
                sleep();
            }
            handle_pending_input(event);
        }
    }

private:
    // 处理 event 和已积压的输入，然后只重绘一次。
    void handle_pending_input(platform::InputEvent event)
    {
        platform::RefreshMode mode = platform::RefreshMode::kFast;
        do {
            if (event.type == platform::InputEvent::Type::kKeyOk) {
                play(app::Sound::kTap, event);
                mode = platform::RefreshMode::kFull;
            } else {
                handle_event(event);
            }
        } while (platform::input_wait(event, 0));
        save();
        show(mode);
    }

    void handle_event(const platform::InputEvent &event)
    {
        using Type = platform::InputEvent::Type;
        std::optional<ui::Action> action;
        switch (event.type) {
        case Type::kTap:
            action = ui::hit_test(hits_, event.point.x, event.point.y);
            if (!action) {
                ESP_LOGI(kTag, "Tap (%d, %d) missed", event.point.x, event.point.y);
            }
            break;
        case Type::kKeyUp:
            action = {ui::Action::Type::kMutual};
            break;
        case Type::kKeyDown:
            action = {ui::Action::Type::kClear};
            break;
        case Type::kKeyOkLong:
            ESP_LOGI(kTag, "AI long press");
            sleep();
        case Type::kKeyOk:
            break;
        }
        if (action) {
            play(calculator_.handle(*action), event);
        }
    }

    static void play(app::Sound sound, const platform::InputEvent &event)
    {
        platform::buzzer_play(sound == app::Sound::kTap ? platform::Beep::kTap
                                                        : platform::Beep::kAlert);
        static constexpr const char *kNames[] = {"Tap", "Up", "AI", "Down"};
        ESP_LOGI(kTag, "%s (%d, %d): %s after %d ms", kNames[static_cast<int>(event.type)],
                 event.point.x, event.point.y, sound == app::Sound::kTap ? "beep" : "alert",
                 static_cast<int>((esp_timer_get_time() - event.time_us) / 1000));
    }

    [[noreturn]] void sleep()
    {
        save();
        s_sleep_session = calculator_.session();
        s_has_sleep_session = true;
        platform::buzzer_play(platform::Beep::kTap);

        // 画面会长时间保留，用全刷避免残影。
        ui::Canvas canvas(frame_);
        ui::draw_screen(current_view(), canvas);
        ui::draw_bottom_notice(canvas, app::kSleepNotice);
        screen_.show_last(frame_);
        platform::power_sleep();
    }

    void save()
    {
        const kinship::Gender gender = calculator_.self();
        if (gender == saved_gender_) {
            return;
        }
        const uint8_t data[] = {static_cast<uint8_t>(gender)};
        const esp_err_t result = platform::storage_save(data);
        if (result != ESP_OK) {
            ESP_LOGE(kTag, "Save failed: %s", esp_err_to_name(result));
            return;  // 下次操作后重试
        }
        saved_gender_ = gender;
    }

    ui::View current_view() const
    {
        ui::View view = calculator_.view();
        view.battery_percent = platform::battery_percent();
        return view;
    }

    void show(platform::RefreshMode mode)
    {
        ui::Canvas canvas(frame_);
        hits_ = ui::draw_screen(current_view(), canvas);
        screen_.submit(frame_, mode);
    }

    kinship::Gender saved_gender_;
    app::Calculator calculator_;
    ui::HitAreas hits_;
    ScreenTask screen_;
    uint8_t *frame_;
};

}  // namespace

extern "C" void app_main()
{
    ESP_ERROR_CHECK(platform::board_init());
    ESP_ERROR_CHECK(codecraft_config_start());
    ESP_ERROR_CHECK(platform::display_init());
    ESP_ERROR_CHECK(platform::input_init());
    // 以下功能失效时仍可计算，只记录错误。
    ESP_ERROR_CHECK_WITHOUT_ABORT(platform::storage_init());
    ESP_ERROR_CHECK_WITHOUT_ABORT(platform::buzzer_init());
    ESP_ERROR_CHECK_WITHOUT_ABORT(platform::battery_init());

    static Controller controller;
    controller.run();
}
