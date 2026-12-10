#pragma once
#include <string>

namespace argvParse {

    enum CompileType : unsigned char {
        COMP_NONE,
        INTERPRET
    };

    enum DumpType : unsigned char {
        DUMP_NONE,
        LOAD,
        DUMP
    };

    struct ProgramArgs {
        CompileType type = INTERPRET;
        DumpType dump = DUMP_NONE;
        bool decompile = false;
        bool printAst = false;
        std::string filePath;
        std::string  dumpPath;
    };

    ProgramArgs parse(int argc, char* argv[]);
}
