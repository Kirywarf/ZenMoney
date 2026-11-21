cmake_minimum_required(VERSION 3.15)
project(ZenMoneyApp VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

file(GLOB_RECURSE SOURCES
    "src/*.cpp"
)

add_executable(ZenMoney ${SOURCES})

if (MSVC)
    target_compile_options(ZenMoney PRIVATE /W4 /utf-8)
else()
    target_compile_options(ZenMoney PRIVATE -Wall -Wextra)
endif()
