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

static bool g_shouldQuit = false;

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
            if (g_shouldQuit) break;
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
        if (!scanner.hasMoreTokens()) {
            program.removeSourceLine(stringToInteger(first));
            return;
        }
        program.addSourceLine(stringToInteger(first), line);
        // parse statement from the portion after first space
        TokenScanner sc2;
        sc2.ignoreWhitespace();
        sc2.scanNumbers();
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
            program.removeSourceLine(stringToInteger(first));
            return;
        }
        std::string token = toUpperCase(sc2.nextToken());
        sc2.saveToken(token);
        Statement *stmt = nullptr;
        if (token == "REM") {
            sc2.nextToken();
            stmt = new RemStatement(sc2);
        } else if (token == "LET") {
            sc2.nextToken();
            TokenScanner s3; s3.ignoreWhitespace(); s3.scanNumbers();
            std::string stmtStr = sc2.getPosition() >= 0 ? line.substr(line.find(token) + token.size()) : "";
            s3.setInput(stmtStr);
            stmt = new LetStatement(s3);
        } else if (token == "PRINT") {
            sc2.nextToken();
            stmt = new PrintStatement(sc2);
        } else if (token == "INPUT") {
            sc2.nextToken();
            stmt = new InputStatement(sc2);
        } else if (token == "END") {
            sc2.nextToken();
            stmt = new EndStatement(sc2);
        } else if (token == "GOTO") {
            sc2.nextToken();
            stmt = new GotoStatement(sc2);
        } else if (token == "IF") {
            sc2.nextToken();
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
        return;
    } else if (cmd == "LET") {
        std::string rest; size_t p = line.find(first);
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
        return;
    } else if (cmd == "GOTO") {
        TokenScanner sc; sc.ignoreWhitespace(); sc.scanNumbers();
        std::string rest; size_t p = line.find(first);
        rest = (p == std::string::npos) ? "" : line.substr(p + first.size());
        sc.setInput(rest);
        GotoStatement stmt(sc);
        int target = stmt.getTarget();
        if (program.getSourceLine(target).empty()) error("LINE NUMBER ERROR");
    } else if (cmd == "IF") {
        error("SYNTAX ERROR");
    } else if (cmd == "RUN") {
        int pc = program.getFirstLineNumber();
        while (pc != -1) {
            Statement *s = program.getParsedStatement(pc);
            if (s == nullptr) {
                std::string src = program.getSourceLine(pc);
                TokenScanner sc0; sc0.ignoreWhitespace(); sc0.scanNumbers(); sc0.setInput(src);
                std::string lnTok = sc0.nextToken();
                std::string rest = src.substr(src.find(lnTok) + lnTok.size() + 1);
                TokenScanner sc; sc.ignoreWhitespace(); sc.scanNumbers(); sc.setInput(rest);
                std::string kw = toUpperCase(sc.nextToken());
                sc.saveToken(kw);
                if (kw == "REM") { sc.nextToken(); s = new RemStatement(sc); }
                else if (kw == "LET") { sc.nextToken(); s = new LetStatement(sc); }
                else if (kw == "PRINT") { sc.nextToken(); s = new PrintStatement(sc); }
                else if (kw == "INPUT") { sc.nextToken(); s = new InputStatement(sc); }
                else if (kw == "END") { sc.nextToken(); s = new EndStatement(sc); }
                else if (kw == "GOTO") { sc.nextToken(); s = new GotoStatement(sc); }
                else if (kw == "IF") { sc.nextToken(); s = new IfStatement(sc); }
                else error("SYNTAX ERROR");
                program.setParsedStatement(pc, s);
            }
            if (auto es = dynamic_cast<EndStatement*>(s)) {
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
        int ln = program.getFirstLineNumber();
        while (ln != -1) {
            std::cout << program.getSourceLine(ln) << std::endl;
            ln = program.getNextLineNumber(ln);
        }
    } else if (cmd == "CLEAR") {
        program.clear();
        state.Clear();
    } else if (cmd == "QUIT") {
        g_shouldQuit = true;
    } else if (cmd == "HELP") {
        return;
    } else {
        error("SYNTAX ERROR");
    }
}
