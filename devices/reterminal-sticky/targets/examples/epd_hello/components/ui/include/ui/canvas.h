#pragma once

// 1 位黑白画布。每像素 1 位，1 为白，最高位是最左侧像素，与 platform 的帧格式一致。

#include <cstddef>
#include <cstdint>

namespace ui {

inline constexpr int kCanvasWidth = 480;
inline constexpr int kCanvasHeight = 800;
inline constexpr size_t kCanvasBytes = kCanvasWidth / 8 * kCanvasHeight;

struct Rect {
    int x;
    int y;
    int width;
    int height;

    constexpr int right() const { return x + width; }
    constexpr int bottom() const { return y + height; }
    constexpr int center_x() const { return x + width / 2; }
    constexpr int center_y() const { return y + height / 2; }
    constexpr bool contains(int px, int py) const
    {
        return px >= x && px < right() && py >= y && py < bottom();
    }
    constexpr Rect inset(int amount) const
    {
        return {x + amount, y + amount, width - 2 * amount, height - 2 * amount};
    }
};

enum class Paint : uint8_t {
    kBlack,
    kWhite,
    kLight,   // 12.5% 网点，代替浅灰底色
    kGray,    // 50% 网点，用于占位和不可用的文字
    kDashed,  // 配合描边使用，形成虚线
};

class Canvas {
public:
    // pixels 指向 kCanvasBytes 字节，由调用方持有。
    explicit Canvas(uint8_t *pixels) : pixels_(pixels) {}

    void clear();
    void set_pixel(int x, int y, Paint paint);
    void fill(const Rect &rect, Paint paint);
    void fill_round(const Rect &rect, int radius, Paint paint);
    void stroke_round(const Rect &rect, int radius, int thickness, Paint paint = Paint::kBlack);

private:
    void fill_span(int left, int right, int y, Paint paint);

    uint8_t *pixels_;
};

}  // namespace ui
