#include "programDump.h"

#include "dumping/bytecode.h"

using namespace programDump;

void programDump::dumpBytecode(const Bytecode::Program &program, const std::string &filepath) {
    Bytecode::dump(program, filepath);
}


Bytecode::Program programDump::readBytecodeFile(const std::string &filepath) {
    return Bytecode::load(filepath);
}