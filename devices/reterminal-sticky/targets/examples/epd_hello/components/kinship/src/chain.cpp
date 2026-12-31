#include "kinship/chain.h"

namespace kinship {

Gender gender_of(Relation relation)
{
    switch (relation) {
    case Relation::kFather:
    case Relation::kSon:
    case Relation::kElderBrother:
    case Relation::kYoungerBrother:
    case Relation::kHusband:
        return Gender::kMale;
    case Relation::kMother:
    case Relation::kDaughter:
    case Relation::kElderSister:
    case Relation::kYoungerSister:
    case Relation::kWife:
        return Gender::kFemale;
    }
    return Gender::kFemale;
}

std::string_view spoken_name(Relation relation)
{
    switch (relation) {
    case Relation::kFather:
        return "爸爸";
    case Relation::kMother:
        return "妈妈";
    case Relation::kSon:
        return "儿子";
    case Relation::kDaughter:
        return "女儿";
    case Relation::kElderBrother:
        return "哥哥";
    case Relation::kYoungerBrother:
        return "弟弟";
    case Relation::kElderSister:
        return "姐姐";
    case Relation::kYoungerSister:
        return "妹妹";
    case Relation::kHusband:
        return "老公";
    case Relation::kWife:
        return "老婆";
    }
    return "";
}

Gender Chain::last_gender(Gender self) const
{
    return empty() ? self : gender_of(relations_[size_ - 1]);
}

bool Chain::can_append(Relation relation, Gender self) const
{
    if (size_ == kMaxDepth) {
        return false;
    }
    switch (relation) {
    case Relation::kHusband:
        return last_gender(self) == Gender::kFemale;
    case Relation::kWife:
        return last_gender(self) == Gender::kMale;
    default:
        return true;
    }
}

void Chain::append(Relation relation)
{
    relations_[size_++] = relation;
}

void Chain::pop()
{
    if (!empty()) {
        --size_;
    }
}

bool Chain::is_valid_for(Gender self) const
{
    return empty() || Chain{}.can_append(relations_[0], self);
}

}  // namespace kinship
