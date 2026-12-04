cmake_minimum_required(VERSION 3.15)
project(ZenMoneyApp)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

file(GLOB_RECURSE SOURCES "src/*.cpp")

add_executable(ZenMoney ${SOURCES})
target_compile_options(ZenMoney PRIVATE -Wall -Wextra)
