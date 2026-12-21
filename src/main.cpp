#include <iostream>

#include "compiler/compiler.h"

#include "interpreter/interpreter.h"

#include "argvParse.h"
#include "util/programDump.h"

int main(const int argc, char* argv[]) {
    argvParse::ProgramArgs compileFlags = argvParse::parse(argc, argv);
    Bytecode::Program bcProgram;

    if (compileFlags.dump == argvParse::LOAD) {
        try {
            bcProgram = programDump::readBytecodeFile(compileFlags.filePath);
        } catch (programDump::LoadError& e) {
            std::cerr << "Error while loading Bytecode Program: " << e.what() << std::endl;

            if (e.offset != -1) std::cerr << std::format("  at offset 0x{:04X}", e.offset) << std::endl;
            return 1;
        }
    } else {
        bcProgram = Compiler::compile(compileFlags);
    }

    if (compileFlags.dump == argvParse::DUMP) {
        programDump::dumpBytecode(bcProgram, compileFlags.dumpPath);
    }

    switch (compileFlags.type) {
        case argvParse::INTERPRET: {
            double result = Bytecode::interpret(bcProgram, compileFlags.decompile);
            return (int) result;
        }

        case argvParse::COMP_NONE: return 0;

    }
}
