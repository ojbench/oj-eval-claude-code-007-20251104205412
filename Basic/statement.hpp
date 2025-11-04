/*
 * File: statement.h
 * -----------------
 * This file defines the Statement abstract type.  In
 * the finished version, this file will also specify subclasses
 * for each of the statement types.  As you design your own
 * version of this class, you should pay careful attention to
 * the exp.h interface, which is an excellent model for
 * the Statement class hierarchy.
 */
#ifndef _statement_h
#define _statement_h

#include <string>
#include <sstream>
#include "evalstate.hpp"
#include "exp.hpp"
#include "Utils/tokenScanner.hpp"
#include "program.hpp"
#include "parser.hpp"
#include "Utils/error.hpp"
#include "Utils/strlib.hpp"

class Program;

class Statement {
public:
    Statement();
    virtual ~Statement();
    virtual void execute(EvalState &state, Program &program) = 0;
};

// REM: ignore
class RemStatement : public Statement {
public:
    explicit RemStatement(TokenScanner &scanner) {
        // consume rest tokens; nothing stored
        while (scanner.hasMoreTokens()) scanner.nextToken();
    }
    void execute(EvalState &, Program &) override { /* no-op */ }
};

// LET: assignment using parser (expects identifier = expr)
class LetStatement : public Statement {
public:
    explicit LetStatement(TokenScanner &scanner) {
        // Parse as: IDENT "=" expression
        // Build expression tree via parser with '=' at lowest precedence
        // We will store parsed Expression*
        scanner.addOperator("=");
        exp = parseExp(scanner);
    }
    ~LetStatement() override { delete exp; }
    void execute(EvalState &state, Program &) override {
        exp->eval(state);
    }
private:
    Expression *exp = nullptr;
};

// PRINT: evaluate expression and print
class PrintStatement : public Statement {
public:
    explicit PrintStatement(TokenScanner &scanner) {
        exp = parseExp(scanner);
    }
    ~PrintStatement() override { delete exp; }
    void execute(EvalState &state, Program &) override {
        int v = exp->eval(state);
        std::cout << v << std::endl;
    }
private:
    Expression *exp = nullptr;
};

// INPUT: read integer from stdin; on invalid print "? INVALID NUMBER"
class InputStatement : public Statement {
public:
    explicit InputStatement(TokenScanner &scanner) {
        // next token must be variable name (WORD)
        if (!scanner.hasMoreTokens()) error("SYNTAX ERROR");
        var = scanner.nextToken();
        if (scanner.getTokenType(var) != WORD) error("SYNTAX ERROR");
        if (scanner.hasMoreTokens()) error("SYNTAX ERROR");
    }
    void execute(EvalState &state, Program &) override {
        while (true) {
            std::string line;
            if (!std::getline(std::cin, line)) break;
            TokenScanner sc;
            sc.ignoreWhitespace();
            sc.scanNumbers();
            sc.setInput(line);
            if (!sc.hasMoreTokens()) {
                std::cout << "? INVALID NUMBER" << std::endl;
                continue;
            }
            std::string tok = sc.nextToken();
            if (sc.getTokenType(tok) == NUMBER && !sc.hasMoreTokens()) {
                // echo
                std::cout << "? " << tok << std::endl;
                int val = stringToInteger(tok);
                state.setValue(var, val);
                break;
            } else {
                std::cout << "? INVALID NUMBER" << std::endl;
            }
        }
    }
private:
    std::string var;
};

// END: stop program run (handled by setting special state flag)
class EndStatement : public Statement {
public:
    EndStatement(TokenScanner &scanner) {
        if (scanner.hasMoreTokens()) error("SYNTAX ERROR");
    }
    void execute(EvalState &, Program &program) override {
        // Signal end by setting next line to -1 via removing all remaining
        // We will rely on Basic.cpp run loop to stop when encountering END
        // Nothing here; the run loop will detect END using dynamic_cast
    }
};

// GOTO: jump to line number
class GotoStatement : public Statement {
public:
    explicit GotoStatement(TokenScanner &scanner) {
        if (!scanner.hasMoreTokens()) error("SYNTAX ERROR");
        targetToken = scanner.nextToken();
        if (scanner.getTokenType(targetToken) != NUMBER || scanner.hasMoreTokens()) error("SYNTAX ERROR");
        target = stringToInteger(targetToken);
    }
    void execute(EvalState &, Program &program) override {
        // Execution control handled in run loop; here no direct output
    }
    int getTarget() const { return target; }
private:
    std::string targetToken;
    int target = -1;
};

// IF ... THEN line
class IfStatement : public Statement {
public:
    explicit IfStatement(TokenScanner &scanner) {
        // Parse as: <exp1> <op> <exp2> THEN <line>
        // We'll parse exp1 using readE until we consume operator
        // Simplify: read exp via parseExp for "exp1 <op> exp2" then expect THEN and a NUMBER
        // Manually parse:
        // Read exp1
        left = readE(scanner, 2); // up to +,- precedence to stop before relational operator
        if (!scanner.hasMoreTokens()) error("SYNTAX ERROR");
        op = scanner.nextToken();
        if (!(op == "=" || op == ">" || op == "<")) error("SYNTAX ERROR");
        right = readE(scanner, 2);
        if (!scanner.hasMoreTokens()) error("SYNTAX ERROR");
        std::string thenTok = scanner.nextToken();
        if (toUpperCase(thenTok) != "THEN") error("SYNTAX ERROR");
        if (!scanner.hasMoreTokens()) error("SYNTAX ERROR");
        std::string lineTok = scanner.nextToken();
        if (scanner.getTokenType(lineTok) != NUMBER || scanner.hasMoreTokens()) error("SYNTAX ERROR");
        target = stringToInteger(lineTok);
    }
    ~IfStatement() override { delete left; delete right; }
    void execute(EvalState &state, Program &) override {
        int lv = left->eval(state);
        int rv = right->eval(state);
        cond = (op == "=" ? (lv == rv) : (op == ">" ? (lv > rv) : (lv < rv)));
        // run loop will check cond and jump
    }
    bool conditionTrue() const { return cond; }
    int getTarget() const { return target; }
private:
    Expression *left = nullptr;
    Expression *right = nullptr;
    std::string op;
    int target = -1;
    bool cond = false;
};

#endif