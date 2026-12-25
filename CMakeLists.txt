cmake_minimum_required(VERSION 4.3)
project(grtlng_cpp)

set(CMAKE_CXX_STANDARD 26)

if ( NOT CMAKE_BUILD_TYPE )
        message( "Build Type not set, defaulting to Debug..." )
        set( CMAKE_BUILD_TYPE Debug )
endif()

set( CMAKE_EXPORT_COMPILE_COMMANDS ON)


add_executable(grtlng_cpp
        src/main.cpp
        src/global.h
        src/util/fileIO.cpp
        src/util/fileIO.h
        src/compiler/lexing.cpp
        src/compiler/lexing.h
        src/compiler/lexing.h
        src/compiler/compiler.cpp
        src/compiler/compiler.h
        src/AST/expr.h
        src/compiler/parsing/parsing.cpp
        src/compiler/parsing/parsing.h
        src/compiler/parsing/expressions.cpp
        src/compiler/parsing/expressions.h
        tool/prettyPrinter.cpp
        tool/prettyPrinter.h
        src/value.cpp
        src/value.h
        src/AST/stmt.h
        src/error.cpp
        src/error.h
        src/interpreter/runtimeException.h
        src/compiler/parsing/statements.cpp
        src/compiler/parsing/globalScope.cpp
        src/argvParse.cpp
        src/argvParse.h
        src/compiler/resolving.cpp
        src/compiler/resolving.h
        src/interpreter/interpreter.cpp
        src/interpreter/interpreter.h
        src/compiler/bytecode.cpp
        src/compiler/bytecode.h
        tool/decompile.cpp
        tool/decompile.h
        src/compiler/classifiying.cpp
        src/compiler/classifying.h
        src/compiler/compileStructs.h
        src/util/programDump.cpp
        src/util/programDump.h
        src/util/dumping/bytecode.cpp
        src/util/dumping/bytecode.h
        src/util/hashing.cpp
        src/util/hashing.h
)

target_compile_options(grtlng_cpp
        PUBLIC -Wall
        PUBLIC -Wextra
        PUBLIC -Werror
        PUBLIC -fno-finite-math-only # to ensure nan/infinity are handled correctly even when -Ofast is enabled
)

if (${CMAKE_BUILD_TYPE} STREQUAL "Debug")
        message( "Including Address and UB sanitisers" )
        target_compile_options(grtlng_cpp PUBLIC -fsanitize=address,undefined)
        target_link_options(grtlng_cpp PUBLIC -fsanitize=address,undefined)
else ()
        message( "Enabling optimisations" )
        target_compile_options(grtlng_cpp PUBLIC -Ofast)
endif ()



include(CTest)

enable_testing()

add_test(NAME End-To-End COMMAND python ../testing/end-to-end/test.py ../testing/end-to-end/config.json multi)

add_test(lexer_partial ${CMAKE_CTEST_COMMAND}
        --build-and-test "${CMAKE_SOURCE_DIR}/testing/partial/lexer"
        "${CMAKE_BINARY_DIR}/testing/partial/lexer"
        --build-generator ${CMAKE_GENERATOR}
        --build-makeprogram ${CMAKE_MAKE_PROGRAM}
        --build-project lexer_test
        --test-command lexer_test)

add_test(parser_partial ${CMAKE_CTEST_COMMAND}
        --build-and-test "${CMAKE_SOURCE_DIR}/testing/partial/parser"
        "${CMAKE_BINARY_DIR}/testing/partial/parser"
        --build-generator ${CMAKE_GENERATOR}
        --build-makeprogram ${CMAKE_MAKE_PROGRAM}
        --build-project parser_partial
        --test-command parser_partial)