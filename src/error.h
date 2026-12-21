#pragma once

#include "compiler/lexing.h"
#include "interpreter/runtimeException.h"

namespace Error {

    struct CompileError {
        std::string message;
        std::string hint;
        Lexing::Token token;
    };

    class ErrorHandler {
    protected:
        std::string& source;
    public:
        virtual ~ErrorHandler() = default;

        ErrorHandler(std::string& source) : source(source) {}

        virtual void compileError(std::string message, std::string hint, const Lexing::Token& token) = 0;
        virtual void outputErrors() = 0;

        virtual void runtimeError(const Interpreting::RuntimeException& error) const = 0;
    };

    class PrintErrorHandler : public ErrorHandler {
        std::vector<CompileError> compileErrors;
        void printErrorLine(const Lexing::Token& token) const;
        void printError(const CompileError *error, bool isLast) const;
    public:
        ~PrintErrorHandler() override = default;
        PrintErrorHandler(std::string& source);

        void compileError(std::string message, std::string hint, const Lexing::Token& token) override;
        void outputErrors() override;

        void runtimeError(const Interpreting::RuntimeException& error) const override;
    };
}
