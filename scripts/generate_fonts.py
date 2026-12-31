#!/usr/bin/env python3
"""生成界面字库 font_data.cpp。

从源码和称谓表中收集用到的字符，渲染成 1 位点阵。修改界面文案或称谓表后需要重新运行：

    python3 scripts/generate_fonts.py <字体目录>

--check 只检查现有字库是否覆盖所有字符，不需要字体文件，供测试使用。
字体下载地址见 README。需要 Pillow。
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
COMPONENTS = ROOT / "devices/reterminal-sticky/targets/examples/epd_hello/components"
OUTPUT = COMPONENTS / "ui/src/font_data.cpp"
TITLES = COMPONENTS / "kinship/data/titles.kin"

LATIN_FONT = "Inter.ttf"
CJK_FONT = "NotoSansSC.ttf"

FONTS = [  # 变量名、字号、字重、是否微调笔画位置（大字笔画足够粗，不需要）
    ("kSmallFont", 20, 530, True),
    ("kTitleFont", 22, 600, True),
    ("kKeyFont", 28, 600, True),
    ("kMediumFont", 36, 550, False),
    ("kLargeFont", 44, 550, False),
    ("kHugeFont", 56, 550, False),
]

SUPERSAMPLE = 8
THRESHOLD = 118  # 略低于一半，让小字笔画更实

# 1 位显示没有灰阶，笔画压在像素边界上就会忽粗忽细。因此逐字微调位置和大小，
# 使笔画边缘尽量落在整像素上。
FIT_SHIFTS = [step / 8 for step in range(-4, 5)]           # 单位是像素
FIT_SCALES = [1 + step / 60 for step in range(-3, 4)]      # 最多 ±5%
ASCII = "".join(chr(code) for code in range(0x20, 0x7F))


def title_characters():
    """称谓表末尾是字符串区，之前是它的偏移表，格式见 tools/kinship/generate.mjs。"""
    data = TITLES.read_bytes()
    title_count = int.from_bytes(data[6:8], "little")
    chains = sum(9 ** depth for depth in range(1, data[4] + 1))
    offsets_end = 8 + 4 * chains * 2 + (title_count + 1) * 4
    return set(data[offsets_end:].decode("utf-8"))


def used_characters():
    characters = set(ASCII) | title_characters()
    sources = [path for component in ("ui", "app", "kinship")
               for path in (COMPONENTS / component).glob("**/*")
               if path.suffix in (".cpp", ".h") and path != OUTPUT]
    for path in sources:
        source = re.sub(r"//.*", "", path.read_text(encoding="utf-8"))
        characters.update(char for char in source if ord(char) > 0x7F)
    return sorted(characters)


def check():
    table = OUTPUT.read_text(encoding="utf-8")
    for name, *_ in FONTS:
        glyphs = table[table.index(f"{name}Glyphs[]"):]
        glyphs = glyphs[:glyphs.index("};")]
        available = {chr(int(code, 16)) for code in re.findall(r"\{0x([0-9A-F]+),", glyphs)}
        missing = [char for char in used_characters() if char not in available]
        if missing:
            sys.exit(f"{name} 缺少字符：{''.join(missing)}。请运行 scripts/generate_fonts.py")


class Renderer:
    def __init__(self, font_dir, size, weight, fit):
        self.size = size
        self.fit = fit
        self.fonts = {name: self._load(font_dir / name, size * SUPERSAMPLE, weight)
                      for name in (LATIN_FONT, CJK_FONT)}
        self.digit_width = max(self.fonts[LATIN_FONT].getlength(char) for char in "0123456789")

    @staticmethod
    def _load(path, pixels, weight):
        from PIL import ImageFont

        font = ImageFont.truetype(str(path), pixels)
        axes = font.get_variation_axes()
        if len(axes) == 2:  # Inter：光学尺寸、字重
            optical = min(axes[0]["maximum"], max(axes[0]["minimum"], pixels / SUPERSAMPLE))
            font.set_variation_by_axes([optical, weight])
        else:
            font.set_variation_by_axes([weight])
        return font

    @staticmethod
    def _has_glyph(font, char):
        return font.getmask(char).getbbox() != font.getmask("\U0010FFFF").getbbox()

    def _font_for(self, char):
        latin = self.fonts[LATIN_FONT]
        if char == " " or (ord(char) < 0x3000 and self._has_glyph(latin, char)):
            return latin
        if not self._has_glyph(self.fonts[CJK_FONT], char):
            sys.exit(f"两种字体都没有字符 {char!r}")
        return self.fonts[CJK_FONT]

    @staticmethod
    def _source_range(origin, side, scale, shift):
        """一个方向上，缩放并平移后的 side 个像素对应原图的哪一段。"""
        return tuple(((edge - origin - shift) / scale + origin) * SUPERSAMPLE
                     for edge in (0, side))

    def _fit_axis(self, image, vertical, origin, side):
        """返回使边缘灰度最少的 (缩放, 平移)。"""
        from PIL import Image, ImageOps

        if vertical:
            image = image.transpose(Image.Transpose.TRANSPOSE)
        pad = image.width // 8  # 取样范围会略微超出原图
        image = ImageOps.expand(image, pad)
        rows = image.height // 4
        image = image.resize((image.width, rows), Image.BOX)

        def blur(fit):
            start, end = (edge + pad for edge in self._source_range(origin, side, *fit))
            scaled = image.resize((side, rows), Image.BOX, box=(start, 0, end, rows))
            histogram = scaled.histogram()
            grayness = sum(count * min(value, 255 - value)
                           for value, count in enumerate(histogram))
            return grayness * (1 + 0.6 * abs(fit[1]) + 3 * abs(fit[0] - 1))

        return min(((scale, shift) for scale in FIT_SCALES for shift in FIT_SHIFTS), key=blur)

    def _latin_scale(self):
        """使大写字母和数字的高度为整数像素。它们共用同一缩放，保证高矮和基线一致。"""
        left, top, right, bottom = self.fonts[LATIN_FONT].getbbox("H", anchor="ls")
        height = (bottom - top) / SUPERSAMPLE
        return round(height) / height

    def render(self, char):
        """返回 (字形数据, 宽, 高, 左偏移, 上偏移, 步进)。"""
        from PIL import Image, ImageDraw

        font = self._font_for(char)
        margin = self.size  # 四周留白，避免裁掉超出字身的笔画
        side = self.size * 3
        advance = font.getlength(char)
        shift = 0.0
        if char.isdigit() and ord(char) < 0x80:  # 数字等宽，电量变化时不跳动
            shift = (self.digit_width - advance) / 2
            advance = self.digit_width
        image = Image.new("L", (side * SUPERSAMPLE, side * SUPERSAMPLE), 0)
        origin = (margin * SUPERSAMPLE + shift, 2 * margin * SUPERSAMPLE)
        ImageDraw.Draw(image).text(origin, char, 255, font=font, anchor="ls")
        if self.fit and image.getbbox() is not None:
            horizontal = self._fit_axis(image, False, margin, side)
            vertical = ((self._latin_scale(), 0.0) if font is self.fonts[LATIN_FONT]
                        else self._fit_axis(image, True, 2 * margin, side))
            left, right = self._source_range(margin, side, *horizontal)
            top, bottom = self._source_range(2 * margin, side, *vertical)
            size = image.size
            image = image.transform((side * SUPERSAMPLE, side * SUPERSAMPLE), Image.AFFINE,
                                    ((right - left) / size[0], 0, left,
                                     0, (bottom - top) / size[1], top), Image.BILINEAR)
        image = image.resize((side, side), Image.BOX).point(lambda v: 255 if v >= THRESHOLD else 0)

        step = round(advance / SUPERSAMPLE)
        box = image.getbbox()
        if box is None:
            return b"", 0, 0, 0, 0, step
        left, top, right, bottom = box
        data = image.crop(box).convert("1").tobytes()
        return data, right - left, bottom - top, left - margin, 2 * margin - top, step


def emit_font(lines, renderer, name, characters):
    bitmap = bytearray()
    glyphs = []
    for char in characters:
        data, width, height, left, top, advance = renderer.render(char)
        glyphs.append(f"    {{0x{ord(char):04X}, {len(bitmap)}, {width}, {height}, "
                      f"{left}, {top}, {advance}}},")
        bitmap += data
    zero_height = renderer.render("0")[2]

    lines.append(f"constexpr uint8_t {name}Bitmap[] = {{")
    for start in range(0, len(bitmap), 20):
        lines.append("    " + " ".join(f"{byte}," for byte in bitmap[start:start + 20]))
    lines += ["};", f"constexpr Glyph {name}Glyphs[] = {{", *glyphs, "};", ""]
    definition = (f"const Font {name} = {{{renderer.size}, {(zero_height + 1) // 2}, "
                  f"{name}Bitmap, {name}Glyphs, {len(glyphs)}}};")
    return definition, len(bitmap)


def generate(font_dir):
    characters = used_characters()
    lines = [
        "// 由 scripts/generate_fonts.py 生成，请勿手动修改。",
        "// 字形来自 Noto Sans SC 和 Inter，许可见 ../licenses/。",
        '#include "text.h"',
        "",
        "namespace ui {",
        "namespace {",
        "",
    ]
    definitions = []
    total = 0
    for name, size, weight, fit in FONTS:
        renderer = Renderer(font_dir, size, weight, fit)
        definition, length = emit_font(lines, renderer, name, characters)
        definitions.append(definition)
        total += length
    lines += ["}  // namespace", "", *definitions, "", "}  // namespace ui", ""]
    OUTPUT.write_text("\n".join(lines), encoding="utf-8")
    print(f"{len(characters)} 个字符，点阵 {total / 1024:.0f} KB")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    check() if sys.argv[1] == "--check" else generate(Path(sys.argv[1]))
