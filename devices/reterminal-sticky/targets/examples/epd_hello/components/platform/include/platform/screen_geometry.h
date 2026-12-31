#pragma once

// 屏幕坐标换算。不依赖 ESP-IDF，可在电脑上测试。
//
// 应用使用竖屏坐标：480x800，原点在左上角。
// 帧缓冲每像素 1 位，1 为白，最高位是最左侧像素。

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace platform {

inline constexpr int kScreenWidth = 480;
inline constexpr int kScreenHeight = 800;
inline constexpr size_t kFrameStride = kScreenWidth / 8;
inline constexpr size_t kFrameBytes = kFrameStride * kScreenHeight;

// 面板原生方向为横屏 800x480，数据量与竖屏帧相同。
inline constexpr int kPanelWidth = kScreenHeight;
inline constexpr int kPanelHeight = kScreenWidth;
inline constexpr size_t kPanelStride = kPanelWidth / 8;

struct Point {
    uint16_t x;
    uint16_t y;
};

// 竖屏帧转为面板帧：竖屏 (x, y) 写到面板 (799 - y, x)。
// 面板驱动须设置 mirror_x = true，与官方固件的显示方向一致。
inline void frame_to_panel(const uint8_t *frame, uint8_t *panel)
{
    for (int x = 0; x < kScreenWidth; ++x) {
        const uint8_t mask = static_cast<uint8_t>(0x80U >> (x & 7));
        const uint8_t *source = frame + (kScreenHeight - 1) * kFrameStride + x / 8;
        uint8_t *row = panel + static_cast<size_t>(x) * kPanelStride;
        for (size_t column = 0; column < kPanelStride; ++column) {
            uint8_t packed = 0;
            for (int bit = 0; bit < 8; ++bit) {
                packed = static_cast<uint8_t>(packed << 1 | ((*source & mask) != 0 ? 1 : 0));
                source -= kFrameStride;
            }
            row[column] = packed;
        }
    }
}

// 触摸坐标转为竖屏坐标。输入已由 GT911 驱动缩放到 480x800，
// 但触摸芯片的 Y 轴从屏幕底部开始计数。
inline Point touch_to_screen(uint16_t x, uint16_t y)
{
    const int clamped_x = std::min<int>(x, kScreenWidth - 1);
    const int clamped_y = std::min<int>(y, kScreenHeight - 1);
    return {static_cast<uint16_t>(clamped_x),
            static_cast<uint16_t>(kScreenHeight - 1 - clamped_y)};
}

}  // namespace platform
