#pragma once

#include <optional>
#include <string_view>
#include <vector>

#include "ui/canvas.h"
#include "ui/view.h"

namespace ui {

struct HitArea {
    Rect area;
    Action action;
};

using HitAreas = std::vector<HitArea>;

// 绘制页面，返回可点击的区域。绘制和点击使用同一份坐标，不会错位。
// 不可用的按键也会登记，由 app 给出提示音。
HitAreas draw_screen(const View &view, Canvas &canvas);

// 在已绘制的页面底部叠加一行提示。底部 22 px 没有按钮，不会遮挡内容。
void draw_bottom_notice(Canvas &canvas, std::string_view text);

// 点在按钮之间的缝隙或屏幕边缘时，取附近最近的按钮。
std::optional<Action> hit_test(const HitAreas &areas, int x, int y);

// 关系链和称谓是否都能完整放进当前布局，供测试检查。
bool fits(const View &view);

}  // namespace ui
