#include "app/calculator.h"

namespace app {
namespace {

using kinship::Chain;
using kinship::Direction;
using kinship::Gender;
using kinship::Relation;

ui::TextParts chain_parts(const Chain &chain)
{
    ui::TextParts parts = {"我"};
    for (int i = 0; i < chain.size(); ++i) {
        parts.push_back("的" + std::string(spoken_name(chain[i])));
    }
    return parts;
}

// 「堂哥/堂弟」拆成「堂哥 / 」和「堂弟」。
ui::TextParts title_parts(std::string_view titles)
{
    if (titles.empty()) {
        return {"关系有点远，", "没有找到称呼"};
    }
    ui::TextParts parts;
    for (size_t slash = titles.find('/'); slash != std::string_view::npos;
         slash = titles.find('/')) {
        parts.push_back(std::string(titles.substr(0, slash)) + " / ");
        titles.remove_prefix(slash + 1);
    }
    parts.emplace_back(titles);
    return parts;
}

}  // namespace

Sound Calculator::handle(const ui::Action &action)
{
    using Type = ui::Action::Type;
    bool accepted = true;
    switch (action.type) {
    case Type::kRelation:
        accepted = add_relation(static_cast<Relation>(action.value));
        break;
    case Type::kSetGender:
        accepted = set_gender(static_cast<Gender>(action.value));
        break;
    case Type::kClear:
        session_ = {};
        break;
    case Type::kBackspace:
        accepted = backspace();
        break;
    case Type::kMutual:
        accepted = toggle_direction();
        break;
    case Type::kEquals:
        accepted = finish();
        break;
    }
    return accepted ? Sound::kTap : Sound::kAlert;
}

ui::View Calculator::view() const
{
    const Chain &chain = session_.chain;
    const bool starts_new = chain.empty() || session_.finished;
    ui::View view;
    view.chain = chain_parts(chain);
    view.finished = session_.finished;
    view.self_male = self_ == Gender::kMale;
    view.can_add_relative = starts_new || chain.can_append(Relation::kFather, self_);
    view.can_add_husband = starts_new || chain.can_append(Relation::kHusband, self_);
    view.can_add_wife = starts_new || chain.can_append(Relation::kWife, self_);
    view.can_look_up = !chain.empty();
    if (!chain.empty()) {
        view.reversed = session_.direction == Direction::kReverse;
        view.direction = view.reversed ? "对方称呼我" : "我称呼对方";
        view.result = title_parts(table_.find(chain, self_, session_.direction));
    }
    return view;
}

bool Calculator::add_relation(Relation relation)
{
    if (session_.finished) {
        session_ = {};
    }
    if (session_.chain.empty()) {
        // 首键按「夫」说明我是女性，按「妻」说明我是男性。
        if (relation == Relation::kHusband) {
            self_ = Gender::kFemale;
        } else if (relation == Relation::kWife) {
            self_ = Gender::kMale;
        }
    }
    if (!session_.chain.can_append(relation, self_)) {
        return false;
    }
    session_.chain.append(relation);
    return true;
}

bool Calculator::set_gender(Gender gender)
{
    self_ = gender;
    if (!session_.chain.is_valid_for(gender)) {
        session_ = {};
    }
    return true;
}

// 已按「=」时先回到输入状态，不删除内容。
bool Calculator::backspace()
{
    if (session_.chain.empty()) {
        return false;
    }
    if (session_.finished) {
        session_.finished = false;
        return true;
    }
    session_.chain.pop();
    if (session_.chain.empty()) {
        session_ = {};
    }
    return true;
}

bool Calculator::toggle_direction()
{
    if (session_.chain.empty()) {
        return false;
    }
    session_.direction = session_.direction == Direction::kForward ? Direction::kReverse
                                                                   : Direction::kForward;
    return true;
}

bool Calculator::finish()
{
    if (session_.chain.empty()) {
        return false;
    }
    session_.finished = true;
    return true;
}

}  // namespace app
