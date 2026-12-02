#include <stdio.h>
#include <stdlib.h>

#include "compiler/lexer.hpp"
#include "compiler/lower.hpp"
#include "compiler/native_image.hpp"
#include "compiler/parser.hpp"

extern "C" void __main();

extern "C" void wcrt_cpp_entry()
{
    __main();
    namespace compiler = wfc::compiler;
    const auto date = compiler::tokenize("#3/14/2024#");
    if (!date.error.empty() || date.tokens.empty() ||
        date.tokens.front().kind != compiler::TokenKind::date ||
        date.tokens.front().text != "45365") exit(1);

    const auto module = compiler::parse_module("Public Sub Main()\nPrint 42\nEnd Sub\n");
    if (!module.error.empty() || module.module.procedures.size() != 1) exit(2);
    const auto lowered = compiler::lower_module(module.module);
    if (!lowered.error.empty() || lowered.program.entry < 0) exit(3);
    const auto code = compiler::generate_arm64(lowered.program);
    if (!code.error.empty() || code.image.architecture != compiler::Architecture::arm64 ||
        code.image.entry >= code.image.bytes.size()) exit(4);
    if (puts("WFC ARM64 compiler probe passed") < 0) exit(5);
    exit(0);
}
