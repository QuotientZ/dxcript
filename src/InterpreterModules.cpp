#include "Interpreter.h"
#include "Lexer.h"
#include "Parser.h"

#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <utility>

namespace dx {

namespace {
std::filesystem::path resolveCanonicalPath(const std::filesystem::path& rawPath) {
    std::error_code ec;
    std::filesystem::path resolved = std::filesystem::canonical(rawPath, ec);
    if (!ec) return resolved;
    ec.clear();
    resolved = std::filesystem::weakly_canonical(rawPath, ec);
    return ec ? rawPath.lexically_normal() : resolved;
}
} // namespace

void Interpreter::markLoaded(const std::filesystem::path& filePath) {
    if (filePath.empty()) return;
    visitedModules_.insert(resolveCanonicalPath(filePath).generic_string());
}

void Interpreter::execImport(const ImportStmt& stmt) {
    for (const std::string_view modName : stmt.modules) {
        loadModule(modName, stmt.line, stmt.column);
        if (hasError_) return;
    }
}

void Interpreter::loadModule(std::string_view modName, std::size_t line, std::size_t col) {
    std::error_code ec;
    const std::filesystem::path base = baseDir_.empty() ? std::filesystem::current_path(ec) : baseDir_;
    const std::filesystem::path rawPath = base / (std::string(modName) + ".dx");
    const std::filesystem::path finalPath = resolveCanonicalPath(rawPath);
    const std::string key = finalPath.generic_string();
    if (visitedModules_.contains(key)) return;

    std::error_code dirEc;
    if (std::filesystem::is_directory(finalPath, dirEc)) {
        fail(line, col, "cannot open module '" + std::string(modName) + "' ('" + rawPath.generic_string() + "')");
        return;
    }
    std::ifstream file(finalPath, std::ios::binary);
    if (!file) {
        fail(line, col, "cannot open module '" + std::string(modName) + "' ('" + rawPath.generic_string() + "')");
        return;
    }

    auto mod = std::make_unique<LoadedModule>();
    mod->source.assign(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>()
    );
    if (file.bad()) {
        fail(line, col, "failed to read module '" + std::string(modName) + "'");
        return;
    }

    Lexer lexer(mod->source);
    Parser parser(lexer);
    mod->program = parser.parseProgram();
    if (parser.hasError()) {
        fail(line, col, "in module '" + std::string(modName) + "': " + parser.error());
        return;
    }

    visitedModules_.insert(key);
    const Program* prog = &mod->program;
    modules_.push_back(std::move(mod));

    std::vector<std::vector<Scope>> savedFrames;
    std::vector<Scope> savedGlobalNested;
    if (frames_.size() > 1) {
        savedFrames.assign(
            std::make_move_iterator(frames_.begin() + 1),
            std::make_move_iterator(frames_.end())
        );
        frames_.erase(frames_.begin() + 1, frames_.end());
    }
    if (frames_.front().size() > 1) {
        savedGlobalNested.assign(
            std::make_move_iterator(frames_.front().begin() + 1),
            std::make_move_iterator(frames_.front().end())
        );
        frames_.front().erase(frames_.front().begin() + 1, frames_.front().end());
    }

    const std::size_t savedLoopDepth = loopDepth_;
    const std::filesystem::path savedBaseDir = baseDir_;
    loopDepth_ = 0;
    baseDir_ = finalPath.parent_path();

    execBlock(prog->statements);

    baseDir_ = savedBaseDir;
    loopDepth_ = savedLoopDepth;
    if (!savedGlobalNested.empty()) {
        frames_.front().insert(
            frames_.front().end(),
            std::make_move_iterator(savedGlobalNested.begin()),
            std::make_move_iterator(savedGlobalNested.end())
        );
    }
    if (!savedFrames.empty()) {
        frames_.insert(
            frames_.end(),
            std::make_move_iterator(savedFrames.begin()),
            std::make_move_iterator(savedFrames.end())
        );
    }

    if (hasError_) {
        error_ = std::to_string(line) + ":" + std::to_string(col)
            + ": in module '" + std::string(modName) + "': " + error_;
    }
}

} // namespace dx
