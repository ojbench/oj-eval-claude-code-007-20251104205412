/*
 * File: Basic.cpp
 * ---------------
 * This file is the starter project for the BASIC interpreter.
 */

#include <cctype>
#include <iostream>
#include <string>
#include "exp.hpp"
#include "parser.hpp"
#include "program.hpp"
#include "Utils/error.hpp"
#include "Utils/tokenScanner.hpp"
#include "Utils/strlib.hpp"
#include "statement.hpp"

/* Function prototypes */
void processLine(std::string line, Program &program, EvalState &state);

static bool isNumberToken(const std::string &s) {
    if (s.empty()) return false;
    for (char c : s) if (!std::isdigit((unsigned char)c)) return false;
    return true;
}

/* Main program */
int main() {
    EvalState state;
    Program program;
    while (true) {
        try {
            std::string input;
            if (!std::getline(std::cin, input)) break;
            if (input.empty()) continue;
            processLine(input, program, state);
        } catch (ErrorException &ex) {
            std::cout << ex.getMessage() << std::endl;
        }
    }
    return 0;
}

void processLine(std::string line, Program &program, EvalState &state) {
    TokenScanner scanner;
    scanner.ignoreWhitespace();
    scanner.scanNumbers();
    scanner.setInput(line);

    if (!scanner.hasMoreTokens()) return;
    std::string first = scanner.nextToken();
    TokenType t1 = scanner.getTokenType(first);

    if (t1 == NUMBER) {
        // program line
        // keep original text to preserve leading zeros in LIST
        if (!scanner.hasMoreTokens()) {
            // deletion
            program.removeSourceLine(stringToInteger(first));
            return;
        }
        std::string rest = line.substr(line.find_first_not_of(" \t"));
        // store original line text (as-is)
        program.addSourceLine(stringToInteger(first), line);
        // parse statement from the portion after first space
        // Re-scan to skip the line number token and one space
        TokenScanner sc2;
        sc2.ignoreWhitespace();
        sc2.scanNumbers();
        // Build remainder string
        size_t pos = line.find(first);
        if (pos != std::string::npos) {
            size_t after = pos + first.size();
            if (after < line.size() && line[after] == ' ') after++;
            std::string stmtStr = line.substr(after);
            sc2.setInput(stmtStr);
        } else {
            sc2.setInput("");
        }
        if (!sc2.hasMoreTokens()) {
            // empty after line number -> deletion was already handled above, but here treat as removal
            program.removeSourceLine(stringToInteger(first));
            return;
        }
        std::string kw = toUpperCase(sc2.nextToken());
        sc2.saveToken(kw);
        Statement *stmt = nullptr;
        // parse by keyword
        std::string token = toUpperCase(sc2.nextToken());
        if (token == "REM") {
            stmt = new RemStatement(sc2);
        } else if (token == "LET") {
            // For LET parsing, remove the LET token and parse remaining as assignment
            TokenScanner s3;
            s3.ignoreWhitespace(); s3.scanNumbers();
            std::string stmtStr = sc2.getPosition() >= 0 ? line.substr(line.find(kw) + kw.size()) : "";
            // Fallback: reconstruct from tokens
            s3.setInput(stmtStr);
            stmt = new LetStatement(s3);
        } else if (token == "PRINT") {
            stmt = new PrintStatement(sc2);
        } else if (token == "INPUT") {
            stmt = new InputStatement(sc2);
        } else if (token == "END") {
            stmt = new EndStatement(sc2);
        } else if (token == "GOTO") {
            stmt = new GotoStatement(sc2);
        } else if (token == "IF") {
            stmt = new IfStatement(sc2);
        } else {
            error("SYNTAX ERROR");
        }
        program.setParsedStatement(stringToInteger(first), stmt);
        return;
    }

    // Immediate commands
    std::string cmd = toUpperCase(first);
    if (cmd == "REM") {
        // ignore rest
        return;
    } else if (cmd == "LET") {
        // parse assignment after LET
        std::string rest;
        size_t p = line.find(first);
        rest = (p == std::string::npos) ? "" : line.substr(p + first.size());
        TokenScanner sc; sc.ignoreWhitespace(); sc.scanNumbers(); sc.setInput(rest);
        LetStatement stmt(sc);
        stmt.execute(state, program);
    } else if (cmd == "PRINT") {
        std::string rest; size_t p = line.find(first);
        rest = (p == std::string::npos) ? "" : line.substr(p + first.size());
        TokenScanner sc; sc.ignoreWhitespace(); sc.scanNumbers(); sc.setInput(rest);
        PrintStatement stmt(sc);
        stmt.execute(state, program);
    } else if (cmd == "INPUT") {
        std::string rest; size_t p = line.find(first);
        rest = (p == std::string::npos) ? "" : line.substr(p + first.size());
        TokenScanner sc; sc.ignoreWhitespace(); sc.scanNumbers(); sc.setInput(rest);
        InputStatement stmt(sc);
        stmt.execute(state, program);
    } else if (cmd == "END") {
        // in immediate mode, END does nothing (ignored)
        return;
    } else if (cmd == "GOTO") {
        // immediate GOTO is undefined; follow reference: print LINE NUMBER ERROR if target not exist? ref shows invalid
        // We'll match reference by reporting LINE NUMBER ERROR when not running
        TokenScanner sc; sc.ignoreWhitespace(); sc.scanNumbers();
        std::string rest; size_t p = line.find(first);
        rest = (p == std::string::npos) ? "" : line.substr(p + first.size());
        sc.setInput(rest);
        GotoStatement stmt(sc);
        int target = stmt.getTarget();
        if (program.getSourceLine(target).empty()) error("LINE NUMBER ERROR");
        // Otherwise do nothing in immediate mode
    } else if (cmd == "IF") {
        // Immediate IF is syntax error as per demo
        error("SYNTAX ERROR");
    } else if (cmd == "RUN") {
        // execute from first line
        int pc = program.getFirstLineNumber();
        while (pc != -1) {
            Statement *s = program.getParsedStatement(pc);
            if (s == nullptr) {
                // need to parse on the fly if not parsed
                std::string src = program.getSourceLine(pc);
                // extract after line number
                TokenScanner sc0; sc0.ignoreWhitespace(); sc0.scanNumbers(); sc0.setInput(src);
                std::string lnTok = sc0.nextToken();
                std::string rest = src.substr(src.find(lnTok) + lnTok.size() + 1);
                TokenScanner sc; sc.ignoreWhitespace(); sc.scanNumbers(); sc.setInput(rest);
                std::string kw = toUpperCase(sc.nextToken());
                sc.saveToken(kw);
                if (kw == "REM") s = new RemStatement(sc);
                else if (kw == "LET") {
                    TokenScanner s3; s3.ignoreWhitespace(); s3.scanNumbers();
                    std::string stmtStr = rest.substr(3); // after "LET"
                    s3.setInput(stmtStr);
                    s = new LetStatement(s3);
                } else if (kw == "PRINT") s = new PrintStatement(sc);
                else if (kw == "INPUT") s = new InputStatement(sc);
                else if (kw == "END") s = new EndStatement(sc);
                else if (kw == "GOTO") s = new GotoStatement(sc);
                else if (kw == "IF") s = new IfStatement(sc);
                else error("SYNTAX ERROR");
                program.setParsedStatement(pc, s);
            }
            // Execute
            // Determine type using dynamic_cast
            if (auto es = dynamic_cast<EndStatement*>(s)) {
                // END terminates program
                (void)es;
                break;
            } else if (auto gs = dynamic_cast<GotoStatement*>(s)) {
                int target = gs->getTarget();
                if (program.getSourceLine(target).empty()) error("LINE NUMBER ERROR");
                pc = target;
                continue;
            } else if (auto is = dynamic_cast<IfStatement*>(s)) {
                is->execute(state, program);
                if (is->conditionTrue()) {
                    int target = is->getTarget();
                    if (program.getSourceLine(target).empty()) error("LINE NUMBER ERROR");
                    pc = target;
                } else {
                    pc = program.getNextLineNumber(pc);
                }
                continue;
            } else if (auto ins = dynamic_cast<InputStatement*>(s)) {
                ins->execute(state, program);
                pc = program.getNextLineNumber(pc);
                continue;
            } else {
                s->execute(state, program);
                pc = program.getNextLineNumber(pc);
            }
        }
    } else if (cmd == "LIST") {
        // print stored program lines in ascending order preserving original text
        int ln = program.getFirstLineNumber();
        while (ln != -1) {
            std::cout << program.getSourceLine(ln) << std::endl;
            ln = program.getNextLineNumber(ln);
        }
    } else if (cmd == "CLEAR") {
        program.clear();
        state.Clear();
    } else if (cmd == "QUIT") {
        std::exit(0);
    } else if (cmd == "HELP") {
        // optional: no-op
        return;
    } else {
        // Treat as expression? Not in this assignment; error
        error("SYNTAX ERROR");
    }
}
