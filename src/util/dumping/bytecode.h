#pragma once
#include "../../interpreter/interpreter.h"

namespace Bytecode {
    void dump(const Program& program, const std::string &filepath);
    Program load(const std::string &filepath);
}
