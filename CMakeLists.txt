cmake_minimum_required(VERSION 3.16)
project(dxc LANGUAGES CXX)

add_executable(dxc
    src/Lexer.cpp
    src/Parser.cpp
    src/ParserExpr.cpp
    src/Interpreter.cpp
    src/InterpreterEval.cpp
    src/InterpreterModules.cpp
    src/main.cpp
)

target_compile_features(dxc PRIVATE cxx_std_20)
set_target_properties(dxc PROPERTIES CXX_EXTENSIONS OFF)

target_include_directories(dxc PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/incl
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

if(MSVC)
    target_compile_options(dxc PRIVATE /W4)
else()
    target_compile_options(dxc PRIVATE -Wall -Wextra)
endif()
