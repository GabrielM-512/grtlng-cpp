#include "error.h"

#include <string>
#include <format>

#include <iostream>
#include <iomanip>
#include <utility>


using namespace Error;

#define MAX_ERROR_LINE_LENGTH 20

PrintErrorHandler::PrintErrorHandler(std::string &source) : ErrorHandler(source) {}

void PrintErrorHandler::printErrorLine(const Lexing::Token& token) const {
    u32 start = token.position;

    while (start > 0 && source[start - 1] != '\n') start--;

    u32 end = token.position;
    for (u8 i = 0; i < MAX_ERROR_LINE_LENGTH; i++) {
        end++;
        if (end >= source.length() || source[end] == '\n') break;
    }

    u32 range = end - start;

    std::string sourceLine = source.substr(start, range);
    if (token.position + MAX_ERROR_LINE_LENGTH == end) sourceLine += "...";

    std::cerr << "[" << token.line << "]    " << sourceLine << std::endl;

    const u16 arrowStart = token.position - start + 6 + std::to_string(token.line).length();

    std::cerr << std::format("{:{}s}^ Here", "", arrowStart) << std::endl;
}

void PrintErrorHandler::printError(const CompileError *error, bool isLast) const {
    std::cerr << "Encountered error on line " << error->token.line << ": " << error->message << std::endl;
    printErrorLine(error->token);
    if (!error->hint.empty()) {
        std::cerr << std::endl << "Hint: " << error->hint << std::endl;
    }
    if (!isLast) std::cerr << std::endl << std::endl << std::endl;
}

void PrintErrorHandler::runtimeError(const Interpreting::RuntimeException &error) const {
    std::cerr << "Runtime Exception on line " << error.token.line << ": " << error.message << std::endl;
    printErrorLine(error.token);
}

void PrintErrorHandler::compileError(std::string message, std::string hint, const Lexing::Token& token) {
    CompileError error(std::move(message), std::move(hint), token);
    compileErrors.push_back(error);
}

// sorts errors by position and prints them to stderr in human-readable format
void PrintErrorHandler::outputErrors() {

    if (compileErrors.empty()) return;

    u64 lastPos = 0;

    for (u64 i = 0; i < compileErrors.size(); i++) {
        // use pointers to avoid creating copies of errors
        CompileError* earliestError = &compileErrors.at(0);

        for (auto & compileError : compileErrors) {
            CompileError* current = &compileError;

            if (current->token.position <= lastPos) continue; // we've been here already
            if (earliestError->token.position < lastPos) earliestError = current; // safety check to ensure errors get dumped properly even after first has been displayed

            if (earliestError->token.position > current->token.position) earliestError = current; // found new best
        }

        bool isLast = i + 1 == compileErrors.size();
        printError(earliestError, isLast);

        lastPos = earliestError->token.position;
    }
}