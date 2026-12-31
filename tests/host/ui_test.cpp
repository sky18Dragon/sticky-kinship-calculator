#include <vector>

#include "press.h"
#include "ui/screen.h"

namespace {

struct Screen {
    std::vector<uint8_t> pixels = std::vector<uint8_t>(ui::kCanvasBytes);
    ui::HitAreas hits;

    explicit Screen(const ui::View &view)
    {
        ui::Canvas canvas(pixels.data());
        hits = ui::draw_screen(view, canvas);
    }
};

app::Calculator make_calculator()
{
    return app::Calculator(kinship::embedded_table(), kinship::Gender::kMale);
}

void hit_areas_are_large_and_separate()
{
    const Screen screen(make_calculator().view());
    CHECK(screen.hits.size() == 16);  // 14 个按键和 2 个性别选项
    for (size_t i = 0; i < screen.hits.size(); ++i) {
        const ui::Rect &a = screen.hits[i].area;
        CHECK(a.x >= 0 && a.y >= 0 && a.right() <= ui::kCanvasWidth &&
              a.bottom() <= ui::kCanvasHeight);
        CHECK(a.width >= 80 && a.height >= 36);
        for (size_t j = i + 1; j < screen.hits.size(); ++j) {
            const ui::Rect &b = screen.hits[j].area;
            CHECK(a.right() <= b.x || b.right() <= a.x || a.bottom() <= b.y || b.bottom() <= a.y);
        }
    }
}

// 坐标取自小米截图中的排布：4 列 4 行，最后一行为互查和等号。
void keypad_matches_xiaomi_layout()
{
    const Screen screen(make_calculator().view());
    constexpr int kColumns[] = {72, 183, 295, 406};
    constexpr int kRows[] = {490, 574, 657, 741};
    constexpr std::string_view kKeys[4][4] = {
        {"夫", "妻", "C", "<"},
        {"父", "母", "子", "女"},
        {"兄", "弟", "姐", "妹"},
        {"~", "~", "~", "="},
    };
    for (int row = 0; row < 4; ++row) {
        for (int column = 0; column < 4; ++column) {
            current_case() = kKeys[row][column];
            CHECK(ui::hit_test(screen.hits, kColumns[column], kRows[row]) ==
                  action_for(kKeys[row][column]));
        }
    }
    current_case().clear();
}

void taps_near_a_key_select_it_and_far_taps_do_not()
{
    const Screen screen(make_calculator().view());
    CHECK(ui::hit_test(screen.hits, 15, 574) == action_for("父"));
    CHECK(!ui::hit_test(screen.hits, 240, 250));
}

// 关系链的每个片段宽度相同，因此只需检查各种长度。
void every_chain_length_fits()
{
    app::Calculator calculator = make_calculator();
    for (int length = 0; length <= kinship::kMaxDepth; ++length) {
        ui::View view = calculator.view();
        CHECK(ui::fits(view));
        view.finished = true;
        CHECK(ui::fits(view));
        press(calculator, "母");
    }
}

void every_title_fits()
{
    const kinship::Table table = kinship::embedded_table();
    ui::View view;
    view.chain = {"我"};
    for (int id = 1; id < table.title_count(); ++id) {
        current_case() = table.title(id);
        view.result.clear();
        std::string_view rest = table.title(id);
        while (!rest.empty()) {
            const size_t length = std::min(rest.find('/'), rest.size());
            view.result.push_back(std::string(rest.substr(0, length)) + " / ");
            rest.remove_prefix(std::min(length + 1, rest.size()));
        }
        for (const bool finished : {false, true}) {
            view.finished = finished;
            CHECK(ui::fits(view));
        }
    }
    current_case().clear();
}

}  // namespace

int main()
{
    hit_areas_are_large_and_separate();
    keypad_matches_xiaomi_layout();
    taps_near_a_key_select_it_and_far_taps_do_not();
    every_chain_length_fits();
    every_title_fits();
}
