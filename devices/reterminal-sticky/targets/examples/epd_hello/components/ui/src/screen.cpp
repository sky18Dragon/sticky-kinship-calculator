#include "ui/screen.h"

#include <algorithm>
#include <cstdlib>
#include <initializer_list>
#include <iterator>

#include "kinship/chain.h"
#include "text.h"

namespace ui {
namespace {

using kinship::Gender;
using kinship::Relation;
using Type = Action::Type;

constexpr int kLeft = 22;
constexpr int kRight = kCanvasWidth - kLeft;
constexpr int kTopCenter = 42;

constexpr Rect kCard{kLeft, 72, kRight - kLeft, 364};
constexpr int kCardLeft = kCard.x + 21;
constexpr int kCardRight = kCard.right() - 21;
constexpr int kTextTop = 142;     // 性别开关以下
constexpr int kTextBottom = 430;  // 卡片下沿以内
constexpr int kEditingDivider = 336;
constexpr int kFinishedDivider = 216;

constexpr int kKeyRadius = 14;

enum class KeyStyle : uint8_t { kPlain, kSoft, kPrimary, kDisabled };

struct Frame {
    Canvas &canvas;
    HitAreas &hits;
};

void draw_battery(Canvas &canvas, int percent)
{
    constexpr Rect kBody{kRight - 33, kTopCenter - 8, 30, 16};
    constexpr int kInnerWidth = kBody.width - 6;
    canvas.stroke_round(kBody, 4, 2);
    canvas.fill({kBody.right(), kTopCenter - 3, 3, 6}, Paint::kBlack);
    canvas.fill({kBody.x + 3, kBody.y + 3, kInnerWidth * percent / 100, kBody.height - 6},
                Paint::kBlack);
    draw_text(canvas, kSmallFont, kBody.x - 8, kTopCenter, std::to_string(percent) + "%",
              Align::kRight);
}

void add_gender_switch(Frame &frame, bool male)
{
    constexpr Rect kSegment{kCardLeft, 90, 184, 44};
    constexpr Rect kMaleArea{kSegment.x + 4, kSegment.y + 4, 87, 36};
    constexpr Rect kFemaleArea{kMaleArea.right() + 2, kMaleArea.y, 87, 36};

    Canvas &canvas = frame.canvas;
    canvas.stroke_round(kSegment, 12, 1);
    const Rect &selected = male ? kMaleArea : kFemaleArea;
    canvas.fill_round(selected, 8, Paint::kBlack);
    const auto add_option = [&](const Rect &rect, std::string_view label, bool on, Gender gender) {
        draw_text(canvas, kTitleFont, rect.center_x(), rect.center_y(), label, Align::kCenter,
                  on ? Paint::kWhite : Paint::kBlack);
        frame.hits.push_back({rect, {Type::kSetGender, static_cast<int>(gender)}});
    };
    add_option(kMaleArea, "我是男", male, Gender::kMale);
    add_option(kFemaleArea, "我是女", !male, Gender::kFemale);
}

void draw_direction(Canvas &canvas, const View &view)
{
    constexpr int kCenter = 112;
    constexpr int kPadding = 10;
    if (view.direction.empty()) {
        return;
    }
    if (!view.reversed) {
        draw_text(canvas, kTitleFont, kCardRight, kCenter, view.direction, Align::kRight);
        return;
    }
    // 互查时反白，提醒称呼方向已经改变。
    const int width = text_width(kTitleFont, view.direction) + 2 * kPadding;
    const Rect tag{kCardRight - width, kCenter - 17, width, 34};
    canvas.fill_round(tag, 8, Paint::kBlack);
    draw_text(canvas, kTitleFont, tag.center_x(), kCenter, view.direction, Align::kCenter,
              Paint::kWhite);
}

struct TextBlock {
    const Font *font;
    std::vector<std::string> lines;
    bool fits;

    int line_height() const { return font->size * 5 / 4; }
};

// 选用能完整放进 area 的最大字号；都放不下时用最小字号。
TextBlock layout_text(const TextParts &parts, const Rect &area,
                      std::initializer_list<const Font *> fonts)
{
    TextBlock block{};
    for (const Font *font : fonts) {
        block = {font, wrap_parts(*font, parts, area.width), false};
        const bool narrow = std::all_of(
            block.lines.begin(), block.lines.end(),
            [&](const std::string &line) { return text_width(*font, line) <= area.width; });
        const int height = static_cast<int>(block.lines.size()) * block.line_height();
        if (narrow && height <= area.height) {
            block.fits = true;
            break;
        }
    }
    return block;
}

void draw_text_block(Canvas &canvas, const TextBlock &block, const Rect &area)
{
    const int count = static_cast<int>(block.lines.size());
    int center = area.center_y() - (count - 1) * block.line_height() / 2;
    for (const std::string &line : block.lines) {
        draw_text(canvas, *block.font, area.right(), center, line, Align::kRight);
        center += block.line_height();
    }
}

struct CardLayout {
    int divider;
    Rect chain_area;
    Rect result_area;
    TextBlock chain;
    TextBlock result;
};

// 输入时关系链为主，按「=」后称谓为主。
CardLayout layout_card(const View &view)
{
    constexpr int kWidth = kCardRight - kCardLeft;
    constexpr int kGap = 6;
    CardLayout card{};
    card.divider = view.finished ? kFinishedDivider : kEditingDivider;
    card.chain_area = {kCardLeft, kTextTop, kWidth, card.divider - kGap - kTextTop};
    card.result_area = {kCardLeft, card.divider + kGap, kWidth,
                        kTextBottom - card.divider - kGap};
    if (view.finished) {
        card.chain = layout_text(view.chain, card.chain_area, {&kKeyFont, &kTitleFont});
        card.result = layout_text(view.result, card.result_area,
                                  {&kHugeFont, &kLargeFont, &kMediumFont, &kKeyFont});
    } else {
        card.chain = layout_text(view.chain, card.chain_area,
                                 {&kHugeFont, &kLargeFont, &kMediumFont});
        card.result = layout_text(view.result, card.result_area,
                                  {&kMediumFont, &kKeyFont, &kTitleFont, &kSmallFont});
    }
    return card;
}

void draw_card(Frame &frame, const View &view)
{
    constexpr int kRadius = 18;
    Canvas &canvas = frame.canvas;
    canvas.fill_round(kCard, kRadius, Paint::kLight);
    canvas.stroke_round(kCard, kRadius, 1);
    add_gender_switch(frame, view.self_male);
    draw_direction(canvas, view);

    const CardLayout card = layout_card(view);
    draw_text_block(canvas, card.chain, card.chain_area);
    if (!view.result.empty()) {
        canvas.fill({kCardLeft, card.divider, kCardRight - kCardLeft, 1}, Paint::kBlack);
        draw_text_block(canvas, card.result, card.result_area);
    }
}

Rect key_rect(int column, int row, int columns = 1)
{
    constexpr int kTop = 454;
    constexpr int kHeight = 73;
    constexpr int kGap = 10;
    constexpr int kRowPitch2 = 167;  // 行距 83.5 px，用两倍值避免小数
    constexpr int kColumnPitch2 = 223;
    const int left = kLeft + column * kColumnPitch2 / 2;
    const int right = kLeft + (column + columns) * kColumnPitch2 / 2 - kGap;
    return {left, kTop + row * kRowPitch2 / 2, right - left, kHeight};
}

Paint draw_key_box(Canvas &canvas, const Rect &rect, KeyStyle style)
{
    if (style == KeyStyle::kPrimary) {
        canvas.fill_round(rect, kKeyRadius, Paint::kBlack);
        return Paint::kWhite;
    }
    if (style == KeyStyle::kDisabled) {
        canvas.stroke_round(rect, kKeyRadius, 1, Paint::kDashed);
        return Paint::kGray;
    }
    // 下沿加厚 2 px，表现按键高度。
    const Rect face{rect.x, rect.y, rect.width, rect.height - 1};
    canvas.fill_round({rect.x, rect.y + 2, rect.width, rect.height - 1}, kKeyRadius,
                      Paint::kBlack);
    canvas.fill_round(face, kKeyRadius, style == KeyStyle::kSoft ? Paint::kLight : Paint::kWhite);
    canvas.stroke_round(face, kKeyRadius, 1);
    return Paint::kBlack;
}

void add_key(Frame &frame, const Rect &rect, std::string_view label, KeyStyle style, Action action)
{
    const Paint paint = draw_key_box(frame.canvas, rect, style);
    draw_text(frame.canvas, kKeyFont, rect.center_x(), rect.center_y(), label, Align::kCenter,
              paint);
    frame.hits.push_back({rect, action});
}

void draw_backspace_icon(Canvas &canvas, int center_x, int center_y)
{
    constexpr int kHalfHeight = 11;
    const int left = center_x - 17;
    const int right = center_x + 15;
    for (int dy = -kHalfHeight; dy <= kHalfHeight; ++dy) {
        const int y = center_y + dy;
        const int edge = left + std::abs(dy);
        const bool horizontal = std::abs(dy) >= kHalfHeight - 1;
        canvas.fill({edge, y, right - edge, 1}, horizontal ? Paint::kBlack : Paint::kWhite);
        canvas.fill({edge, y, 3, 1}, Paint::kBlack);
        canvas.fill({right - 2, y, 2, 1}, Paint::kBlack);
    }
    for (int i = -4; i <= 4; ++i) {
        canvas.fill({center_x + 1 + i, center_y + i, 3, 1}, Paint::kBlack);
        canvas.fill({center_x + 1 + i, center_y - i, 3, 1}, Paint::kBlack);
    }
}

void draw_equals_icon(Canvas &canvas, int center_x, int center_y)
{
    constexpr int kWidth = 26;
    constexpr int kThickness = 4;
    constexpr int kOffset = 7;
    for (const int y : {center_y - kOffset, center_y + kOffset}) {
        canvas.fill_round({center_x - kWidth / 2, y - kThickness / 2, kWidth, kThickness}, 2,
                          Paint::kWhite);
    }
}

void add_keypad(Frame &frame, const View &view)
{
    // 排布与小米「亲戚称呼计算」一致。
    static constexpr struct {
        std::string_view label;
        Relation relation;
    } kRelatives[] = {
        {"父", Relation::kFather},       {"母", Relation::kMother},
        {"子", Relation::kSon},          {"女", Relation::kDaughter},
        {"兄", Relation::kElderBrother}, {"弟", Relation::kYoungerBrother},
        {"姐", Relation::kElderSister},  {"妹", Relation::kYoungerSister},
    };
    const auto relation_action = [](Relation relation) {
        return Action{Type::kRelation, static_cast<int>(relation)};
    };
    const auto style_if = [](bool enabled, KeyStyle style) {
        return enabled ? style : KeyStyle::kDisabled;
    };

    add_key(frame, key_rect(0, 0), "夫", style_if(view.can_add_husband, KeyStyle::kPlain),
            relation_action(Relation::kHusband));
    add_key(frame, key_rect(1, 0), "妻", style_if(view.can_add_wife, KeyStyle::kPlain),
            relation_action(Relation::kWife));
    add_key(frame, key_rect(2, 0), "C", KeyStyle::kSoft, {Type::kClear});
    const Rect backspace = key_rect(3, 0);
    add_key(frame, backspace, "", KeyStyle::kSoft, {Type::kBackspace});
    draw_backspace_icon(frame.canvas, backspace.center_x(), backspace.center_y());

    for (int i = 0; i < static_cast<int>(std::size(kRelatives)); ++i) {
        add_key(frame, key_rect(i % 4, 1 + i / 4), kRelatives[i].label,
                style_if(view.can_add_relative, KeyStyle::kPlain),
                relation_action(kRelatives[i].relation));
    }

    add_key(frame, key_rect(0, 3, 3), "互查", style_if(view.can_look_up, KeyStyle::kSoft),
            {Type::kMutual});
    const Rect equals = key_rect(3, 3);
    add_key(frame, equals, "", KeyStyle::kPrimary, {Type::kEquals});
    draw_equals_icon(frame.canvas, equals.center_x(), equals.center_y());
}

}  // namespace

HitAreas draw_screen(const View &view, Canvas &canvas)
{
    HitAreas hits;
    Frame frame{canvas, hits};
    canvas.clear();
    draw_text(canvas, kTitleFont, kLeft, kTopCenter, "亲戚称呼计算");
    if (view.battery_percent) {
        draw_battery(canvas, *view.battery_percent);
    }
    draw_card(frame, view);
    add_keypad(frame, view);
    return hits;
}

void draw_bottom_notice(Canvas &canvas, std::string_view text)
{
    constexpr Rect kNotice{0, kCanvasHeight - 22, kCanvasWidth, 22};
    canvas.fill(kNotice, Paint::kWhite);
    draw_text(canvas, kSmallFont, kNotice.center_x(), kNotice.center_y(), text, Align::kCenter);
}

std::optional<Action> hit_test(const HitAreas &areas, int x, int y)
{
    constexpr int kMaxDistance = 16;
    const HitArea *nearest = nullptr;
    int nearest_distance = kMaxDistance * kMaxDistance + 1;
    for (const HitArea &hit : areas) {
        const int dx = std::max({hit.area.x - x, x - (hit.area.right() - 1), 0});
        const int dy = std::max({hit.area.y - y, y - (hit.area.bottom() - 1), 0});
        const int distance = dx * dx + dy * dy;
        if (distance < nearest_distance) {
            nearest = &hit;
            nearest_distance = distance;
        }
    }
    return nearest != nullptr ? std::optional(nearest->action) : std::nullopt;
}

bool fits(const View &view)
{
    const CardLayout card = layout_card(view);
    return card.chain.fits && (view.result.empty() || card.result.fits);
}

}  // namespace ui
