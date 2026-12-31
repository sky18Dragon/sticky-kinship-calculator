// 把典型页面写成 PBM 图片，供人工查看：ui_render <输出目录>
#include <fstream>
#include <vector>

#include "press.h"
#include "ui/screen.h"

int main(int argc, char **argv)
{
    CHECK(argc == 2);
    static constexpr struct {
        const char *name;
        std::string_view keys;
    } kPages[] = {
        {"1_empty", ""},           {"2_one_step", "父"},      {"3_editing", "父兄子"},
        {"4_mutual", "父兄子~"},   {"5_finished", "父兄子="}, {"6_longest_chain", "母母父兄女"},
        {"7_not_found", "弟妻父弟"},
    };
    std::vector<uint8_t> pixels(ui::kCanvasBytes);
    ui::Canvas canvas(pixels.data());
    const auto write = [&](const std::string &name) {
        std::ofstream file(std::string(argv[1]) + "/" + name + ".pbm", std::ios::binary);
        file << "P4\n" << ui::kCanvasWidth << " " << ui::kCanvasHeight << "\n";
        for (const uint8_t byte : pixels) {
            file.put(static_cast<char>(~byte));  // PBM 中 1 为黑
        }
        CHECK(file.good());
    };
    for (const auto &page : kPages) {
        app::Calculator calculator(kinship::embedded_table(), kinship::Gender::kMale);
        press(calculator, page.keys);
        ui::View view = calculator.view();
        view.battery_percent = 85;
        ui::draw_screen(view, canvas);
        write(page.name);
    }
    ui::draw_bottom_notice(canvas, app::kSleepNotice);
    write("8_sleep");
}
