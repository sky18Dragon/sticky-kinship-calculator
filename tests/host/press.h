#pragma once

// 用按键文字驱动计算器，例如 press(calculator, "父兄子=")。
// 夫妻父母子女兄弟姐妹为关系键，C 清空，< 退格，~ 互查，= 等于。

#include <string>
#include <string_view>

#include "app/calculator.h"
#include "check.h"

inline ui::Action action_for(std::string_view key)
{
    using enum kinship::Relation;
    using Type = ui::Action::Type;
    static constexpr struct {
        std::string_view key;
        ui::Action action;
    } kKeys[] = {
        {"父", {Type::kRelation, static_cast<int>(kFather)}},
        {"母", {Type::kRelation, static_cast<int>(kMother)}},
        {"子", {Type::kRelation, static_cast<int>(kSon)}},
        {"女", {Type::kRelation, static_cast<int>(kDaughter)}},
        {"兄", {Type::kRelation, static_cast<int>(kElderBrother)}},
        {"弟", {Type::kRelation, static_cast<int>(kYoungerBrother)}},
        {"姐", {Type::kRelation, static_cast<int>(kElderSister)}},
        {"妹", {Type::kRelation, static_cast<int>(kYoungerSister)}},
        {"夫", {Type::kRelation, static_cast<int>(kHusband)}},
        {"妻", {Type::kRelation, static_cast<int>(kWife)}},
        {"C", {Type::kClear}},
        {"<", {Type::kBackspace}},
        {"~", {Type::kMutual}},
        {"=", {Type::kEquals}},
    };
    for (const auto &item : kKeys) {
        if (item.key == key) {
            return item.action;
        }
    }
    CHECK(!"未知按键");
    return {};
}

// 返回最后一个按键的声音。
inline app::Sound press(app::Calculator &calculator, std::string_view keys)
{
    app::Sound sound = app::Sound::kTap;
    while (!keys.empty()) {
        const size_t length = static_cast<uint8_t>(keys.front()) < 0x80 ? 1 : 3;
        sound = calculator.handle(action_for(keys.substr(0, length)));
        keys.remove_prefix(length);
    }
    return sound;
}

inline std::string join(const ui::TextParts &parts)
{
    std::string text;
    for (const std::string &part : parts) {
        text += part;
    }
    return text;
}
