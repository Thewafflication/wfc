#include "../../src/compiler/lexer.hpp"
#include "../../src/compiler/lower.hpp"
#include "../../src/compiler/parser.hpp"

#include <iostream>
#include <string>
#include <string_view>

namespace {
std::string date_in(const std::string_view source, const std::int64_t year) {
    const auto result = wfc::compiler::tokenize(source, year);
    for (const auto& token : result.tokens) {
        if (token.kind == wfc::compiler::TokenKind::date) {
            return token.text;
        }
    }
    return {};
}
bool saw_caption = false;

bool form_has_member(const std::string_view name) {
    if (name == "caption") {
        saw_caption = true;
        return true;
    }
    return false;
}

bool emits_trace(const wfc::compiler::ir::Program& program) {
    using namespace wfc::compiler::ir;
    for (const auto& function : program.functions) {
        for (const auto& instruction : function.code) {
            if (instruction.op == Opcode::runtime &&
                instruction.target == static_cast<int>(Service::trace_call)) {
                return true;
            }
        }
    }
    return false;
}
}  // namespace

int main() {
    const auto leap = date_in("Print #2/29#", 2024);
    const auto explicit_leap = date_in("Print #2/29/2024#", 2025);
    const auto current = date_in("Print #1/15#", 2025);
    const auto prior = date_in("Print #1/15#", 2024);
    if (leap.empty() || leap != explicit_leap || current.empty() ||
        current == prior || current != date_in("Print #1/15/2025#", 2024)) {
        std::cerr << "The lexer did not use the supplied calendar year\n";
        return 1;
    }

    wfc::compiler::ParseOptions options;
    options.reference_year = 2024;
    const auto parsed = wfc::compiler::parse_module(
        "Sub Main()\nPrint #2/29#\nEnd Sub\n", options);
    if (!parsed.error.empty()) {
        std::cerr << "The parser rejected the injected leap year: "
                  << parsed.error << '\n';
        return 1;
    }
    wfc::compiler::ParseOptions form_options;
    form_options.name = "form1";
    form_options.is_class = true;
    form_options.is_form = true;
    const auto form = wfc::compiler::parse_module(
        "Public wfchost As Variant\n"
        "Public Function WfcGetHost() As Variant\n"
        "WfcGetHost = wfchost\nEnd Function\n"
        "Public Sub Probe()\nCaption = \"test\"\nEnd Sub\n",
        form_options);
    if (!form.error.empty()) {
        std::cerr << form.error << '\n';
        return 1;
    }
    wfc::compiler::LowerOptions lower;
    lower.has_form_member = form_has_member;
    const auto without_trace =
        wfc::compiler::lower_module(parsed.module, {&form.module}, lower);
    lower.trace_calls = true;
    const auto with_trace =
        wfc::compiler::lower_module(parsed.module, {&form.module}, lower);
    if (!without_trace.error.empty() || !with_trace.error.empty() ||
        !saw_caption || emits_trace(without_trace.program) ||
        !emits_trace(with_trace.program)) {
        std::cerr << "The lowerer did not honor injected metadata or tracing: "
                  << without_trace.error << ' ' << with_trace.error << '\n';
        return 1;
    }
    return 0;
}
