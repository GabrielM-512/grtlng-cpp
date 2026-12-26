#include "decompile.h"
#include <iostream>

using namespace Decompile;

class Decompiler {
    const Bytecode::Program& program;
    Value::Function* currentFunction;
    u64 currentOffset;

    static std::string outputBaseInstruction(u64 offset, const std::string &instruction, bool pipe);

    [[nodiscard]] std::string i8Instruction(const std::string &instruction, const std::vector<u8> &code);
    [[nodiscard]] std::string u8Instruction(const std::string &instruction, const std::vector<u8> &code);
    [[nodiscard]] std::string jumpInstruction(const std::string &instruction, const std::vector<u8> &code);
    [[nodiscard]] std::string loopInstruction(const std::string &instruction, const std::vector<u8> &code);
    [[nodiscard]] std::string constantInstruction(const std::string &instruction, const std::vector<u8> &code);
    [[nodiscard]] std::string simpleInstruction(const std::string& instruction);
    [[nodiscard]] std::string localInstruction(const std::string& instruction, const std::vector<u8> &code);

    [[nodiscard]] std::string decompileChunk(const std::vector<u8> &code, const std::string &name, u8 params);

public:
    Decompiler(const Bytecode::Program& program) : program(program), currentFunction(nullptr), currentOffset(0) {}
    std::string decompile();
};

std::string Decompiler::decompile()  {

    std::string output = decompileChunk(program.code, "init", 0);

    for (Value::Value obj : program.constants) {
        if (IS_FUNC(obj)) {
            Value::Function* func = AS_FUNCTION(obj);
            currentFunction = func;
            output += decompileChunk(func->code, func->name, func->arity);
        }
    }

    output += "\n\n";

    return output;
}

std::string Decompiler::outputBaseInstruction(u64 offset, const std::string &instruction, bool pipe) {
    std::string message = std::format("  0x{:04X} | ", offset) + instruction;
    if (pipe) message +=  " | ";

    return message;
}

std::string Decompiler::i8Instruction(const std::string &instruction, const std::vector<u8> &code) {

    i8 value = std::bit_cast<i8>(code.at(currentOffset + 1));

    std::string decomp = outputBaseInstruction(currentOffset, instruction, true);
    decomp += std::to_string(value);

    currentOffset += 2;

    return decomp;
}

std::string Decompiler::u8Instruction(const std::string &instruction, const std::vector<u8> &code) {
    u8 value = code.at(currentOffset + 1);

    std::string decomp = outputBaseInstruction(currentOffset, instruction, true);
    decomp += std::to_string(value);

    currentOffset += 2;

    return decomp;
}

std::string Decompiler::jumpInstruction(const std::string &instruction, const std::vector<u8> &code) {
    u16 value = (u16) (code[currentOffset + 1] << 8);
    value |= code[currentOffset + 2];

    u64 target = currentOffset + 1 + 2 + value; // +1 for jump opcode, +2 for operand, + value for final pos

    std::string decomp = outputBaseInstruction(currentOffset, instruction, true);
    decomp += std::format("{} | 0x{:04X}", value, target);

    currentOffset += 3;

    return decomp;
}

std::string Decompiler::loopInstruction(const std::string &instruction, const std::vector<u8> &code) {
    u16 value = (u16)(code[currentOffset + 1] << 8);
    value |= code[currentOffset + 2];

    u64 target = currentOffset + 1 + 2 - value; // +1 for jump opcode, +2 for operand, - value for final pos

    std::string decomp = outputBaseInstruction(currentOffset, instruction, true);
    decomp += std::format("{} | 0x{:04X}", value, target);

    currentOffset += 3;

    return decomp;
}

std::string Decompiler::constantInstruction(const std::string &instruction, const std::vector<u8> &code) {
    u8 index = code.at(currentOffset + 1);
    Value::Value value = program.constants.at(index);

    std::string decomp = outputBaseInstruction(currentOffset, instruction, true);
    decomp += std::to_string(index) + " | " + Value::getValueString(value);

    currentOffset += 2;

    return decomp;
}

std::string Decompiler::simpleInstruction(const std::string& instruction) {
    std::string decomp = outputBaseInstruction(currentOffset, instruction, false);

    currentOffset += 1;

    return decomp;
}

std::string Decompiler::localInstruction(const std::string &instruction, const std::vector<u8> &code) {
    u8 stackSlot = code.at(currentOffset + 1);

    std::string decomp = outputBaseInstruction(currentOffset, instruction, true);
    decomp += std::to_string(stackSlot) + " | ";

    if (stackSlot >= currentFunction->arity) {
        decomp += "Local " + std::to_string(stackSlot - currentFunction->arity);
    } else {
        decomp += "Param " + std::to_string(stackSlot);
    }

    currentOffset += 2;

    return decomp;
}

std::string Decompiler::decompileChunk(const std::vector<u8> &code, const std::string &name, u8 params) {
    currentOffset = 0;
    std::string output = std::format("{}({}):\n", name, params);

    while (currentOffset < code.size()) {
        auto op = static_cast<Bytecode::Operation>(code.at(currentOffset));
        switch (op) {
            case Bytecode::RETURN: {
                output += simpleInstruction("RETURN");
                break;
            }

            case Bytecode::ADD: {
                output += simpleInstruction("ADD");
                break;
            }

            case Bytecode::SUBTRACT: {
                output += simpleInstruction("SUBTRACT");
                break;
            }

            case Bytecode::MULTIPLY: {
                output += simpleInstruction("MULTIPLY");
                break;
            }

            case Bytecode::DIVIDE: {
                output += simpleInstruction("DIVIDE");
                break;
            }

            case Bytecode::NEGATE: {
                output += simpleInstruction("NEGATE");
                break;
            }

            case Bytecode::NOT: {
                output += simpleInstruction("NOT");
                break;
            }

            case Bytecode::EQUALS: {
                output += simpleInstruction("EQUALS");
                break;
            }

            case Bytecode::LESS: {
                output += simpleInstruction("LESS");
                break;
            }

            case Bytecode::MORE: {
                output += simpleInstruction("MORE");
                break;
            }

            case Bytecode::LESS_EQUALS: {
                output += simpleInstruction("LESS_EQUALS");
                break;
            }

            case Bytecode::MORE_EQUALS: {
                output += simpleInstruction("MORE_EQUALS");
                break;
            }

            case Bytecode::CALL: {
                output += u8Instruction("CALL", code);
                break;
            }

            case Bytecode::POP: {
                output += simpleInstruction("POP");
                break;
            }

            case Bytecode::POP_N: {
                output += u8Instruction("POP_N", code);
                break;
            }

            case Bytecode::LOAD_I8: {
                output += i8Instruction("LOAD_I8", code);
                break;
            }

            case Bytecode::FALSE: {
                output += simpleInstruction("FALSE");
                break;
            }

            case Bytecode::TRUE: {
                output += simpleInstruction("TRUE");
                break;
            }

            case Bytecode::LOAD_CONSTANT: {
                output += constantInstruction("LOAD_CONSTANT", code);
                break;
            }

            case Bytecode::LOAD_GLOBAL: {
                output += u8Instruction("LOAD_GLOBAL", code);
                break;
            }

            case Bytecode::LOAD_LOCAL: {
                output += localInstruction("LOAD_LOCAL", code);
                break;
            }

            case Bytecode::SET_GLOBAL: {
                output += u8Instruction("SET_GLOBAL", code);
                break;
            }

            case Bytecode::SET_LOCAL: {
                output += localInstruction("SET_LOCAL", code);
                break;
            }

            case Bytecode::JUMP: {
                output += jumpInstruction("JUMP", code);
                break;
            }

            case Bytecode::JUMP_FALSE: {
                output += jumpInstruction("JUMP_FALSE", code);
                break;
            }

            case Bytecode::JUMP_TRUE: {
                output += jumpInstruction("JUMP_TRUE", code);
                break;
            }

            case Bytecode::LOOP: {
                output += loopInstruction("LOOP", code);
                break;
            }

            case Bytecode::EXIT: {
                output += simpleInstruction("EXIT");
                break;
            }


            default:
                output += std::format("Unknown Operation {}", (i32) op);
                currentOffset++;
        }
        output += '\n';
    }

    output += '\n';

    return output;
}

void Decompile::decompile(const Bytecode::Program& program) {
    Decompiler decompiler(program);

    std::cout << decompiler.decompile();
}