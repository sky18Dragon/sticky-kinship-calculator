#pragma once

// 从「我」出发的亲属关系链，例如 父 → 兄 → 子。不依赖硬件。

#include <array>
#include <cstdint>
#include <string_view>

namespace kinship {

enum class Gender : uint8_t { kFemale, kMale };

// 前 8 个的顺序与称谓表的编号一致，不能调整。
enum class Relation : uint8_t {
    kFather,
    kMother,
    kSon,
    kDaughter,
    kElderBrother,
    kYoungerBrother,
    kElderSister,
    kYoungerSister,
    kHusband,
    kWife,
};

inline constexpr int kMaxDepth = 5;

Gender gender_of(Relation relation);

// 口语称呼，用于显示关系链，例如「爸爸」。
std::string_view spoken_name(Relation relation);

// 只含普通数据，可以直接放进深睡保留内存。
class Chain {
public:
    constexpr int size() const { return size_; }
    constexpr bool empty() const { return size_ == 0; }
    constexpr Relation operator[](int index) const { return relations_[index]; }

    // 链条末尾人物的性别；链条为空时就是我的性别。
    Gender last_gender(Gender self) const;

    // 未达到最大长度，且「夫」「妻」与末尾人物的性别相符。
    bool can_append(Relation relation, Gender self) const;

    // 要求 can_append() 为真。
    void append(Relation relation);

    // 去掉最后一个关系。链条为空时不做任何事。
    void pop();

    // 换成另一种性别的「我」后，链条是否仍然成立。
    bool is_valid_for(Gender self) const;

private:
    std::array<Relation, kMaxDepth> relations_{};
    uint8_t size_ = 0;
};

}  // namespace kinship
