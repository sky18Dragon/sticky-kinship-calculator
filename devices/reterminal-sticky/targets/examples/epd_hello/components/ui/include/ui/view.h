#pragma once

// 页面要显示的内容，以及点击后产生的操作。
// 页面只负责排版，文案和按键是否可用由 app 决定。

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace ui {

struct Action {
    enum class Type : uint8_t {
        kRelation,   // value：kinship::Relation
        kSetGender,  // value：kinship::Gender
        kClear,
        kBackspace,
        kMutual,  // 互查
        kEquals,
    };

    Type type;
    int value = 0;

    bool operator==(const Action &) const = default;
};

// 一段文字按不可拆分的片段给出，折行只发生在片段之间。
using TextParts = std::vector<std::string>;

struct View {
    TextParts chain;
    TextParts result;       // 没有输入时为空
    bool finished = false;  // 已按「=」，放大显示结果

    std::string direction;  // 没有输入时为空
    bool reversed = false;

    bool self_male = true;
    std::optional<int> battery_percent;

    bool can_add_relative = true;
    bool can_add_husband = true;
    bool can_add_wife = true;
    bool can_look_up = false;  // 互查
};

}  // namespace ui
