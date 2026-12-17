#pragma once

#include "Ast.h"
#include "Lexer.h"

#include <string>
#include <vector>

namespace dx {

class Parser {
public:
    explicit Parser(Lexer& lexer);

    Program parseProgram();

    bool hasError() const noexcept { return hasError_; }
    const std::string& error() const noexcept { return error_; }

private:
    bool check(TokenType type) const noexcept { return current_.type == type; }
    bool checkNext(TokenType type) const noexcept { return next_.type == type; }
    Token advance();
    bool match(TokenType type) { if (!check(type)) return false; advance(); return true; }
    Token expect(TokenType type, const char* expectedDesc);
    void setError(const Token& tok, const std::string& message);

    StmtPtr parseStatement();
    StmtPtr parseImport();
    StmtPtr parseVarDecl();
    StmtPtr parseAssign();
    StmtPtr parseLoop();
    StmtPtr parseWhile();
    StmtPtr parseFuncDecl();
    StmtPtr parseIf();
    StmtPtr parseReturn();
    StmtPtr parseBreak();
    StmtPtr parseContinue();
    StmtPtr parseExprStmt();

    std::vector<StmtPtr> parseBlock();
    std::vector<Param> parseParamList();
    std::vector<ExprPtr> parseArgList();
    bool parseType(TypeKind& outType);

    ExprPtr parseExpr() { return parseBinary(1); }
    ExprPtr parseBinary(int minPrec);
    ExprPtr parseUnary();
    ExprPtr parsePostfix();
    ExprPtr parsePrimary();

    Lexer& lexer_;
    Token current_;
    Token next_;
    std::string currentLexErr_;
    std::string nextLexErr_;
    bool hasError_ = false;
    std::string error_;
};

} // namespace dx
