#include "ui/canvas.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace ui {
namespace {

// 图案只由坐标决定，相邻区域的网点可以无缝衔接。
bool is_black(int x, int y, Paint paint)
{
    switch (paint) {
    case Paint::kBlack:
        return true;
    case Paint::kWhite:
        return false;
    case Paint::kLight:
        return (x % 4 == 0 && y % 4 == 0) || (x % 4 == 2 && y % 4 == 2);
    case Paint::kGray:
        return (x + y) % 2 == 0;
    case Paint::kDashed:
        return (x + y) % 8 < 4;
    }
    return true;
}

// 圆角矩形第 row 行两端各缩进多少像素。
int corner_inset(const Rect &rect, int radius, int row)
{
    const int from_edge = std::min(row, rect.height - 1 - row);
    if (from_edge >= radius) {
        return 0;
    }
    const float dy = static_cast<float>(radius - from_edge) - 0.5F;
    const float r = static_cast<float>(radius);
    return static_cast<int>(std::lround(r - std::sqrt(r * r - dy * dy)));
}

}  // namespace

void Canvas::clear()
{
    std::memset(pixels_, 0xFF, kCanvasBytes);
}

void Canvas::set_pixel(int x, int y, Paint paint)
{
    if (x < 0 || x >= kCanvasWidth || y < 0 || y >= kCanvasHeight) {
        return;
    }
    uint8_t &byte = pixels_[y * (kCanvasWidth / 8) + x / 8];
    const uint8_t mask = static_cast<uint8_t>(0x80U >> (x % 8));
    if (is_black(x, y, paint)) {
        byte &= static_cast<uint8_t>(~mask);
    } else {
        byte |= mask;
    }
}

void Canvas::fill_span(int left, int right, int y, Paint paint)
{
    if (y < 0 || y >= kCanvasHeight) {
        return;
    }
    left = std::max(left, 0);
    right = std::min(right, kCanvasWidth);
    if (left >= right) {
        return;
    }

    // 所有图案的水平周期都能整除 8，同一行每个字节的图案相同。
    uint8_t pattern = 0;
    for (int x = 0; x < 8; ++x) {
        pattern = static_cast<uint8_t>(pattern << 1 | (is_black(x, y, paint) ? 0 : 1));
    }
    uint8_t *row = pixels_ + y * (kCanvasWidth / 8);
    const auto blend = [&](int index, uint8_t mask) {
        row[index] = static_cast<uint8_t>((row[index] & ~mask) | (pattern & mask));
    };
    const int first = left / 8;
    const int last = (right - 1) / 8;
    const uint8_t first_mask = static_cast<uint8_t>(0xFFU >> (left % 8));
    const uint8_t last_mask = static_cast<uint8_t>(0xFFU << (7 - (right - 1) % 8));
    if (first == last) {
        blend(first, first_mask & last_mask);
        return;
    }
    blend(first, first_mask);
    std::memset(row + first + 1, pattern, static_cast<size_t>(last - first - 1));
    blend(last, last_mask);
}

void Canvas::fill(const Rect &rect, Paint paint)
{
    fill_round(rect, 0, paint);
}

void Canvas::fill_round(const Rect &rect, int radius, Paint paint)
{
    for (int row = 0; row < rect.height; ++row) {
        const int inset = corner_inset(rect, radius, row);
        fill_span(rect.x + inset, rect.right() - inset, rect.y + row, paint);
    }
}

void Canvas::stroke_round(const Rect &rect, int radius, int thickness, Paint paint)
{
    const Rect inner = rect.inset(thickness);
    const int inner_radius = std::max(0, radius - thickness);
    for (int row = 0; row < rect.height; ++row) {
        const int y = rect.y + row;
        const int inset = corner_inset(rect, radius, row);
        const int left = rect.x + inset;
        const int right = rect.right() - inset;
        if (y < inner.y || y >= inner.bottom()) {
            fill_span(left, right, y, paint);
            continue;
        }
        const int inner_inset = corner_inset(inner, inner_radius, y - inner.y);
        fill_span(left, inner.x + inner_inset, y, paint);
        fill_span(inner.right() - inner_inset, right, y, paint);
    }
}

}  // namespace ui
