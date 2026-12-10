#pragma once
#include "../interpreter/interpreter.h"

namespace programDump {
    void dumpBytecode(const Bytecode::Program& program, const std::string &filepath);
    Bytecode::Program readBytecodeFile(const std::string &filepath);

    class LoadError : public std::runtime_error {
    public:
        LoadError(const std::string& message) : runtime_error(message) {}
    };
}
