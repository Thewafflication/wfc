// Debug information of native programs (ADR-0013, phase 2): the line tables
// the x64 back end records for each generated function.
#include <algorithm>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include "../src/compiler/compile.hpp"

namespace {

int failures = 0;

void expect(const bool condition, const std::string& what) {
    if (!condition) {
        std::cerr << "FAILED: " << what << '\n';
        ++failures;
    }
}

const wfc::compiler::ImageFunction* find(
    const wfc::compiler::NativeImage& image, const std::string_view name) {
    const auto found =
        std::find_if(image.functions.begin(), image.functions.end(),
                     [&](const wfc::compiler::ImageFunction& item) {
                         return item.spelling == name;
                     });
    return found == image.functions.end() ? nullptr : &*found;
}

// The line a code offset of a function belongs to.
std::uint32_t line_at(const wfc::compiler::ImageFunction& function,
                      const std::size_t offset) {
    std::uint32_t line = 0;
    for (const auto& entry : function.lines) {
        if (function.start + entry.offset <= offset) {
            line = entry.line;
        }
    }
    return line;
}

void test_line_tables() {
    constexpr std::string_view source =
        "Option Explicit\n"                          // 1
        "\n"                                         // 2
        "Sub Main()\n"                               // 3
        "    Dim total As Long\n"                    // 4
        "    total = Twice(4)\n"                     // 5
        "    If total > 5 Then\n"                    // 6
        "        total = total + 1\n"                // 7
        "    End If\n"                               // 8
        "    Print total\n"                          // 9
        "End Sub\n"                                  // 10
        "\n"                                         // 11
        "Function Twice(ByVal n As Long) As Long\n"  // 12
        "    Twice = n * 2\n"                        // 13
        "End Function\n";                            // 14
    const auto result =
        wfc::compiler::compile_source(source, wfc::compiler::Architecture::x64);
    expect(result.error.empty(), "compiles: " + result.error);
    if (!result.error.empty()) {
        return;
    }
    const auto& image = result.image;
    const auto* main = find(image, "Main");
    const auto* twice = find(image, "Twice");
    expect(main != nullptr && twice != nullptr, "Main and Twice recorded");
    if (main == nullptr || twice == nullptr) {
        return;
    }
    expect(main->module.empty() && twice->module.empty(),
           "standard-module procedures have no class");
    expect(main->start < main->end && main->end <= image.bytes.size(),
           "Main's code range lies in the image");
    expect(!main->lines.empty() && main->lines.front().offset == 0 &&
               main->lines.front().line == 3,
           "Main starts on its header line");
    std::vector<std::uint32_t> lines;
    for (const auto& entry : main->lines) {
        lines.push_back(entry.line);
    }
    for (const std::uint32_t wanted : {5U, 6U, 7U, 9U}) {
        expect(std::find(lines.begin(), lines.end(), wanted) != lines.end(),
               "Main has code for line " + std::to_string(wanted));
    }
    for (std::size_t i = 1; i < main->lines.size(); ++i) {
        expect(main->lines[i].offset > main->lines[i - 1].offset,
               "line entries go forward");
        expect(main->start + main->lines[i].offset < main->end,
               "line entries lie inside the function");
    }
    expect(line_at(*twice, twice->start) == 12, "Twice starts at line 12");
    expect(std::any_of(twice->lines.begin(), twice->lines.end(),
                       [](const auto& entry) { return entry.line == 13; }),
           "Twice has code for line 13");
}

void test_class_methods() {
    constexpr std::string_view module =
        "Sub Main()\n"
        "    Dim c As New Counter\n"
        "    c.Bump\n"
        "End Sub\n";
    const std::vector<wfc::compiler::ClassSource> classes{
        {"Counter",
         "Private total As Long\n"  // 1
         "Public Sub Bump()\n"      // 2
         "    total = total + 1\n"  // 3
         "End Sub\n",               // 4
         false,
         {}}};
    const auto result = wfc::compiler::compile_project(
        module, classes, wfc::compiler::Architecture::x64);
    expect(result.error.empty(), "the class project compiles: " + result.error);
    if (!result.error.empty()) {
        return;
    }
    const auto* bump = find(result.image, "Bump");
    expect(bump != nullptr && bump->module == "Counter",
           "a method belongs to its class");
    if (bump != nullptr) {
        expect(std::any_of(bump->lines.begin(), bump->lines.end(),
                           [](const auto& entry) { return entry.line == 3; }),
               "Bump has code for line 3 of the class");
    }
}

}  // namespace

int main() {
    test_line_tables();
    test_class_methods();
    if (failures != 0) {
        std::cerr << failures << " failure(s)\n";
        return 1;
    }
    std::cout << "debug info tests passed\n";
    return 0;
}
