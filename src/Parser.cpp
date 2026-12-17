#include "Parser.h"

#include <utility>

namespace dx {

namespace {
constexpr struct BinOp { TokenType tok; BinaryOp op; int prec; } kBinOps[] = {
    {TokenType::PipePipe, BinaryOp::Or, 1}, {TokenType::AmpAmp, BinaryOp::And, 2},
    {TokenType::EqualEqual, BinaryOp::Eq, 3}, {TokenType::BangEqual, BinaryOp::Ne, 3},
    {TokenType::Less, BinaryOp::Lt, 4}, {TokenType::LessEqual, BinaryOp::Le, 4},
    {TokenType::Greater, BinaryOp::Gt, 4}, {TokenType::GreaterEqual, BinaryOp::Ge, 4},
    {TokenType::Plus, BinaryOp::Add, 5}, {TokenType::Minus, BinaryOp::Sub, 5},
    {TokenType::Star, BinaryOp::Mul, 6}, {TokenType::Slash, BinaryOp::Div, 6}, {TokenType::Percent, BinaryOp::Mod, 6}
};
} // namespace

Parser::Parser(Lexer& lexer) : lexer_(lexer) {
    current_ = lexer_.nextToken();
    if (current_.type == TokenType::Invalid) currentLexErr_ = lexer_.lastError();
    next_ = lexer_.nextToken();
    if (next_.type == TokenType::Invalid) nextLexErr_ = lexer_.lastError();
}

Token Parser::advance() {
    Token prev = current_;
    current_ = next_;
    currentLexErr_ = std::move(nextLexErr_);
    nextLexErr_.clear();
    if (current_.type != TokenType::EndOfFile) {
        next_ = lexer_.nextToken();
        if (next_.type == TokenType::Invalid) nextLexErr_ = lexer_.lastError();
    }
    return prev;
}

void Parser::setError(const Token& tok, const std::string& message) {
    if (hasError_) return;
    hasError_ = true;
    error_ = (tok.type == TokenType::Invalid && !currentLexErr_.empty()) ? currentLexErr_
        : std::to_string(tok.line) + ":" + std::to_string(tok.column) + ": " + message;
}

Token Parser::expect(TokenType type, const char* expectedDesc) {
    if (check(type)) return advance();
    setError(current_, std::string("expected ") + expectedDesc + ", found " + tokenTypeName(current_.type));
    return current_;
}

Program Parser::parseProgram() {
    Program prog;
    while (!hasError_ && !check(TokenType::EndOfFile))
        if (StmtPtr stmt = parseStatement()) prog.statements.push_back(std::move(stmt));
    return prog;
}

StmtPtr Parser::parseStatement() {
    if (check(TokenType::Invalid)) { setError(current_, "invalid token"); return nullptr; }
    if (check(TokenType::KwUtil)) return parseImport();
    if (check(TokenType::KwStr) || check(TokenType::KwInt)) return parseVarDecl();
    if (check(TokenType::KwLoop)) return parseLoop();
    if (check(TokenType::KwFunc)) return parseFuncDecl();
    if (check(TokenType::KwIf)) return parseIf();
    if (check(TokenType::KwReturn)) return parseReturn();
    if (check(TokenType::Identifier) && checkNext(TokenType::Equal)) return parseAssign();
    return parseExprStmt();
}

StmtPtr Parser::parseImport() {
    const Token kw = expect(TokenType::KwUtil, "'util'");
    expect(TokenType::LBracket, "'['");
    std::vector<std::string_view> modules;
    while (!hasError_ && !check(TokenType::RBracket) && !check(TokenType::EndOfFile)) {
        const Token mod = expect(TokenType::Identifier, "module identifier");
        if (!hasError_) modules.push_back(mod.lexeme);
    }
    expect(TokenType::RBracket, "']'");
    return hasError_ ? nullptr : std::make_unique<ImportStmt>(std::move(modules), kw.line, kw.column);
}

bool Parser::parseType(TypeKind& outType) {
    if (match(TokenType::KwStr)) { outType = TypeKind::Str; return true; }
    if (match(TokenType::KwInt)) { outType = TypeKind::Int; return true; }
    setError(current_, "expected type ('str' or 'int')");
    return false;
}

StmtPtr Parser::parseVarDecl() {
    const Token start = current_;
    TypeKind type = TypeKind::Str;
    if (!parseType(type)) return nullptr;
    const Token name = expect(TokenType::Identifier, "variable name");
    ExprPtr init = nullptr;
    if (!hasError_ && match(TokenType::Equal)) init = parseExpr();
    expect(TokenType::Semicolon, "';'");
    return hasError_ ? nullptr : std::make_unique<VarDeclStmt>(type, name.lexeme, std::move(init), start.line, start.column);
}


StmtPtr Parser::parseAssign() {
    const Token name = expect(TokenType::Identifier, "identifier");
    expect(TokenType::Equal, "'='");
    ExprPtr val = parseExpr();
    expect(TokenType::Semicolon, "';'");
    return hasError_ ? nullptr : std::make_unique<AssignStmt>(name.lexeme, std::move(val), name.line, name.column);
}

StmtPtr Parser::parseLoop() {
    const Token kw = expect(TokenType::KwLoop, "'loop'");
    if (check(TokenType::Identifier) && checkNext(TokenType::Colon)) {
        const Token var = advance(); advance();
        ExprPtr start = parseExpr();
        expect(TokenType::KwTo, "'to'");
        ExprPtr end = parseExpr();
        std::vector<StmtPtr> body = parseBlock();
        return hasError_ ? nullptr : std::make_unique<LoopRangeStmt>(var.lexeme, std::move(start), std::move(end), std::move(body), kw.line, kw.column);
    }
    ExprPtr count = parseExpr();
    std::vector<StmtPtr> body = parseBlock();
    return hasError_ ? nullptr : std::make_unique<LoopRepeatStmt>(std::move(count), std::move(body), kw.line, kw.column);
}

StmtPtr Parser::parseFuncDecl() {
    const Token kw = expect(TokenType::KwFunc, "'func'");
    const Token name = expect(TokenType::Identifier, "function name");
    expect(TokenType::LParen, "'('");
    std::vector<Param> params = parseParamList();
    expect(TokenType::RParen, "')'");
    std::vector<StmtPtr> body = parseBlock();
    return hasError_ ? nullptr : std::make_unique<FuncDeclStmt>(name.lexeme, std::move(params), std::move(body), kw.line, kw.column);
}

StmtPtr Parser::parseIf() {
    const Token kw = expect(TokenType::KwIf, "'if'");
    expect(TokenType::LParen, "'('");
    ExprPtr cond = parseExpr();
    expect(TokenType::RParen, "')'");
    std::vector<StmtPtr> thenBranch = parseBlock(), elseBranch;
    bool hasElse = false;
    if (!hasError_ && match(TokenType::KwElse)) {
        hasElse = true;
        if (check(TokenType::LBracket)) elseBranch = parseBlock();
        else if (StmtPtr single = parseStatement()) elseBranch.push_back(std::move(single));
    }
    return hasError_ ? nullptr : std::make_unique<IfStmt>(std::move(cond), std::move(thenBranch), std::move(elseBranch), hasElse, kw.line, kw.column);
}

StmtPtr Parser::parseReturn() {
    const Token kw = expect(TokenType::KwReturn, "'return'");
    ExprPtr val = parseExpr();
    expect(TokenType::Semicolon, "';'");
    return hasError_ ? nullptr : std::make_unique<ReturnStmt>(std::move(val), kw.line, kw.column);
}

StmtPtr Parser::parseExprStmt() {
    const Token start = current_;
    ExprPtr expr = parseExpr();
    expect(TokenType::Semicolon, "';'");
    return hasError_ ? nullptr : std::make_unique<ExprStmt>(std::move(expr), start.line, start.column);
}

std::vector<StmtPtr> Parser::parseBlock() {
    std::vector<StmtPtr> stmts;
    expect(TokenType::LBracket, "'['");
    while (!hasError_ && !check(TokenType::RBracket) && !check(TokenType::EndOfFile))
        if (StmtPtr stmt = parseStatement()) stmts.push_back(std::move(stmt));
    expect(TokenType::RBracket, "']'");
    return stmts;
}

std::vector<Param> Parser::parseParamList() {
    std::vector<Param> params;
    if (hasError_ || check(TokenType::RParen)) return params;
    do {
        const Token start = current_;
        TypeKind type = TypeKind::Str;
        if (!parseType(type)) break;
        const Token name = expect(TokenType::Identifier, "parameter name");
        if (!hasError_) params.push_back(Param{type, name.lexeme, start.line, start.column});
    } while (!hasError_ && match(TokenType::Comma));
    return params;
}

std::vector<ExprPtr> Parser::parseArgList() {
    std::vector<ExprPtr> args;
    if (hasError_ || check(TokenType::RParen)) return args;
    do if (ExprPtr arg = parseExpr()) args.push_back(std::move(arg));
    while (!hasError_ && match(TokenType::Comma));
    return args;
}

ExprPtr Parser::parseBinary(int minPrec) {
    ExprPtr lhs = parseUnary();
    while (!hasError_ && lhs) {
        BinaryOp op = BinaryOp::Add; int prec = 0;
        for (const auto& e : kBinOps) { if (e.tok == current_.type) { op = e.op; prec = e.prec; break; } }
        if (prec < minPrec) break;
        const Token opTok = advance();
        ExprPtr rhs = parseBinary(prec + 1);
        if (hasError_ || !rhs) return nullptr;
        lhs = std::make_unique<BinaryExpr>(op, std::move(lhs), std::move(rhs), opTok.line, opTok.column);
    }
    return lhs;
}

ExprPtr Parser::parseUnary() {
    if (check(TokenType::Bang) || check(TokenType::Minus)) {
        const Token opTok = advance();
        const UnaryOp op = (opTok.type == TokenType::Bang) ? UnaryOp::Not : UnaryOp::Neg;
        ExprPtr operand = parseUnary();
        return hasError_ ? nullptr : std::make_unique<UnaryExpr>(op, std::move(operand), opTok.line, opTok.column);
    }
    return parsePostfix();
}

ExprPtr Parser::parsePostfix() {
    ExprPtr expr = parsePrimary();
    while (!hasError_ && expr) {
        const std::size_t l = expr->line, c = expr->column;
        if (match(TokenType::Dot)) {
            const Token method = expect(TokenType::Identifier, "member name");
            expect(TokenType::LParen, "'('");
            std::vector<ExprPtr> args = parseArgList();
            expect(TokenType::RParen, "')'");
            if (hasError_) return nullptr;
            expr = std::make_unique<MemberCallExpr>(std::move(expr), method.lexeme, std::move(args), l, c);
        } else if (match(TokenType::LParen)) {
            std::vector<ExprPtr> args = parseArgList();
            expect(TokenType::RParen, "')'");
            if (hasError_) return nullptr;
            expr = std::make_unique<CallExpr>(std::move(expr), std::move(args), l, c);
        } else break;
    }
    return expr;
}

ExprPtr Parser::parsePrimary() {
    const Token tok = current_;
    if (tok.type == TokenType::IntLiteral) { advance(); return std::make_unique<IntExpr>(tok.lexeme, tok.line, tok.column); }
    if (tok.type == TokenType::StringLiteral) { advance(); return std::make_unique<StringExpr>(tok.lexeme, tok.line, tok.column); }
    if (tok.type == TokenType::Identifier) { advance(); return std::make_unique<IdentExpr>(tok.lexeme, tok.line, tok.column); }
    if (tok.type == TokenType::LParen) {
        advance();
        ExprPtr inner = parseExpr();
        if (!hasError_) expect(TokenType::RParen, "')'");
        return hasError_ ? nullptr : std::move(inner);
    }
    setError(tok, std::string("expected expression, found ") + tokenTypeName(tok.type));
    return nullptr;
}

} // namespace dx
