#pragma once

// 点阵文字。字形由 scripts/generate_fonts.py 生成，只包含界面用到的字符。

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "ui/canvas.h"

namespace ui {

struct Glyph {
    char32_t codepoint;
    uint32_t offset;  // 在 Font::bitmap 中的起始字节，每行按字节对齐
    uint8_t width;
    uint8_t height;
    int8_t left;  // 相对笔位置
    int8_t top;   // 首行在基线上方多少像素
    uint8_t advance;
};

struct Font {
    int size;
    int middle;  // 文字视觉中线在基线上方多少像素
    const uint8_t *bitmap;
    const Glyph *glyphs;  // 按 codepoint 升序
    int glyph_count;
};

extern const Font kSmallFont;    // 20 px
extern const Font kTitleFont;    // 22 px，加粗
extern const Font kKeyFont;      // 28 px，加粗
extern const Font kMediumFont;   // 36 px
extern const Font kLargeFont;    // 44 px
extern const Font kHugeFont;     // 56 px

enum class Align : uint8_t { kLeft, kCenter, kRight };

int text_width(const Font &font, std::string_view text);

// 以 center_y 为垂直中线绘制单行文字。深色文字自带 3 px 白边，在网点底上保持清晰。
void draw_text(Canvas &canvas, const Font &font, int x, int center_y, std::string_view text,
               Align align = Align::kLeft, Paint paint = Paint::kBlack);

// 把片段依次排入宽度为 max_width 的各行，行尾不留空格。单个片段超宽时独占一行。
std::vector<std::string> wrap_parts(const Font &font, std::span<const std::string> parts,
                                    int max_width);

}  // namespace ui
