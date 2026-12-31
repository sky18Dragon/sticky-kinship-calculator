# 主机测试：验证不依赖 ESP-IDF 的代码。用法见项目 README。
cmake_minimum_required(VERSION 3.22)
project(kinship_host_tests CXX)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra -Werror -fsanitize=address,undefined)
add_link_options(-fsanitize=address,undefined)

set(PROJECT_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../..")
set(APP_COMPONENTS "${PROJECT_ROOT}/devices/reterminal-sticky/targets/examples/epd_hello/components")
set(KINSHIP_TOOLS "${PROJECT_ROOT}/tools/kinship")

enable_testing()

add_library(kinship STATIC
    "${APP_COMPONENTS}/kinship/src/chain.cpp"
    "${APP_COMPONENTS}/kinship/src/table.cpp"
    table_file.cpp)
target_include_directories(kinship PUBLIC "${APP_COMPONENTS}/kinship/include")
target_compile_definitions(kinship PRIVATE
    TITLES_FILE="${APP_COMPONENTS}/kinship/data/titles.kin")

add_executable(kinship_test kinship_test.cpp)
target_link_libraries(kinship_test PRIVATE kinship)
add_test(NAME kinship COMMAND kinship_test)

# 重新计算抽样的关系链，与称谓表比较。需要先在 tools/kinship 中执行 npm ci。
add_executable(kinship_dump kinship_dump.cpp)
target_link_libraries(kinship_dump PRIVATE kinship)
find_program(NODE node)
if(NODE AND EXISTS "${KINSHIP_TOOLS}/node_modules")
    foreach(shard RANGE 3)
        add_test(NAME kinship_library_${shard}
            COMMAND "${NODE}" "${KINSHIP_TOOLS}/verify.mjs" $<TARGET_FILE:kinship_dump> ${shard} 4)
    endforeach()
else()
    message(WARNING "未安装 relationship.js，跳过与原库的比较")
endif()
