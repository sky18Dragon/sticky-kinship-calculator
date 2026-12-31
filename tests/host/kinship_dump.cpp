// 从标准输入逐行读取「性别 方向 关系编号…」，输出查表结果。供 verify.mjs 使用。
// 性别 1 为男，方向 1 为互查；关系编号 0–7 见 chain.h，8 为配偶。
#include <iostream>
#include <sstream>
#include <string>

#include "check.h"
#include "kinship/table.h"

using namespace kinship;

int main()
{
    constexpr int kSpouseCode = 8;
    const Table table = embedded_table();
    for (std::string line; std::getline(std::cin, line);) {
        current_case() = line;
        std::istringstream fields(line);
        int male = 0;
        int reverse = 0;
        fields >> male >> reverse;
        const Gender self = male == 1 ? Gender::kMale : Gender::kFemale;
        Chain chain;
        for (int code = 0; fields >> code;) {
            const Relation spouse = chain.last_gender(self) == Gender::kMale ? Relation::kWife
                                                                            : Relation::kHusband;
            const Relation relation = code == kSpouseCode ? spouse : static_cast<Relation>(code);
            CHECK(chain.can_append(relation, self));
            chain.append(relation);
        }
        std::cout << table.find(chain, self,
                                reverse == 1 ? Direction::kReverse : Direction::kForward)
                  << '\n';
    }
}
