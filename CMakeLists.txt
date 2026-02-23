cmake_minimum_required(VERSION 3.20)
project(fileguard LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT WIN32)
    message(FATAL_ERROR "FileGuard requires Windows.")
endif()

file(GLOB_RECURSE SOURCES "src/*.cpp")

add_executable(fileguard ${SOURCES})

target_include_directories(fileguard PRIVATE src)

target_link_libraries(fileguard PRIVATE bcrypt ws2_32)

if(MSVC)
    target_compile_options(fileguard PRIVATE /W4 /WX- /utf-8)
else()
    target_compile_options(fileguard PRIVATE -Wall -Wextra -O2)
    target_link_libraries(fileguard PRIVATE -static-libgcc -static-libstdc++)
endif()

set_target_properties(fileguard PROPERTIES
    OUTPUT_NAME "fileguard"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
