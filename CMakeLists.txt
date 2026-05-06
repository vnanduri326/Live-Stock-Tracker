cmake_minimum_required(VERSION 3.15)
project(StockTracker VERSION 1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(CURL REQUIRED)
find_package(nlohmann_json REQUIRED)

set(SOURCES
    src/main.cpp
    src/tracker.cpp
)

add_executable(stock_tracker ${SOURCES})

target_include_directories(stock_tracker PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/src
)

target_link_libraries(stock_tracker PRIVATE
    CURL::libcurl
    nlohmann_json::nlohmann_json
)

target_compile_options(stock_tracker PRIVATE
    -Wall -Wextra -Wpedantic
)
add_custom_command(TARGET stock_tracker POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/.env
        ${CMAKE_BINARY_DIR}/.env

    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/data
        ${CMAKE_BINARY_DIR}/data
)