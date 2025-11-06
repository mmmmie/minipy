cmake_minimum_required(VERSION 3.10)
project(minipy LANGUAGES C)

# Required Packages
find_package(BISON REQUIRED)
find_package(FLEX REQUIRED)

# Paths for generated files
set(GENERATED_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated)
file(MAKE_DIRECTORY ${GENERATED_DIR})

# Generate lexer and parser
FLEX_TARGET(Lexer ${CMAKE_CURRENT_SOURCE_DIR}/lexer/lexer.l ${GENERATED_DIR}/lexer.c)
BISON_TARGET(Parser ${CMAKE_CURRENT_SOURCE_DIR}/parser/parser.y ${GENERATED_DIR}/parser.c
    DEFINES_FILE ${GENERATED_DIR}/parser.h)
ADD_FLEX_BISON_DEPENDENCY(Lexer Parser)

# Include directories
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${GENERATED_DIR}
)

# Collect all source files
set(SOURCES
    src/astexec.c
    src/astgen.c
    src/symbol_table.c
    src/object.c
    src/builtins.c
    ${BISON_Parser_OUTPUTS}
    ${FLEX_Lexer_OUTPUTS}
)

# Executable
add_executable(minipy ${SOURCES})

# Link libraries
target_link_libraries(minipy m fl)

