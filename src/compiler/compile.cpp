#include "compile.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <set>
#include <sstream>

#include "../interpreter/builtin_class_sources.hpp"
#include "../interpreter/vb_local_date.hpp"
#include "../ui/control_tables.hpp"
#include "wfc/evaluator.hpp"

#include "../posix_compat.hpp"
#include "lower.hpp"
#include "parser.hpp"

namespace wfc::compiler {

BackEndResult generate_code(const ir::Program& program,
                            const Architecture architecture) {
    BackEndResult result =
        architecture == Architecture::x64   ? generate_x64(program)
        : architecture == Architecture::x86 ? generate_x86(program)
                                            : generate_arm64(program);
    for (const auto& function : program.functions) {
        for (const auto& instruction : function.code) {
            if (instruction.op == ir::Opcode::runtime) {
                result.image.services_used.push_back(instruction.target);
                if (instruction.target ==
                        static_cast<int>(ir::Service::variant_call) &&
                    !instruction.args.empty() &&
                    instruction.args[0].kind == ir::OperandKind::literal) {
                    const auto at =
                        static_cast<std::size_t>(instruction.args[0].value);
                    if (at < program.strings.size() &&
                        instruction.args.size() > 1) {
                        result.image.library_calls.push_back(
                            program.strings[at] + "/" +
                            std::to_string(instruction.args[1].value));
                    }
                }
            }
        }
    }
    std::sort(result.image.services_used.begin(),
              result.image.services_used.end());
    result.image.services_used.erase(
        std::unique(result.image.services_used.begin(),
                    result.image.services_used.end()),
        result.image.services_used.end());
    std::sort(result.image.library_calls.begin(),
              result.image.library_calls.end());
    result.image.library_calls.erase(
        std::unique(result.image.library_calls.begin(),
                    result.image.library_calls.end()),
        result.image.library_calls.end());
    return result;
}

bool native_back_end_available() {
    return true;
}

CompileResult compile_source(const std::string_view source,
                             const Architecture architecture) {
    return compile_project(source, {}, architecture);
}

namespace {

[[nodiscard]] std::string lower_case(std::string text) {
    for (auto& c : text) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return text;
}

}  // namespace

namespace {

[[nodiscard]] bool identifier_part(const char c) {
    return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_';
}

// Whether the lower-case text has `word.` with nothing before the word that
// belongs to a name.
[[nodiscard]] bool mentions_object(const std::string& text,
                                   const std::string_view word) {
    for (std::size_t at = text.find(word); at != std::string::npos;
         at = text.find(word, at + 1U)) {
        if ((at == 0 || !identifier_part(text[at - 1U])) &&
            at + word.size() < text.size() && text[at + word.size()] == '.') {
            return true;
        }
    }
    return false;
}

// Whether the lower-case text has the word on its own.
[[nodiscard]] bool mentions_word(const std::string& text,
                                 const std::string_view word) {
    for (std::size_t at = text.find(word); at != std::string::npos;
         at = text.find(word, at + 1U)) {
        if ((at == 0 || !identifier_part(text[at - 1U])) &&
            (at + word.size() == text.size() ||
             !identifier_part(text[at + word.size()]))) {
            return true;
        }
    }
    return false;
}

// The names a source declares with a keyword (`[Public|Private] Enum Name`).
void collect_names(const std::string& source, const std::string& keyword,
                   std::set<std::string>& into) {
    std::size_t position = 0;
    while (position < source.size()) {
        auto end = source.find('\n', position);
        if (end == std::string::npos) {
            end = source.size();
        }
        std::istringstream words(
            lower_case(source.substr(position, end - position)));
        std::string word;
        words >> word;
        if (word == "public" || word == "private" || word == "global") {
            words >> word;
        }
        if (word == keyword) {
            std::string name;
            words >> name;
            if (!name.empty() && name.front() != '\'') {
                into.insert(name);
            }
        }
        position = end + 1U;
    }
}

// The Subs and Functions that the source declares, those of DLLs too.
[[nodiscard]] std::set<std::string> procedure_names(const std::string& source) {
    std::set<std::string> result;
    std::istringstream lines(source);
    std::string line;
    while (std::getline(lines, line)) {
        std::istringstream words(lower_case(line));
        std::string word;
        words >> word;
        while (word == "public" || word == "private" || word == "friend" ||
               word == "static" || word == "declare") {
            words >> word;
        }
        if (word == "sub" || word == "function") {
            std::string name;
            words >> name;
            const auto end =
                std::find_if_not(name.begin(), name.end(), identifier_part);
            result.emplace(name.begin(), end);
        }
    }
    return result;
}

void collect_enum_names(const std::string& source,
                        std::set<std::string>& into) {
    collect_names(source, "enum", into);
}

// The source of the `App` class with the project's own values.
[[nodiscard]] std::string app_source_for(
    const std::map<std::string, std::string>& properties, const bool library) {
    std::string source(wfc::detail::kAppSource);
    if (library) {
        // vbSModeAutomation; an ActiveX DLL shows no modeless forms.
        for (const std::string_view property :
             {"StartMode = 0", "NonModalAllowed = True"}) {
            const auto at = source.find(property);
            if (at != std::string::npos) {
                source.replace(at, property.size(),
                               property[0] == 'S' ? "StartMode = 1"
                                                  : "NonModalAllowed = False");
            }
        }
    }
    for (const auto& [property, value] : properties) {
        if (property == "path" && value.empty()) {
            continue;
        }
        const bool numeric = property == "major" || property == "minor" ||
                             property == "revision";
        std::string literal;
        if (numeric) {
            literal = std::to_string(std::atol(value.c_str()));
        } else {
            literal = "\"";
            for (const char c : value) {
                literal += c == '"' ? std::string("\"\"") : std::string(1U, c);
            }
            literal += "\"";
        }
        const std::string marker =
            property == "title"             ? "Title = \"\""
            : property == "exename"         ? "EXEName = \"Project1\""
            : property == "major"           ? "Major = 1"
            : property == "minor"           ? "Minor = 0"
            : property == "revision"        ? "Revision = 0"
            : property == "companyname"     ? "CompanyName = \"\""
            : property == "productname"     ? "ProductName = \"\""
            : property == "filedescription" ? "FileDescription = \"\""
            : property == "comments"        ? "Comments = \"\""
            : property == "path"            ? "Path = CurDir$"
            : property == "legaltrademarks" ? "LegalTrademarks = \"\""
                                            : "LegalCopyright = \"\"";
        const auto at = source.find(marker);
        if (at != std::string::npos) {
            source.replace(at, marker.size(),
                           marker.substr(0, marker.find('=') + 2U) + literal);
        }
    }
    return source;
}

}  // namespace

// The Visual Basic name of a type, for a parameter of a thunk.
[[nodiscard]] bool thunk_type(const Parameter& parameter, std::string& text,
                              bool& is_object) {
    is_object = false;
    switch (parameter.type) {
        case VbType::boolean:
            text = "Boolean";
            return true;
        case VbType::byte:
            text = "Byte";
            return true;
        case VbType::integer:
            text = "Integer";
            return true;
        case VbType::long_integer:
            text = "Long";
            return true;
        case VbType::single_precision:
            text = "Single";
            return true;
        case VbType::double_precision:
            text = "Double";
            return true;
        case VbType::string:
            text = "String";
            return true;
        case VbType::none:
        case VbType::variant:
            is_object = declares_object(parameter.type, parameter.type_name);
            text = is_object ? "Object" : "Variant";
            return true;
        case VbType::object:
            text = parameter.type_name;
            is_object = true;
            return !text.empty();
        case VbType::record:
            text = parameter.type_name;
            return !text.empty();
    }
    return false;
}

// Visual Basic source for the thunk of each member of a class: a function the
// shared runtime calls with the arguments of a late-bound call (WfcArg), which
// calls the member with them and hands by-reference arguments back
// (WfcStoreArg). compile_project parses it as part of the class.
[[nodiscard]] std::string thunk_source(
    const Module& module,
    const std::map<std::string, std::pair<std::string, std::size_t>>&
        default_members,
    const bool library) {
    std::string out = "Option Explicit\n";
    if (library) {
        // The names that only the class itself may use: other programs must
        // not see them (`NativeLibrary::members`).
        std::string names = " ";
        for (const auto& procedure : module.procedures) {
            if (!procedure.is_public &&
                procedure.name.rfind("wfcthunk_", 0) != 0) {
                names += procedure.name + " ";
            }
        }
        out += "Public Function WfcThunk_get_wfcprivate() As Variant\n";
        while (!names.empty()) {
            const auto part = names.substr(0, 400U);
            names.erase(0, part.size());
            out += "WfcThunk_get_wfcprivate = WfcThunk_get_wfcprivate & \"" +
                   part + "\"\n";
        }
        out += "End Function\n";
    }
    // Public fields are members too.
    for (const auto& field : module.globals) {
        if (!field.is_public || field.is_array || field.name == "wfchost") {
            continue;
        }
        Parameter shape;
        shape.type = field.type;
        shape.type_name = field.type_name;
        std::string type;
        bool is_object = false;
        if (!thunk_type(shape, type, is_object)) {
            continue;
        }
        const std::string set = is_object ? "Set " : "";
        const auto default_member = default_members.find(field.type_name);
        if (is_object && default_member != default_members.end() &&
            !default_member->second.first.empty()) {
            // `obj.Items(i)` is the default member of the object in the field.
            const std::string function = "WfcThunk_get_" + field.name;
            const std::string call =
                "Me." + field.name + "." + default_member->second.first;
            const std::size_t most =
                std::min<std::size_t>(default_member->second.second, 3U);
            out += "Public Function " + function +
                   "() As Variant\nDim wfcn As Long\nwfcn = WfcArgCount()\n"
                   "Select Case wfcn\nCase 0\nSet " +
                   function + " = Me." + field.name + "\n";
            for (std::size_t n = 1; n <= most; ++n) {
                out += "Case " + std::to_string(n) + "\n" + function + " = " +
                       call + "(";
                for (std::size_t k = 0; k < n; ++k) {
                    out += (k > 0 ? ", " : "") + std::string("WfcArg(") +
                           std::to_string(k) + ")";
                }
                out += ")\n";
            }
            out += "End Select\nEnd Function\n";
        } else {
            out += "Public Function WfcThunk_get_" + field.name +
                   "() As Variant\n" + set + "WfcThunk_get_" + field.name +
                   " = Me." + field.name + "\nEnd Function\n";
        }
        out += "Public Function WfcThunk_" +
               std::string(is_object ? "set_" : "let_") + field.name +
               "() As Variant\nDim wfcp0 As " + type + "\n" + set +
               "wfcp0 = WfcArg(0)\n" + set + "Me." + field.name +
               " = wfcp0\nEnd Function\n";
        if (type == "Variant" && field.type_name.empty()) {
            out += "Public Function WfcThunk_set_" + field.name +
                   "() As Variant\nSet Me." + field.name +
                   " = WfcArg(0)\nEnd Function\n";
        }
    }
    {
        // The default member, for `Print obj` and `obj(i)` of the runtime.
        std::string member = module.default_member;
        bool returns_object = false;
        std::size_t most = 0;
        std::size_t fewest = 0;
        bool found = false;
        for (const auto& procedure : module.procedures) {
            if (procedure.name.rfind("wfcthunk_", 0) == 0 ||
                procedure.property == PropertyKind::let ||
                procedure.property == PropertyKind::set) {
                continue;
            }
            if (procedure.is_default ||
                (!member.empty() && procedure.name == member)) {
                member = procedure.spelling;
                returns_object = declares_object(procedure.return_type,
                                                 procedure.return_type_name);
                most = std::min<std::size_t>(procedure.parameters.size(), 3U);
                for (const auto& parameter : procedure.parameters) {
                    if (!parameter.is_optional && !parameter.is_param_array) {
                        ++fewest;
                    }
                }
                fewest = std::min(fewest, most);
                found = procedure.is_function ||
                        procedure.property == PropertyKind::get;
                break;
            }
        }
        if (!found && !member.empty()) {
            for (const auto& field : module.globals) {
                if (field.name == member && field.is_public &&
                    !field.is_array && field.type != VbType::record) {
                    returns_object =
                        declares_object(field.type, field.type_name);
                    found = true;
                }
            }
        }
        if (found) {
            const std::string set = returns_object ? "Set " : "";
            out +=
                "Public Function WfcThunk_get__default() As Variant\n"
                "Dim wfcn As Long\nwfcn = WfcArgCount()\n"
                "Select Case wfcn\n";
            if (fewest == 0) {
                out += "Case 0\n" + set + "WfcThunk_get__default = Me." +
                       member + "\n";
            }
            for (std::size_t n = std::max<std::size_t>(fewest, 1U); n <= most;
                 ++n) {
                out += "Case " + std::to_string(n) + "\n" + set +
                       "WfcThunk_get__default = Me." + member + "(";
                for (std::size_t k = 0; k < n; ++k) {
                    out += (k > 0 ? ", " : "") + std::string("WfcArg(") +
                           std::to_string(k) + ")";
                }
                out += ")\n";
            }
            if (fewest > 0) {
                // Visual Basic's own collections report 450.
                out +=
                    "Case 0\nErr.Raise " +
                    std::string(module.name == "collection" ? "450" : "449") +
                    "\n";
            }
            out += "End Select\nEnd Function\n";
        }
    }
    for (const auto& procedure : module.procedures) {
        if (procedure.name.rfind("wfcthunk_", 0) == 0) {
            continue;
        }
        const bool is_let = procedure.property == PropertyKind::let ||
                            procedure.property == PropertyKind::set;
        const std::string kind =
            procedure.property == PropertyKind::get   ? "get"
            : procedure.property == PropertyKind::let ? "let"
            : procedure.property == PropertyKind::set ? "set"
                                                      : "call";
        // An ActiveX DLL offers members with arrays too.
        const bool has_rest = !procedure.parameters.empty() &&
                              procedure.parameters.back().is_param_array;
        std::vector<std::string> types;
        std::vector<bool> objects;
        bool usable = true;
        std::size_t required = 0;
        for (const auto& parameter : procedure.parameters) {
            std::string text;
            bool is_object = false;
            // The value of a Property Let may be an array.
            const bool array_value =
                procedure.property == PropertyKind::let &&
                &parameter == &procedure.parameters.back() &&
                parameter.type != VbType::none &&
                parameter.type != VbType::object &&
                parameter.type != VbType::record &&
                (parameter.type != VbType::variant ||
                 parameter.type_name.empty() ||
                 parameter.type_name == "variant");
            usable = usable &&
                     (!parameter.is_array || library || array_value ||
                      (has_rest && parameter.is_param_array)) &&
                     thunk_type(parameter, text, is_object);
            types.push_back(text);
            objects.push_back(is_object && !parameter.is_array);
            if (!parameter.is_optional &&
                !(has_rest && parameter.is_param_array)) {
                ++required;
            }
        }
        if (!usable) {
            continue;
        }
        const std::string name = "WfcThunk_" + kind + "_" + procedure.name;
        const std::size_t total =
            procedure.parameters.size() - (has_rest ? 1U : 0U);
        out += "Public Function " + name + "() As Variant\n";
        out += "Dim wfcn As Long\n";
        for (std::size_t i = 0; i < total; ++i) {
            out += "Dim wfcp" + std::to_string(i) +
                   (procedure.parameters[i].is_array ? "()" : "") + " As " +
                   types[i] + "\n";
        }
        out += "wfcn = WfcArgCount()\n";
        for (std::size_t i = 0; i < total; ++i) {
            const auto& parameter = procedure.parameters[i];
            const std::string index = std::to_string(i);
            const std::string target =
                (objects[i] ? "Set wfcp" : "wfcp") + index + " = ";
            if (is_let && i + 1U == total) {
                // The value is the last argument, whatever was left out
                // before it.
                out += "If wfcn > 0 Then " + target + "WfcArg(wfcn - 1)\n";
                continue;
            }
            const std::string last = std::to_string(is_let ? i + 1U : i);
            if (parameter.is_optional && !parameter.is_array &&
                (parameter.default_value || types[i] != "Variant")) {
                // One that is left out before others gets its default; without
                // one it stays the empty value of its type (also a record).
                out += "If wfcn > " + last + " Then\nIf Not WfcOmitted(" +
                       index + ") Then\n" + target + "WfcArg(" + index + ")\n";
                if (parameter.default_value) {
                    out += "Else\n" + target + "WfcDefault(" + index + ")\n";
                }
                out += "End If\nEnd If\n";
                continue;
            }
            out += "If wfcn > " + last + " Then " + target + "WfcArg(" + index +
                   ")\n";
        }
        const auto call_with = [&](const std::size_t given) {
            std::string list;
            const std::size_t shown = is_let ? given - 1 : given;
            for (std::size_t i = 0; i < shown; ++i) {
                list += (i > 0 ? ", " : "") + std::string("wfcp") +
                        std::to_string(i);
            }
            if (has_rest && given == total) {
                list += (shown > 0 ? ", " : "") + std::string("WfcRest(") +
                        std::to_string(total) + ")";
            }
            const std::string target =
                "Me." + procedure.spelling + "(" + list + ")";
            if (is_let) {
                const std::string value = "wfcp" + std::to_string(total - 1);
                return std::string(procedure.property == PropertyKind::set
                                       ? "Set "
                                       : "") +
                       target + " = " + value + "\n";
            }
            if (procedure.is_function ||
                procedure.property == PropertyKind::get) {
                const bool object_result = declares_object(
                    procedure.return_type, procedure.return_type_name);
                return std::string(object_result ? "Set " : "") + name + " = " +
                       target + "\n";
            }
            return "Call " + target + "\n";
        };
        out += "Select Case wfcn\n";
        for (std::size_t given = required; given < total; ++given) {
            if (is_let && given == 0) {
                continue;
            }
            out += "Case " + std::to_string(given) + "\n" + call_with(given);
        }
        if (required > 0) {
            out +=
                "Case Is < " + std::to_string(required) + "\nErr.Raise 450\n";
        }
        out += "Case Else\n";
        const bool indexable = !is_let && !has_rest &&
                               (procedure.is_function ||
                                procedure.property == PropertyKind::get) &&
                               (procedure.return_type == VbType::object ||
                                procedure.return_type == VbType::variant ||
                                procedure.return_type == VbType::none);
        if (indexable) {
            // More arguments than parameters: the rest index the result
            // (`obj.Kids(1)` where Kids is a property without parameters).
            const bool object_result = declares_object(
                procedure.return_type, procedure.return_type_name);
            out += "Select Case wfcn - " + std::to_string(total) +
                   "\nCase 0\n" + call_with(total);
            for (std::size_t extra = 1; extra <= 3; ++extra) {
                std::string list;
                for (std::size_t i = 0; i < total; ++i) {
                    list += (i > 0 ? ", " : "") + std::string("wfcp") +
                            std::to_string(i);
                }
                std::string indexes;
                for (std::size_t k = 0; k < extra; ++k) {
                    indexes += (k > 0 ? ", " : "") + std::string("WfcArg(") +
                               std::to_string(total + k) + ")";
                }
                out += "Case " + std::to_string(extra) + "\n" +
                       (object_result ? "Set " : "") + name + " = Me." +
                       procedure.spelling + "(" + list + ")(" + indexes + ")\n";
            }
            out += "End Select\n";
        } else if (total > 0 || !is_let) {
            out += call_with(total);
        }
        out += "End Select\n";
        for (std::size_t i = 0; i < total; ++i) {
            if (!procedure.parameters[i].by_value) {
                const bool is_value = is_let && i + 1U == total;
                out += "If wfcn > " +
                       std::to_string(is_value ? 0U
                                      : is_let ? i + 1U
                                               : i) +
                       " Then WfcStoreArg " +
                       (is_value ? "wfcn - 1" : std::to_string(i)) + ", wfcp" +
                       std::to_string(i) + "\n";
            }
        }
        out += "End Function\n";
    }
    return out;
}

// The built-in members of the kinds of forms.
static bool has_form_member(const std::string_view name) {
    static const ui::ControlClass* form = ui::find_control_class("Form");
    return form && ui::find_member(*form, name, '*');
}

static bool has_mdi_form_member(const std::string_view name) {
    static const ui::ControlClass* form = ui::find_control_class("MDIForm");
    return form && ui::find_member(*form, name, '*');
}

static bool has_user_control_member(const std::string_view name) {
    static const ui::ControlClass* control =
        ui::find_control_class("UserControl");
    return control && ui::find_member(*control, name, '*');
}

// The variables and constants that the statements declare.
static void collect_locals(const std::vector<StmtPtr>& statements,
                           std::set<std::string>& into) {
    for (const auto& statement : statements) {
        for (const auto& declaration : statement->declarations) {
            into.insert(declaration.name);
        }
        for (const auto& constant : statement->constants) {
            into.insert(constant.name);
        }
        for (const auto& block : statement->blocks) {
            collect_locals(block, into);
        }
        for (const auto& block : statement->cases) {
            collect_locals(block.body, into);
        }
        collect_locals(statement->body, into);
    }
}

// The names that a procedure of the module declares for itself, its own name
// too (`Module.F` in F calls F), and that the module also uses as
// `Module.name`.
[[nodiscard]] static std::set<std::string> local_references(
    const Module& module) {
    std::set<std::string> result;
    if (module.module_references.empty()) {
        return result;
    }
    std::set<std::string> locals;
    for (const auto& procedure : module.procedures) {
        locals.insert(procedure.name);
        for (const auto& parameter : procedure.parameters) {
            locals.insert(parameter.name);
        }
        collect_locals(procedure.body, locals);
    }
    std::copy_if(
        module.module_references.begin(), module.module_references.end(),
        std::inserter(result, result.end()),
        [&](const std::string& name) { return locals.contains(name); });
    return result;
}

// The names that a class has itself (in a form also the built-in members and
// the controls), or a procedure of it, and also uses as `Module.name`.
[[nodiscard]] static std::set<std::string> own_references(
    const ClassSource& item, const Module& module) {
    const std::set<std::string> references(module.module_references.begin(),
                                           module.module_references.end());
    std::set<std::string> result = local_references(module);
    const auto check = [&](const std::string& name) {
        if (references.contains(name)) {
            result.insert(name);
        }
    };
    for (const auto& declaration : module.enums) {
        check(declaration.name);
        for (const auto& member : declaration.members) {
            check(member.name);
        }
    }
    for (const auto& procedure : module.procedures) {
        check(procedure.name);
    }
    for (const auto& field : module.globals) {
        check(field.name);
    }
    for (const auto& constant : module.constants) {
        check(constant.name);
    }
    if (item.is_form) {
        const auto built_in = item.is_user_control ? has_user_control_member
                              : item.is_mdi_form   ? has_mdi_form_member
                                                   : has_form_member;
        std::copy_if(references.begin(), references.end(),
                     std::inserter(result, result.end()), built_in);
        std::for_each(item.controls.begin(), item.controls.end(), check);
    }
    return result;
}

CompileResult compile_project(const std::string_view raw_source,
                              const std::vector<ClassSource>& raw_classes,
                              const Architecture architecture,
                              const ProjectInfo& info) {
    CompileResult result;
    // Conditional compilation: the directives and the inactive branches are
    // blanked before anything reads the text.
    std::string source_text;
    std::vector<ClassSource> classes = raw_classes;
    {
        std::string problem;
        std::size_t problem_at = 0;
        auto processed =
            wfc::preprocess_conditionals(raw_source, problem, problem_at);
        if (!processed.has_value()) {
            result.error = problem;
            return result;
        }
        source_text = std::move(*processed);
        wfc::rewrite_source_forms(source_text);
        for (auto& item : classes) {
            auto text =
                wfc::preprocess_conditionals(item.source, problem, problem_at);
            if (!text.has_value()) {
                result.error = problem;
                return result;
            }
            item.source = std::move(*text);
            wfc::rewrite_source_forms(item.source);
        }
    }
    const std::string_view source = source_text;
    // Built-in classes are compiled from their VB source when the program uses
    // them; Screen, App and Clipboard are single instances that exist by name.
    std::vector<ClassSource> all = classes;
    struct Singleton final {
        std::string global;
        std::string class_name;
    };
    std::vector<Singleton> singletons;
    {
        std::string text = lower_case(std::string(source));
        for (const auto& item : classes) {
            text += lower_case(item.source);
        }
        const auto defined = [&](const std::string& name) {
            return std::any_of(classes.begin(), classes.end(),
                               [&](const ClassSource& item) {
                                   return lower_case(item.name) == name;
                               });
        };
        // What ObjectEvent of a VBControlExtender hands to its handler.
        const bool extender_events =
            (mentions_word(text, "vbcontrolextender") ||
             mentions_word(text, "eventinfo")) &&
            !defined("eventinfo") && !defined("eventparameters") &&
            !defined("eventparameter");
        if (!defined("collection") &&
            (extender_events || mentions_word(text, "collection"))) {
            all.push_back(ClassSource{
                "Collection", std::string(wfc::detail::kCollectionSource)});
        }
        if (extender_events) {
            all.push_back(
                ClassSource{"EventParameter",
                            std::string(wfc::detail::kEventParameterSource)});
            all.push_back(
                ClassSource{"EventParameters",
                            std::string(wfc::detail::kEventParametersSource)});
            all.push_back(ClassSource{
                "EventInfo", std::string(wfc::detail::kEventInfoSource)});
        }
        if (!defined("wfcscreen") && mentions_object(text, "screen")) {
            all.push_back(ClassSource{"WfcScreen",
                                      std::string(wfc::detail::kScreenSource)});
            singletons.push_back({"screen", "wfcscreen"});
        }
        if (!defined("wfcapp") && mentions_object(text, "app")) {
            all.push_back(ClassSource{
                "WfcApp", app_source_for(info.app_properties, info.library)});
            singletons.push_back({"app", "wfcapp"});
        }
        if (!defined("wfcclipboard") && mentions_object(text, "clipboard")) {
            all.push_back(ClassSource{
                "WfcClipboard", std::string(wfc::detail::kClipboardSource)});
            singletons.push_back({"clipboard", "wfcclipboard"});
        }
    }
    ParseOptions options;
    options.reference_year = wfc::detail::local_calendar_year();
    options.module_names.insert(info.module_names.begin(),
                                info.module_names.end());
    for (const auto& item : all) {
        options.class_names.insert(lower_case(item.name));
        if (item.is_form) {
            options.form_names.insert(lower_case(item.name));
        }
        collect_enum_names(item.source, options.enum_names);
        collect_names(item.source, "type", options.type_names);
    }
    collect_enum_names(std::string(source), options.enum_names);
    collect_names(std::string(source), "type", options.type_names);
    options.procedure_names = procedure_names(std::string(source));
    std::vector<Module> class_modules;
    class_modules.reserve(all.size());
    for (const auto& item : all) {
        ParseOptions class_options = options;
        class_options.is_class = true;
        class_options.is_form = item.is_form;
        class_options.name = lower_case(item.name);
        class_options.display_name = item.name;
        // A form is compiled as a class that holds the form of the engine.
        const std::string text =
            item.is_form ? item.source +
                               "\nPublic wfchost As Variant\n"
                               "Public Sub WfcSetHost(ByVal h As Variant)\n"
                               "Set wfchost = h\nEnd Sub\n"
                               "Public Function WfcGetHost() As Variant\n"
                               "Set WfcGetHost = wfchost\nEnd Function\n"
                         : item.source;
        auto parsed_class = parse_module(text, class_options);
        class_options.own_names = own_references(item, parsed_class.module);
        if (parsed_class.error.empty() && !class_options.own_names.empty()) {
            // `Module.Name` where the class has a Name too.
            parsed_class = parse_module(text, class_options);
        }
        if (!parsed_class.error.empty()) {
            result.error = "class " + item.name + ": " + parsed_class.error;
            result.error_at = parsed_class.error_at;
            return result;
        }
        class_modules.push_back(std::move(parsed_class.module));
    }
    // `AddressOf Proc`: the runtime calls the procedure through a forwarder
    // in the class WfcCallbacks, whose thunk takes the arguments.
    {
        const std::string text = lower_case(std::string(source));
        std::set<std::string> targets;
        const std::string_view word = "addressof";
        for (std::size_t at = text.find(word); at != std::string::npos;
             at = text.find(word, at + 1U)) {
            if (at > 0 && identifier_part(text[at - 1U])) {
                continue;
            }
            std::size_t next = at + word.size();
            if (next >= text.size() || identifier_part(text[next])) {
                continue;
            }
            while (next < text.size() &&
                   (text[next] == ' ' || text[next] == '\t')) {
                ++next;
            }
            std::size_t end = next;
            while (end < text.size() && identifier_part(text[end])) {
                ++end;
            }
            if (end > next) {
                targets.insert(text.substr(next, end - next));
            }
        }
        if (!targets.empty()) {
            auto main_module = parse_module(std::string(source), options);
            std::string forwarders = "Option Explicit\n";
            for (const auto& procedure : main_module.module.procedures) {
                if (!targets.contains(procedure.name) ||
                    procedure.property != PropertyKind::none) {
                    continue;
                }
                std::string list;
                std::string names;
                bool usable = true;
                for (std::size_t i = 0; i < procedure.parameters.size(); ++i) {
                    const auto& parameter = procedure.parameters[i];
                    std::string type;
                    bool is_object = false;
                    usable = usable && !parameter.is_array &&
                             thunk_type(parameter, type, is_object);
                    const std::string name = "wfca" + std::to_string(i);
                    list +=
                        (i > 0 ? ", " : "") +
                        std::string(parameter.by_value ? "ByVal " : "ByRef ") +
                        name + " As " + type;
                    names += (i > 0 ? ", " : "") + name;
                }
                if (!usable) {
                    continue;
                }
                const std::string forwarder = "WfcCb_" + procedure.name;
                if (procedure.is_function) {
                    forwarders += "Public Function " + forwarder + "(" + list +
                                  ") As Variant\n" + forwarder + " = " +
                                  procedure.spelling + "(" + names +
                                  ")\nEnd Function\n";
                } else {
                    forwarders += "Public Function " + forwarder + "(" + list +
                                  ") As Variant\nCall " + procedure.spelling +
                                  "(" + names + ")\nEnd Function\n";
                }
            }
            ParseOptions class_options = options;
            class_options.is_class = true;
            class_options.name = "wfccallbacks";
            class_options.display_name = "WfcCallbacks";
            auto parsed_class = parse_module(forwarders, class_options);
            if (!parsed_class.error.empty()) {
                result.error = "AddressOf: " + parsed_class.error;
                result.error_at = parsed_class.error_at;
                return result;
            }
            all.push_back(ClassSource{"WfcCallbacks", forwarders});
            options.class_names.insert("wfccallbacks");
            class_modules.push_back(std::move(parsed_class.module));
        }
    }
    // The members the shared runtime can call get thunks.
    {
        std::map<std::string, std::pair<std::string, std::size_t>>
            default_members;
        for (const auto& module : class_modules) {
            std::string member = module.default_member;
            std::size_t parameters = 0;
            for (const auto& procedure : module.procedures) {
                if (procedure.is_default) {
                    member = procedure.spelling;
                    parameters = procedure.parameters.size();
                }
            }
            default_members[module.name] = {member, parameters};
        }
        for (std::size_t i = 0; i < class_modules.size(); ++i) {
            ParseOptions class_options = options;
            class_options.is_class = true;
            class_options.is_form = all[i].is_form;
            class_options.name = lower_case(all[i].name);
            class_options.display_name = all[i].name;
            auto thunks = parse_module(
                thunk_source(class_modules[i], default_members, info.library),
                class_options);
            if (!thunks.error.empty()) {
                result.error =
                    "class " + all[i].name + " (thunks): " + thunks.error;
                result.error_at = thunks.error_at;
                return result;
            }
            for (auto& procedure : thunks.module.procedures) {
                if (info.library) {
                    // wfcthunk_get_total: "cart.get:total"
                    std::string key = procedure.name.substr(9);
                    key[key.find('_')] = ':';
                    result.callable.insert(class_modules[i].name + "." + key);
                }
                class_modules[i].procedures.push_back(std::move(procedure));
            }
        }
    }
    // The constants of the type libraries are constants of the module.
    std::string extended(source);
    if (!info.library_constants.empty()) {
        const std::string declared = lower_case(extended);
        extended += '\n';
        for (const auto& [name, value] : info.library_constants) {
            if (declared.find("const " + name) == std::string::npos) {
                extended += "Const " + name + " As Long = " + value + '\n';
            }
        }
    }
    auto parsed = parse_module(extended, options);
    options.own_names = local_references(parsed.module);
    if (parsed.error.empty() && !options.own_names.empty()) {
        // `Module.Name` where a procedure has a Name of its own.
        parsed = parse_module(extended, options);
    }
    if (!parsed.error.empty()) {
        result.error = parsed.error;
        result.error_at = parsed.error_at;
        return result;
    }
    // A class with `VB_PredeclaredId` has an instance named like the class.
    for (const auto& module : class_modules) {
        if (module.predeclared && !module.is_form) {
            Declaration declaration;
            declaration.name = module.name;
            declaration.type = VbType::object;
            declaration.type_name = module.name;
            declaration.type_given = true;
            declaration.is_new = true;
            declaration.is_public = true;
            declaration.at = Position{1, 1};
            parsed.module.globals.push_back(std::move(declaration));
        }
    }
    for (const auto& item : singletons) {
        Declaration declaration;
        declaration.name = item.global;
        declaration.type = VbType::object;
        declaration.type_name = item.class_name;
        declaration.type_given = true;
        declaration.is_new = true;
        declaration.is_public = true;
        declaration.at = Position{1, 1};
        parsed.module.globals.push_back(std::move(declaration));
    }
    std::vector<const Module*> class_pointers;
    for (const auto& module : class_modules) {
        class_pointers.push_back(&module);
    }
    LowerOptions lower_options;
    lower_options.library_classes = info.library_classes;
    lower_options.has_form_member = has_form_member;
    lower_options.has_user_control_member = has_user_control_member;
    lower_options.has_mdi_form_member = has_mdi_form_member;
    {
        char* trace = nullptr;
        std::size_t size = 0;
        lower_options.trace_calls =
            _dupenv_s(&trace, &size, "WFC_TRACE_CALLS") == 0 && trace;
        std::free(trace);
    }
    lower_options.host_globals.insert(info.form_names.begin(),
                                      info.form_names.end());
    // Objects every program of the engine has.
    lower_options.host_globals.insert("forms");
    lower_options.host_globals.insert("printer");
    lower_options.host_globals.insert("printers");
    lower_options.host_globals.insert("licenses");
    lower_options.host_globals.insert("calendar");
    lower_options.host_globals.insert("imestatus");
    lower_options.has_forms = !info.form_names.empty();
    lower_options.text_compare_lines = info.text_compare_lines;
    lower_options.explicit_lines = info.explicit_lines;
    for (const auto& item : all) {
        if (item.is_form) {
            if (item.is_user_control) {
                lower_options.user_controls.insert(lower_case(item.name));
            }
            if (item.is_mdi_form) {
                lower_options.mdi_forms.insert(lower_case(item.name));
            }
            lower_options.form_controls[lower_case(item.name)] =
                std::set<std::string>(item.controls.begin(),
                                      item.controls.end());
        }
    }
    lower_options.startup_form = info.startup_form;
    lower_options.library = info.library;
    auto lowered = lower_module(parsed.module, class_pointers, lower_options);
    if (!lowered.error.empty()) {
        result.error = lowered.error;
        result.error_at = lowered.error_at;
        return result;
    }
    char* dump_frames = nullptr;
    std::size_t dump_size = 0;
    const bool frames_wanted =
        _dupenv_s(&dump_frames, &dump_size, "WFC_DUMP_FRAMES") == 0 &&
        dump_frames != nullptr;
    std::free(dump_frames);
    if (frames_wanted) {
        // The largest frames, for finding what exhausts the stack.
        std::vector<std::pair<int, std::string>> frames;
        for (const auto& function : lowered.program.functions) {
            frames.emplace_back(function.slot_count, function.name);
        }
        std::sort(frames.rbegin(), frames.rend());
        for (std::size_t i = 0; i < frames.size() && i < 8U; ++i) {
            std::fprintf(stderr, "frame %d slots: %s", frames[i].first,
                         frames[i].second.c_str());
            std::fputc(10, stderr);
        }
    }
    auto generated = generate_code(lowered.program, architecture);
    if (!generated.error.empty()) {
        result.error = generated.error;
        return result;
    }
    result.image = std::move(generated.image);
    result.image.project_name = info.project_name;
    if (info.library) {
        result.constants = std::move(lowered.constants);
        for (const auto& name : options.enum_names) {
            result.constants["enum " + name] = 0;
        }
        std::set<std::string> types;
        collect_names(std::string(source), "type", types);
        for (const auto& name : types) {
            result.constants["type " + name] = 0;
        }
        for (const auto& item : classes) {
            result.class_texts.push_back(item.source);
        }
    }
    return result;
}

}  // namespace wfc::compiler
