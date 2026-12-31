// 主机上从文件读取称谓表，代替固件内置数据。
#include <fstream>
#include <iterator>
#include <vector>

#include "check.h"
#include "kinship/table.h"

namespace kinship {

Table embedded_table()
{
    static const std::vector<uint8_t> data = [] {
        std::ifstream file(TITLES_FILE, std::ios::binary);
        CHECK(file.good());
        return std::vector<uint8_t>(std::istreambuf_iterator<char>(file), {});
    }();
    const std::optional<Table> table = Table::open(data);
    CHECK(table.has_value());
    return *table;
}

}  // namespace kinship
