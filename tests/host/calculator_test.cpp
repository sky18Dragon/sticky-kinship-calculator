#include "press.h"

using app::Calculator;
using app::Sound;
using kinship::Gender;

namespace {

Calculator make_calculator(Gender self = Gender::kMale)
{
    return Calculator(kinship::embedded_table(), self);
}

Sound set_gender(Calculator &calculator, Gender gender)
{
    return calculator.handle({ui::Action::Type::kSetGender, static_cast<int>(gender)});
}

void starts_empty()
{
    const ui::View view = make_calculator().view();
    CHECK(join(view.chain) == "我");
    CHECK(view.result.empty());
    CHECK(view.direction.empty());
    CHECK(view.can_add_husband && view.can_add_wife && view.can_add_relative);
    CHECK(!view.can_look_up);
}

void every_key_updates_the_result()
{
    Calculator calculator = make_calculator();
    press(calculator, "父");
    CHECK(join(calculator.view().result) == "爸爸");
    press(calculator, "兄");
    press(calculator, "子");
    const ui::View view = calculator.view();
    CHECK(join(view.chain) == "我的爸爸的哥哥的儿子");
    CHECK(join(view.result) == "堂哥 / 堂弟");
    CHECK(view.direction == "我称呼对方" && !view.reversed);
}

void mutual_lookup_depends_on_own_gender()
{
    Calculator calculator = make_calculator();
    press(calculator, "父兄子~");
    CHECK(calculator.view().reversed);
    CHECK(join(calculator.view().result) == "堂哥 / 堂弟");
    set_gender(calculator, Gender::kFemale);
    CHECK(join(calculator.view().result) == "堂姐 / 堂妹");
    press(calculator, "~");
    CHECK(join(calculator.view().result) == "堂哥 / 堂弟");
}

void invalid_keys_alert_and_change_nothing()
{
    Calculator calculator = make_calculator();
    CHECK(press(calculator, "~") == Sound::kAlert);
    CHECK(press(calculator, "=") == Sound::kAlert);
    CHECK(press(calculator, "<") == Sound::kAlert);
    press(calculator, "父");
    CHECK(!calculator.view().can_add_husband && calculator.view().can_add_wife);
    CHECK(press(calculator, "夫") == Sound::kAlert);
    CHECK(join(calculator.view().chain) == "我的爸爸");
}

void input_stops_at_the_maximum_length()
{
    Calculator calculator = make_calculator();
    CHECK(press(calculator, "父父父父父") == Sound::kTap);
    CHECK(!calculator.view().can_add_relative && !calculator.view().can_add_wife);
    CHECK(press(calculator, "父") == Sound::kAlert);
    CHECK(calculator.session().chain.size() == kinship::kMaxDepth);
}

void leading_spouse_sets_own_gender()
{
    Calculator calculator = make_calculator();
    CHECK(press(calculator, "夫") == Sound::kTap);
    CHECK(calculator.self() == Gender::kFemale);
    CHECK(join(calculator.view().result) == "老公");
    // 「我的老公」对男性不成立，切换后清空。
    set_gender(calculator, Gender::kMale);
    CHECK(calculator.session().chain.empty());
}

void changing_gender_keeps_valid_chain()
{
    Calculator calculator = make_calculator();
    press(calculator, "父兄");
    set_gender(calculator, Gender::kFemale);
    CHECK(join(calculator.view().chain) == "我的爸爸的哥哥");
}

void equals_finishes_and_next_relation_starts_over()
{
    Calculator calculator = make_calculator();
    press(calculator, "父夫");
    press(calculator, "~=");
    CHECK(calculator.view().finished && calculator.view().can_add_husband);
    press(calculator, "母");
    const ui::View view = calculator.view();
    CHECK(join(view.chain) == "我的妈妈" && !view.finished && !view.reversed);
}

void backspace_leaves_finished_state_first()
{
    Calculator calculator = make_calculator();
    press(calculator, "父兄=<");
    CHECK(!calculator.view().finished);
    CHECK(join(calculator.view().chain) == "我的爸爸的哥哥");
    press(calculator, "~<<");
    CHECK(join(calculator.view().chain) == "我");
    press(calculator, "父");
    CHECK(!calculator.view().reversed);  // 退到空时，互查状态一并复位
}

void clear_keeps_gender()
{
    Calculator calculator = make_calculator(Gender::kFemale);
    press(calculator, "父兄~=C");
    CHECK(calculator.session().chain.empty() && !calculator.view().finished);
    CHECK(calculator.self() == Gender::kFemale);
}

void missing_title_shows_message()
{
    Calculator calculator = make_calculator(Gender::kFemale);
    press(calculator, "姐夫父兄");
    CHECK(join(calculator.view().result) == "关系有点远，没有找到称呼");
}

void session_can_be_restored()
{
    Calculator before = make_calculator();
    press(before, "父兄子~=");
    Calculator after = make_calculator();
    after.restore(before.session());
    CHECK(join(after.view().chain) == join(before.view().chain));
    CHECK(join(after.view().result) == join(before.view().result));
    CHECK(after.view().finished && after.view().reversed);
}

}  // namespace

int main()
{
    starts_empty();
    every_key_updates_the_result();
    mutual_lookup_depends_on_own_gender();
    invalid_keys_alert_and_change_nothing();
    input_stops_at_the_maximum_length();
    leading_spouse_sets_own_gender();
    changing_gender_keeps_valid_chain();
    equals_finishes_and_next_relation_starts_over();
    backspace_leaves_finished_state_first();
    clear_keeps_gender();
    missing_title_shows_message();
    session_can_be_restored();
}
