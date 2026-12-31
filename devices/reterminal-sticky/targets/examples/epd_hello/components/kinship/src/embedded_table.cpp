#include <cstdlib>

#include "kinship/table.h"

// 由 CMakeLists.txt 的 EMBED_FILES 生成。
extern const uint8_t titles_start[] asm("_binary_titles_kin_start");
extern const uint8_t titles_end[] asm("_binary_titles_kin_end");

namespace kinship {

Table embedded_table()
{
    const std::optional<Table> table = Table::open({titles_start, titles_end});
    if (!table) {
        std::abort();  // 数据随固件编译，不符说明生成脚本和代码版本不一致
    }
    return *table;
}

}  // namespace kinship
