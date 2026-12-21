#pragma once
#include "../interpreter/interpreter.h"

namespace programDump {
    void dumpBytecode(const Bytecode::Program& program, const std::string &filepath);
    Bytecode::Program readBytecodeFile(const std::string &filepath);

    struct LoadError : std::runtime_error {
        i64 offset;
        LoadError(const std::string& message, i64 offset) : runtime_error(message), offset(offset) {}
        LoadError(const std::string& message) : runtime_error(message), offset(-1) {}
    };
}
