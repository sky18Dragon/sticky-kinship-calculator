#pragma once

// 称呼计算器的状态机：处理操作，给出要显示的内容。不依赖硬件。

#include <cstdint>
#include <string_view>

#include "kinship/chain.h"
#include "kinship/table.h"
#include "ui/view.h"

namespace app {

inline constexpr std::string_view kSleepNotice = "已休眠 · 按 AI 键唤醒";

enum class Sound : uint8_t {
    kTap,
    kAlert,  // 操作无效
};

// 休眠前后需要保留的输入。只含普通数据，可以直接放进深睡保留内存。
struct Session {
    kinship::Chain chain;
    kinship::Direction direction = kinship::Direction::kForward;
    bool finished = false;  // 已按「=」，下一个关系键会重新开始
};

class Calculator {
public:
    Calculator(kinship::Table table, kinship::Gender self) : table_(table), self_(self) {}

    Sound handle(const ui::Action &action);

    // 不含电量。
    ui::View view() const;

    kinship::Gender self() const { return self_; }

    const Session &session() const { return session_; }
    void restore(const Session &session) { session_ = session; }

private:
    bool add_relation(kinship::Relation relation);
    bool set_gender(kinship::Gender gender);
    bool backspace();
    bool toggle_direction();
    bool finish();

    kinship::Table table_;
    kinship::Gender self_;
    Session session_;
};

}  // namespace app
