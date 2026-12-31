#include "kinship/table.h"

#include <algorithm>
#include <array>

namespace kinship {
namespace {

constexpr std::array<uint8_t, 4> kMagic = {'K', 'I', 'N', '1'};
constexpr size_t kHeaderBytes = 8;
constexpr size_t kIdBytes = 2;
constexpr size_t kOffsetBytes = 4;
constexpr size_t kBranches = 9;    // 每个人物有 8 种亲属和 1 种配偶
constexpr size_t kSpouseCode = 8;  // 夫和妻共用，由前一个人物的性别区分
constexpr size_t kSections = 4;    // 两种性别 × 两个方向

constexpr size_t chain_count(int depth)
{
    size_t count = 0;
    size_t level = 1;
    for (int i = 0; i < depth; ++i) {
        level *= kBranches;
        count += level;
    }
    return count;
}

// 数据不保证对齐，逐字节读取小端整数。
uint32_t read_uint(std::span<const uint8_t> data, size_t index, size_t width)
{
    uint32_t value = 0;
    for (size_t i = width; i-- > 0;) {
        value = value << 8 | data[index * width + i];
    }
    return value;
}

// 较短的链在前，同长度按九进制排列。
size_t chain_index(const Chain &chain)
{
    size_t index = 0;
    for (int i = 0; i < chain.size(); ++i) {
        index = index * kBranches + std::min(static_cast<size_t>(chain[i]), kSpouseCode);
    }
    return chain_count(chain.size() - 1) + index;
}

}  // namespace

std::optional<Table> Table::open(std::span<const uint8_t> data)
{
    if (data.size() < kHeaderBytes || !std::equal(kMagic.begin(), kMagic.end(), data.begin()) ||
        read_uint(data.subspan(4), 0, 2) != static_cast<uint32_t>(kMaxDepth)) {
        return std::nullopt;
    }
    const int title_count = static_cast<int>(read_uint(data.subspan(6), 0, 2));
    const size_t fixed_bytes = kHeaderBytes + kSections * chain_count(kMaxDepth) * kIdBytes +
                               (static_cast<size_t>(title_count) + 1) * kOffsetBytes;
    if (title_count == 0 || data.size() < fixed_bytes) {
        return std::nullopt;
    }
    const Table table(data, title_count);
    const uint32_t string_bytes =
        read_uint(table.offsets_, static_cast<size_t>(title_count), kOffsetBytes);
    if (string_bytes != table.strings_.size()) {
        return std::nullopt;
    }
    return table;
}

Table::Table(std::span<const uint8_t> data, int title_count) : title_count_(title_count)
{
    const size_t id_bytes = kSections * chain_count(kMaxDepth) * kIdBytes;
    const size_t offset_bytes = (static_cast<size_t>(title_count) + 1) * kOffsetBytes;
    ids_ = data.subspan(kHeaderBytes, id_bytes);
    offsets_ = data.subspan(kHeaderBytes + id_bytes, offset_bytes);
    strings_ = data.subspan(kHeaderBytes + id_bytes + offset_bytes);
}

std::string_view Table::find(const Chain &chain, Gender self, Direction direction) const
{
    const size_t section = (self == Gender::kMale ? 2 : 0) +
                           (direction == Direction::kReverse ? 1 : 0);
    const size_t position = section * chain_count(kMaxDepth) + chain_index(chain);
    return title(static_cast<int>(read_uint(ids_, position, kIdBytes)));
}

std::string_view Table::title(int id) const
{
    const uint32_t begin = read_uint(offsets_, static_cast<size_t>(id), kOffsetBytes);
    const uint32_t end = read_uint(offsets_, static_cast<size_t>(id) + 1, kOffsetBytes);
    return {reinterpret_cast<const char *>(strings_.data()) + begin, end - begin};
}

}  // namespace kinship
