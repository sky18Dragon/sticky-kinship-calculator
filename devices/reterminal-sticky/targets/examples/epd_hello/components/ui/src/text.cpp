#include "text.h"

#include <algorithm>

namespace ui {
namespace {

// 取出一个 UTF-8 字符并前移 text。界面文字都来自源码，假定编码有效。
char32_t next_codepoint(std::string_view &text)
{
    const uint8_t lead = static_cast<uint8_t>(text.front());
    const size_t length = lead < 0x80 ? 1 : lead < 0xE0 ? 2 : lead < 0xF0 ? 3 : 4;
    char32_t codepoint = length == 1 ? lead : lead & (0x7FU >> length);
    for (size_t i = 1; i < length && i < text.size(); ++i) {
        codepoint = codepoint << 6 | (static_cast<uint8_t>(text[i]) & 0x3FU);
    }
    text.remove_prefix(std::min(length, text.size()));
    return codepoint;
}

const Glyph *find_glyph(const Font &font, char32_t codepoint)
{
    const Glyph *end = font.glyphs + font.glyph_count;
    const Glyph *glyph = std::lower_bound(
        font.glyphs, end, codepoint,
        [](const Glyph &item, char32_t value) { return item.codepoint < value; });
    return glyph != end && glyph->codepoint == codepoint ? glyph : nullptr;
}

void draw_glyph(Canvas &canvas, const Font &font, const Glyph &glyph, int x, int y, Paint paint,
                int spread)
{
    const int stride = (glyph.width + 7) / 8;
    const uint8_t *bitmap = font.bitmap + glyph.offset;
    for (int row = 0; row < glyph.height; ++row) {
        const auto has_ink = [&](int column) {
            return column < glyph.width &&
                   (bitmap[row * stride + column / 8] & (0x80U >> (column % 8))) != 0;
        };
        for (int column = 0; column < glyph.width; ++column) {
            const int start = column;
            while (has_ink(column)) {
                ++column;
            }
            if (column > start) {
                canvas.fill({x + start - spread, y + row - spread, column - start + 2 * spread,
                             2 * spread + 1},
                            paint);
            }
        }
    }
}

void draw_line(Canvas &canvas, const Font &font, int x, int baseline, std::string_view text,
               Paint paint, int spread)
{
    while (!text.empty()) {
        const Glyph *glyph = find_glyph(font, next_codepoint(text));
        if (glyph == nullptr) {
            // 缺字时显示方框，便于发现字库没有更新。
            canvas.stroke_round({x + 1, baseline - font.size + 3, font.size - 2, font.size - 2}, 0,
                                1, paint);
            x += font.size;
            continue;
        }
        draw_glyph(canvas, font, *glyph, x + glyph->left, baseline - glyph->top, paint, spread);
        x += glyph->advance;
    }
}

}  // namespace

int text_width(const Font &font, std::string_view text)
{
    int width = 0;
    while (!text.empty()) {
        const Glyph *glyph = find_glyph(font, next_codepoint(text));
        width += glyph != nullptr ? glyph->advance : font.size;
    }
    return width;
}

void draw_text(Canvas &canvas, const Font &font, int x, int center_y, std::string_view text,
               Align align, Paint paint)
{
    if (align == Align::kCenter) {
        x -= text_width(font, text) / 2;
    } else if (align == Align::kRight) {
        x -= text_width(font, text);
    }
    const int baseline = center_y + font.middle;
    if (paint != Paint::kWhite) {
        // 先画完整行白边再画字，避免后一个字的白边盖住前一个字。
        // 网点离笔画太近会让边缘显得毛糙，因此留 3 px。
        constexpr int kHalo = 3;
        draw_line(canvas, font, x, baseline, text, Paint::kWhite, kHalo);
    }
    draw_line(canvas, font, x, baseline, text, paint, 0);
}

std::vector<std::string> wrap_parts(const Font &font, std::span<const std::string> parts,
                                    int max_width)
{
    std::vector<std::string> lines;
    for (const std::string &part : parts) {
        if (lines.empty() || text_width(font, lines.back() + part) > max_width) {
            lines.push_back(part);
        } else {
            lines.back() += part;
        }
    }
    for (std::string &line : lines) {
        line.erase(line.find_last_not_of(' ') + 1);
    }
    return lines;
}

}  // namespace ui
