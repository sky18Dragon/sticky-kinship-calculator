#pragma once

// 预先算好的称谓表。文件由 tools/kinship/generate.mjs 生成，格式说明见该脚本。

#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

#include "kinship/chain.h"

namespace kinship {

enum class Direction : uint8_t {
    kForward,  // 我称呼对方
    kReverse,  // 对方称呼我
};

class Table {
public:
    // data 须在 Table 使用期间保持有效。格式不符时返回空。
    static std::optional<Table> open(std::span<const uint8_t> data);

    // 返回称谓，多个以 / 分隔；没有结果时为空。
    // 要求 chain 非空且对 self 成立。
    std::string_view find(const Chain &chain, Gender self, Direction direction) const;

    // 全部称谓的数量和内容，供检查字库和排版的测试使用。
    int title_count() const { return title_count_; }
    std::string_view title(int id) const;

private:
    Table(std::span<const uint8_t> data, int title_count);

    std::span<const uint8_t> ids_;
    std::span<const uint8_t> offsets_;
    std::span<const uint8_t> strings_;
    int title_count_;
};

// 固件内置的称谓表。
Table embedded_table();

}  // namespace kinship
