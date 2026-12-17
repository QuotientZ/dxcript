cmake_minimum_required(VERSION 3.16)
project(dxc LANGUAGES C CXX)

add_library(dxc_lib STATIC
    src/Lexer.cpp
    src/Parser.cpp
    src/ParserExpr.cpp
    src/Interpreter.cpp
    src/InterpreterEval.cpp
    src/InterpreterCall.cpp
    src/InterpreterModules.cpp
    src/CApi.cpp
)

target_compile_features(dxc_lib PRIVATE cxx_std_20)
set_target_properties(dxc_lib PROPERTIES CXX_EXTENSIONS OFF)

target_include_directories(dxc_lib
    PUBLIC  ${CMAKE_CURRENT_SOURCE_DIR}/incl
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
)

if(MSVC)
    target_compile_options(dxc_lib PRIVATE /W4)
else()
    target_compile_options(dxc_lib PRIVATE -Wall -Wextra)
endif()

add_executable(dxc src/main.cpp)
target_compile_features(dxc PRIVATE cxx_std_20)
set_target_properties(dxc PROPERTIES CXX_EXTENSIONS OFF)
target_link_libraries(dxc PRIVATE dxc_lib)
target_include_directories(dxc PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
if(MSVC)
    target_compile_options(dxc PRIVATE /W4)
else()
    target_compile_options(dxc PRIVATE -Wall -Wextra)
endif()

add_executable(dxc_embed_test tests/embed_test.c)
target_link_libraries(dxc_embed_test PRIVATE dxc_lib)
set_target_properties(dxc_embed_test PROPERTIES LINKER_LANGUAGE CXX)
if(MSVC)
    target_compile_options(dxc_embed_test PRIVATE /W4)
else()
    target_compile_options(dxc_embed_test PRIVATE -Wall -Wextra)
endif()

add_executable(dxc_poc_game poc/poc_game.c)
target_link_libraries(dxc_poc_game PRIVATE dxc_lib)
