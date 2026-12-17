#pragma once

#include "Ast.h"
#include "Value.h"
#include "dxc.h"

#include <cstddef>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace dx {

class Interpreter {
public:
    explicit Interpreter(std::filesystem::path baseDir = {}) : baseDir_(std::move(baseDir)) {
        frames_.emplace_back().emplace_back();
    }

    void setHostContext(dx_context* ctx) noexcept { hostCtx_ = ctx; }
    void setNativeError(std::string_view message) { nativeError_.assign(message); }
    void registerNative(std::string name, dx_native_fn fn, void* userData);
    void markLoaded(const std::filesystem::path& filePath);
    bool execute(const Program& program) { execBlock(program.statements); return !hasError_; }
    bool evalSource(std::string source);
    bool runFile(const std::filesystem::path& filePath);
    void reset();

    bool hasError() const noexcept { return hasError_; }
    const std::string& error() const noexcept { return error_; }

private:
    using Scope = std::unordered_map<std::string_view, Value>;

    struct LoadedModule {
        std::string source;
        Program program;
    };

    struct NativeEntry {
        dx_native_fn fn = nullptr;
        void* userData = nullptr;
    };

    void execBlock(const std::vector<StmtPtr>& stmts);
    void execScopedBlock(const std::vector<StmtPtr>& stmts) { frames_.back().emplace_back(); execBlock(stmts); frames_.back().pop_back(); }
    void execStmt(const Stmt& stmt);
    void execImport(const ImportStmt& stmt);
    void loadModule(std::string_view modName, std::size_t line, std::size_t col);
    void execAssign(const AssignStmt& stmt);
    void execLoopRepeat(const LoopRepeatStmt& stmt);
    void execLoopRange(const LoopRangeStmt& stmt);
    void execWhile(const WhileStmt& stmt);
    void execIf(const IfStmt& stmt);
    void execReturn(const ReturnStmt& stmt);
    void execBreak(const BreakStmt& stmt);
    void execContinue(const ContinueStmt& stmt);

    Value evalExpr(const Expr& expr);
    Value evalUnary(const UnaryExpr& expr);
    Value evalBinary(const BinaryExpr& expr);
    bool evalBuiltin(std::string_view name, const CallExpr& expr, Value& out);
    Value evalNativeCall(std::string_view name, const NativeEntry& entry, const CallExpr& expr);
    Value evalCall(const CallExpr& expr);
    Value evalMemberCall(const MemberCallExpr& expr);

    Value* findVar(std::string_view name) noexcept;
    Value fail(std::size_t line, std::size_t col, const std::string& message);

    static bool matchesType(TypeKind expected, const Value& val) noexcept;
    static std::string unescapeString(std::string_view raw);

    std::filesystem::path baseDir_;
    std::vector<std::unique_ptr<LoadedModule>> modules_;
    std::unordered_set<std::string> visitedModules_;
    std::vector<std::vector<Scope>> frames_;
    std::unordered_map<std::string_view, const FuncDeclStmt*> functions_;
    std::unordered_map<std::string, NativeEntry> nativeFunctions_;
    dx_context* hostCtx_ = nullptr;
    std::size_t loopDepth_ = 0;
    bool breaking_ = false;
    bool continuing_ = false;
    bool returning_ = false;
    Value returnValue_;
    bool hasError_ = false;
    std::string error_;
    std::string nativeError_;
};

} // namespace dx
