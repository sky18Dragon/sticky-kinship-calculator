#include <vector>

#include "check.h"
#include "kinship/table.h"

using namespace kinship;
using enum Relation;

namespace {

Chain make_chain(std::initializer_list<Relation> relations, Gender self)
{
    Chain chain;
    for (const Relation relation : relations) {
        CHECK(chain.can_append(relation, self));
        chain.append(relation);
    }
    return chain;
}

void check_titles(std::initializer_list<Relation> relations, Gender self,
                  std::string_view forward, std::string_view reverse)
{
    static const Table table = embedded_table();
    const Chain chain = make_chain(relations, self);
    current_case() = std::string(forward) + " <-> " + std::string(reverse);
    CHECK(table.find(chain, self, Direction::kForward) == forward);
    CHECK(table.find(chain, self, Direction::kReverse) == reverse);
    current_case().clear();
}

void common_relatives_have_expected_titles()
{
    constexpr Gender kMale = Gender::kMale;
    constexpr Gender kFemale = Gender::kFemale;
    check_titles({kFather}, kMale, "爸爸", "儿子");
    check_titles({kFather}, kFemale, "爸爸", "女儿");
    check_titles({kFather, kFather}, kMale, "爷爷", "孙子");
    check_titles({kFather, kElderBrother, kSon}, kMale, "堂哥/堂弟", "堂哥/堂弟");
    check_titles({kFather, kElderBrother, kSon}, kFemale, "堂哥/堂弟", "堂姐/堂妹");
    check_titles({kMother, kMother, kElderBrother}, kMale, "舅外公", "甥外孙");
    check_titles({kWife, kYoungerBrother}, kMale, "小舅子", "姐夫");
    check_titles({kHusband, kFather}, kFemale, "公公", "儿媳");
    check_titles({kElderSister, kSon}, kFemale, "外甥", "小姨");
}

void spouse_must_match_previous_gender()
{
    const Chain father = make_chain({kFather}, Gender::kMale);
    CHECK(father.can_append(kWife, Gender::kMale));
    CHECK(!father.can_append(kHusband, Gender::kMale));
    CHECK(Chain{}.can_append(kHusband, Gender::kFemale));
    CHECK(!Chain{}.can_append(kHusband, Gender::kMale));
}

void chain_length_is_limited()
{
    Chain chain = make_chain({kFather, kFather, kFather, kFather, kFather}, Gender::kMale);
    CHECK(chain.size() == kMaxDepth);
    CHECK(!chain.can_append(kSon, Gender::kMale));
    chain.pop();
    CHECK(chain.can_append(kSon, Gender::kMale));
    Chain empty;
    empty.pop();
    CHECK(empty.empty());
}

void changing_own_gender_only_breaks_leading_spouse()
{
    CHECK(!make_chain({kWife, kFather}, Gender::kMale).is_valid_for(Gender::kFemale));
    CHECK(make_chain({kFather, kWife}, Gender::kMale).is_valid_for(Gender::kFemale));
    CHECK(Chain{}.is_valid_for(Gender::kFemale));
}

void damaged_tables_are_rejected()
{
    CHECK(!Table::open({}));
    const std::vector<uint8_t> wrong_magic(1024, 0);
    CHECK(!Table::open(wrong_magic));
    const std::vector<uint8_t> truncated = {'K', 'I', 'N', '1', kMaxDepth, 0, 1, 0, 0, 0};
    CHECK(!Table::open(truncated));
}

}  // namespace

int main()
{
    common_relatives_have_expected_titles();
    spouse_must_match_previous_gender();
    chain_length_is_limited();
    changing_own_gender_only_breaks_leading_spouse();
    damaged_tables_are_rejected();
}
