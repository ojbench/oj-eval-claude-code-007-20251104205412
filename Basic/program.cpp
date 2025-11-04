/*
 * File: program.cpp
 * -----------------
 * This file is a stub implementation of the program.h interface
 * in which none of the methods do anything beyond returning a
 * value of the correct type.  Your job is to fill in the bodies
 * of each of these methods with an implementation that satisfies
 * the performance guarantees specified in the assignment.
 */

#include "program.hpp"
#include <iostream>

Program::Program() = default;

Program::~Program() {
    clear();
}

void Program::clear() {
    // delete all parsed statements
    for (auto &kv : parsed) {
        delete kv.second;
    }
    parsed.clear();
    sourceLines.clear();
}

void Program::addSourceLine(int lineNumber, const std::string &line) {
    // When replacing an existing line, delete previous parsed stmt
    if (sourceLines.find(lineNumber) != sourceLines.end()) {
        auto it = parsed.find(lineNumber);
        if (it != parsed.end()) {
            delete it->second;
            parsed.erase(it);
        }
    }
    sourceLines[lineNumber] = line;
}

void Program::removeSourceLine(int lineNumber) {
    auto itSrc = sourceLines.find(lineNumber);
    if (itSrc == sourceLines.end()) return;
    sourceLines.erase(itSrc);
    auto it = parsed.find(lineNumber);
    if (it != parsed.end()) {
        delete it->second;
        parsed.erase(it);
    }
}

std::string Program::getSourceLine(int lineNumber) {
    auto it = sourceLines.find(lineNumber);
    if (it == sourceLines.end()) return "";
    return it->second;
}

void Program::setParsedStatement(int lineNumber, Statement *stmt) {
    if (sourceLines.find(lineNumber) == sourceLines.end()) {
        delete stmt; // avoid leak
        error("LINE NUMBER ERROR");
    }
    auto it = parsed.find(lineNumber);
    if (it != parsed.end()) {
        delete it->second;
    }
    parsed[lineNumber] = stmt;
}

Statement *Program::getParsedStatement(int lineNumber) {
    auto it = parsed.find(lineNumber);
    if (it == parsed.end()) return nullptr;
    return it->second;
}

int Program::getFirstLineNumber() {
    if (sourceLines.empty()) return -1;
    return sourceLines.begin()->first;
}

int Program::getNextLineNumber(int lineNumber) {
    auto it = sourceLines.upper_bound(lineNumber);
    if (it == sourceLines.end()) return -1;
    return it->first;
}
