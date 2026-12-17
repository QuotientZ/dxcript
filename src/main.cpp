#include "Interpreter.h"
#include "Parser.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: dxc <file.dx>\n";
        return 1;
    }

    std::ifstream file(argv[1], std::ios::binary);
    if (!file) {
        std::cerr << "Error: could not open file '" << argv[1] << "'\n";
        return 1;
    }

    const std::string source(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>()
    );
    if (file.bad()) {
        std::cerr << "Error: failed while reading file '" << argv[1] << "'\n";
        return 1;
    }

    dx::Lexer lexer(source);
    dx::Parser parser(lexer);
    const dx::Program program = parser.parseProgram();
    if (parser.hasError()) {
        std::cerr << "Parse error: " << parser.error() << '\n';
        return 1;
    }

    std::error_code ec;
    const std::filesystem::path rawScriptPath(argv[1]);
    const std::filesystem::path canonScript = std::filesystem::weakly_canonical(rawScriptPath, ec);
    const std::filesystem::path scriptPath = ec ? rawScriptPath : canonScript;
    std::filesystem::path baseDir = scriptPath.parent_path();
    if (baseDir.empty()) {
        std::error_code cwdEc;
        baseDir = std::filesystem::current_path(cwdEc);
    }

    dx::Interpreter interpreter(baseDir);
    interpreter.markLoaded(scriptPath);
    if (!interpreter.execute(program)) {
        std::cerr << "Runtime error: " << interpreter.error() << '\n';
        return 1;
    }

    return 0;
}
