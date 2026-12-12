#pragma once
#include <ranges>
#include <unordered_map>

#include "compiler.h"

namespace Resolving {
    class Scope {
        std::unordered_map<std::string, bool> symbols;
    public:
        Scope* enclosing;

        Scope(const Scope&) = delete;

        Scope(): enclosing(nullptr) {}

        Scope(Scope* enclosing, const Scope& base): enclosing(enclosing) {
            for (auto current : base.symbols) {
                symbols.insert(current);
            }
        }

        Scope(Scope* enclosing): enclosing(enclosing) {}

        bool hasVar(const std::string& name) const;
        void createVar(const std::string& name);
        void activateVar(const std::string& name);
        bool isActivated(const std::string& name) const;
        std::unordered_set<std::string> getNames();
    };
    void resolve(Compiler::SyntaxTree &program, Error::ErrorHandler &handler);
}
