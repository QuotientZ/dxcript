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
    {TokenType::Star, BinaryOp::Mul, 6}, {TokenType::Slash, BinaryOp::Div, 6},
    {TokenType::Percent, BinaryOp::Mod, 6}
};
} // namespace

ExprPtr Parser::parseBinary(int minPrec) {
    ExprPtr lhs = parseUnary();
    while (!hasError_ && lhs) {
        BinaryOp op = BinaryOp::Add;
        int prec = 0;
        for (const auto& e : kBinOps) {
            if (e.tok == current_.type) {
                op = e.op;
                prec = e.prec;
                break;
            }
        }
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
        } else {
            break;
        }
    }
    return expr;
}

ExprPtr Parser::parsePrimary() {
    const Token tok = current_;
    if (tok.type == TokenType::IntLiteral) {
        advance();
        return std::make_unique<IntExpr>(tok.lexeme, tok.line, tok.column);
    }
    if (tok.type == TokenType::StringLiteral) {
        advance();
        return std::make_unique<StringExpr>(tok.lexeme, tok.line, tok.column);
    }
    if (tok.type == TokenType::KwTrue || tok.type == TokenType::KwFalse) {
        advance();
        return std::make_unique<BoolExpr>(tok.type == TokenType::KwTrue, tok.line, tok.column);
    }
    if (tok.type == TokenType::Identifier) {
        advance();
        return std::make_unique<IdentExpr>(tok.lexeme, tok.line, tok.column);
    }
    if ((tok.type == TokenType::KwStr || tok.type == TokenType::KwInt) && checkNext(TokenType::LParen)) {
        advance();
        return std::make_unique<IdentExpr>(tok.lexeme, tok.line, tok.column);
    }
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
