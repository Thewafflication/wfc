// Interpreter: Program setup, scopes, lexing primitives, types, and runtime
// errors. Internal to the WFC evaluator; not part of the public API. Split out
// of src/evaluator.cpp; see src/interpreter/README.md.

#include <utility>

#include "interpreter.hpp"
#include "library_constants.hpp"
#include "pds_screen.hpp"
#include "program_context.hpp"

namespace wfc::detail {

Scope& Interpreter::current_scope() noexcept {
    if (debug_scope_size_ == scopes_.size() && debug_scope_ < scopes_.size())
        [[unlikely]] {
        return scopes_[debug_scope_];
    }
    return scopes_.back();
}

Scope& Interpreter::module_scope() noexcept {
    return scopes_.front();
}

bool Interpreter::in_procedure() const noexcept {
    if (debug_scope_size_ == scopes_.size() && debug_scope_ < scopes_.size())
        [[unlikely]] {
        return debug_scope_ > 0;
    }
    return scopes_.size() > 1U;
}

bool Interpreter::stands_for_array(const Value* const variable) const {
    return std::any_of(lent_arrays_.begin(), lent_arrays_.end(),
                       [&](const LentArray& lent) {
                           return lent.to_variant && lent.parameter == variable;
                       });
}

bool Interpreter::reaches_record_array(const Value* const array) const {
    return std::any_of(lent_arrays_.begin(), lent_arrays_.end(),
                       [&](const LentArray& lent) {
                           return lent.in_record && lent.parameter == array;
                       });
}

VariableLookup Interpreter::find_variable(const std::string& name) {
    auto found = find_variable_raw(name);
    // An array lent to a ByRef parameter is reached where it is now.
    // Oldest first: an array lent on again is reached in the latest callee.
    for (const auto& lent : lent_arrays_) {
        if (lent.variable == found.value) {
            found.value = lent.parameter;
        }
    }
    if (found.value != nullptr && execute_ &&
        !found.scope->auto_new_variables.empty() &&
        found.scope->auto_new_variables.contains(name) &&
        std::holds_alternative<Nothing>(*found.value)) {
        const auto declared = found.scope->object_class_names.find(name);
        if (declared != found.scope->object_class_names.end()) {
            make_new_object(*found.value, declared->second);
        }
    }
    return found;
}

void Interpreter::make_new_object(Value& slot, const std::string& class_name) {
    const auto saved_offset = offset_;
    const auto of_module = of_module_;
    auto instance = instantiate_class(class_name, offset_);
    offset_ = saved_offset;
    of_module_ = of_module;
    if (instance.has_value()) {
        slot = std::move(*instance);
    }
}

void Interpreter::make_new_field(InstanceData& instance,
                                 const std::string& name) {
    auto& fields = instance.fields;
    if (!execute_ || !fields.auto_new_variables.contains(name)) {
        return;
    }
    const auto field = fields.variables.find(name);
    const auto declared = fields.object_class_names.find(name);
    if (field != fields.variables.end() &&
        declared != fields.object_class_names.end() &&
        std::holds_alternative<Nothing>(field->second)) {
        make_new_object(field->second, declared->second);
    }
}

void Interpreter::make_new_element(ArrayValue& array, const std::size_t index) {
    if (!std::holds_alternative<Nothing>(array.elements[index])) {
        return;
    }
    // Class_Initialize runs here: it may give the array other elements.
    Value made{Nothing{}};
    make_new_object(made, array.element_class_name);
    if (index < array.elements.size()) {
        array.elements[index] = std::move(made);
    }
}

VariableLookup Interpreter::find_variable_raw(const std::string& name) {
    if (name.starts_with("with.")) {
        const auto slot = with_slots_.find(name);
        if (slot != with_slots_.end()) {
            return {&slot->second, &with_scope_};
        }
        return {};
    }
    if (means_module(name)) {
        if (of_module_.of_own_enum) {
            if (Scope* const own = own_class_constants()) {
                const auto member = own->variables.find(name);
                if (member != own->variables.end()) {
                    return {&member->second, own};
                }
            }
        }
        auto& module = module_scope();
        const auto entry = module.variables.find(name);
        if (entry != module.variables.end()) {
            return {&entry->second, &module};
        }
        if (procedures_.contains(name) ||
            procedures_.contains("wfclet_" + name) ||
            procedures_.contains("wfcset_" + name)) {
            return {};
        }
        // A member of a Public Enum of a class.
        for (Scope* const constants :
             {&named_constants_, &program_constants_}) {
            const auto constant = constants->variables.find(name);
            if (constant != constants->variables.end()) {
                return {&constant->second, constants};
            }
        }
    }
    if (in_procedure()) {
        auto& local = current_scope();
        const auto entry = local.variables.find(name);
        if (entry != local.variables.end()) {
            return {&entry->second, &local};
        }
    }
    if (auto* const instance = current_instance()) {
        auto& fields = instance->fields;
        const auto entry = fields.variables.find(name);
        if (entry != fields.variables.end()) {
            return {&entry->second, &fields};
        }
        // Module-level (global) variables and constants are visible from a
        // class member too, after the instance's own fields.
    }
    // While the declarations are scanned (scan_program_constants).
    for (Scope* const constants :
         {scanned_class_constants_, &program_constants_}) {
        if (constants != nullptr && !constants->variables.empty()) {
            const auto constant = constants->variables.find(name);
            if (constant != constants->variables.end()) {
                return {&constant->second, constants};
            }
        }
    }
    auto& module = module_scope();
    const auto entry = module.variables.find(name);
    if (entry != module.variables.end()) {
        // The class running may have a method or property of that name.
        return names_own_member(name) ? VariableLookup{}
                                      : VariableLookup{&entry->second, &module};
    }
    if (name == "forms") {
        // The collection of loaded forms.
        auto data = std::make_shared<InstanceData>();
        data->class_name = "wfcnative";
        data->native = make_forms_collection();
        module.variables.emplace(name, Value{ObjectInstance{std::move(data)}});
        module.object_variables.insert(name);
        return {&module.variables.at(name), &module};
    }
    if (name == "printer" || name == "printers") {
        // The default printer and the installed printers (REQ-0321).
        Value created =
            name == "printer" ? make_default_printer(*this) : Value{Nothing{}};
        if (name == "printers") {
            auto data = std::make_shared<InstanceData>();
            data->class_name = "wfcnative";
            data->native = make_printers_collection();
            created = Value{ObjectInstance{std::move(data)}};
        }
        module.variables.emplace(name, std::move(created));
        module.object_variables.insert(name);
        return {&module.variables.at(name), &module};
    }
    if ((name == "app" || name == "clipboard" || name == "screen" ||
         name == "licenses") &&
        class_definitions_.contains("wfc" + name)) {
        // The global service objects: predeclared instances of built-in
        // classes, created on first use unless the program declares its own.
        module.variables.emplace(name, Value{Nothing{}});
        module.object_variables.insert(name);
        module.object_class_names.emplace(name, "wfc" + name);
        module.auto_new_variables.insert(name);
        return {&module.variables.at(name), &module};
    }
    if (name == "calendar" && !module.constants.contains(name)) {
        // The VBA `Calendar` property (REQ-0074) reads as vbCalGreg until set.
        const auto created = module.variables.emplace(name, Value{Integer{0}});
        return {&created.first->second, &module};
    }
    return {};
}

bool Interpreter::in_with_identifier(const std::string& name) {
    return name.starts_with("with.");
}

void Interpreter::set_max_procedure_depth(const std::size_t depth) noexcept {
    max_procedure_depth_ = depth;
}

void Interpreter::set_stack_budget(const char* const base,
                                   const std::size_t budget) noexcept {
    stack_base_ = base;
    stack_budget_ = budget;
}

bool Interpreter::stack_nearly_exhausted() const noexcept {
    if (stack_budget_ == 0U) {
        return false;
    }
    char marker = 0;
    const char* const here = &marker;
    return stack_base_ > here &&
           static_cast<std::size_t>(stack_base_ - here) > stack_budget_;
}

wfc::Evaluation Interpreter::evaluate() {
    auto result = evaluate_program_text();
    result.debug_output = debug_output_;
    if (!result.success) {
        result.partial_output =
            output_;  // what the program printed before it failed
        const auto saved_error = std::move(error_);
        error_ = result;
        const Integer number = runtime_error_number();
        if (number != 0) {
            result.vb_error_number = number;
            result.vb_error_description =
                std::string_view(result.diagnostic).substr(0, 7) == "WFC0300"
                    ? err_description_
                    : vb_error_description(number);
        }
        error_ = saved_error;
    }
    // A PDS program that used the text screen ends on an error with BRUN71's
    // message, on the screen too; what is on the screen is what the program
    // printed after the plain output (ADR-0011).
    if (!result.success && result.vb_error_number != 0 && pds::active()) {
        if (const char* text =
                pds::report_error(static_cast<int>(result.vb_error_number))) {
            result.vb_error_description = text;
        }
    }
    if (std::string screen = pds::finish(); !screen.empty()) {
        auto& printed = result.success ? result.output : result.partial_output;
        if (!printed.empty()) {
            printed.push_back(static_cast<char>(10));
        }
        printed += screen;
    }
    return result;
}

void Interpreter::set_vb_number_spacing(const bool enabled) noexcept {
    vb_number_spacing_ = enabled;
}

void Interpreter::set_app_properties(
    std::map<std::string, std::string> properties) {
    app_properties_ = std::move(properties);
}

std::string Interpreter::failing_module_name() const {
    if (error_source_data_ == nullptr ||
        error_source_data_ == main_source_data_) {
        return {};
    }
    for (const auto& [name, definition] : class_definitions_) {
        if (definition.source.data() == error_source_data_) {
            return definition.display_name;
        }
    }
    return {};
}

bool Interpreter::initialize_program() {
    scan_option_explicit();
    scan_deftypes();
    scan_module_names();
    scan_enum_names();
    scan_udt_types();
    scan_builtin_classes();
    register_type_libraries();
    register_native_types();
    scan_program_constants();
    if (!scan_classes()) {
        return false;
    }
    register_predeclared_instances();
    {
        // The placeholder class behind COM Automation objects (REQ-0286).
        ClassDef com_class;
        com_class.display_name = "Object";
        class_definitions_.try_emplace("wfccom", std::move(com_class));
        ClassDef native_class;
        native_class.display_name = "Object";
        class_definitions_.try_emplace("wfcnative", std::move(native_class));
    }
    const bool scanned = scan_procedures();
    named_constants_ = std::exchange(program_constants_, Scope{});
    return scanned;
}

wfc::Evaluation Interpreter::evaluate_program_text() {
    if (!initialize_program()) {
        return std::move(error_);
    }
    if (!serve_mode_.empty() && !com_serve()) {
        return failure("WFC0300", "cannot start the COM server", 0);
    }
    if (serve_mode_ == "typelib") {
        com_unserve();
        wfc::Evaluation written;
        written.success = true;
        return written;
    }
    skip_program_leading_trivia();
    const bool has_forms = std::any_of(
        class_definitions_.begin(), class_definitions_.end(),
        [](const auto& entry) { return entry.second.form != nullptr; });
    if (at_end() && !has_forms && serve_mode_.empty()) {
        return failure("WFC0001", "expected statement", offset_);
    }
    while (!at_end()) {
        if (!parse_statement()) {
            if (take_pending_jump()) {
                skip_program_leading_trivia();
                continue;
            }
            if (end_requested_) {
                error_ = wfc::Evaluation{};
                break;
            }
            return std::move(error_);
        }
        if (!consume_statement_end()) {
            return std::move(error_);
        }
        skip_program_leading_trivia();
    }

    if (!run_forms_at_exit()) {
        com_unserve();
        return std::move(error_);
    }
    com_serve_loop();
    com_unserve();
    // Terminate any module-level variable still holding the last
    // reference to an instance, the same way a call frame's locals are
    // drained at the end of a call -- but only on this successful
    // completion path; the interpreter is already erroring out on every
    // other return in this function, and running more class-member code
    // during that unwind is more likely to compound the failure than
    // clean up after it.
    const auto drain = [this] {
        if (!drain_scope_instances(module_scope())) {
            return false;
        }
        // REQ-0230: a `Static` Variant local (REQ-0206) can already hold an
        // object reference via `Set` (REQ-0200), persisted on its own
        // procedure's/class-member's `ProcedureDef::statics` -- storage
        // this evaluator never previously drained at all, unlike the
        // module scope just above, so `Class_Terminate` would never run
        // for an instance only ever reachable through one at program end.
        for (auto& [name, definition] : procedures_) {
            if (!drain_scope_instances(definition.statics)) {
                return false;
            }
        }
        for (auto& [class_name, class_def] : class_definitions_) {
            for (auto& [member_name, definition] : class_def.methods) {
                if (!drain_scope_instances(definition.statics)) {
                    return false;
                }
            }
            for (auto& [member_name, definition] : class_def.property_get) {
                if (!drain_scope_instances(definition.statics)) {
                    return false;
                }
            }
            for (auto& [member_name, definition] : class_def.property_let) {
                if (!drain_scope_instances(definition.statics)) {
                    return false;
                }
            }
            for (auto& [member_name, definition] : class_def.property_set) {
                if (!drain_scope_instances(definition.statics)) {
                    return false;
                }
            }
        }
        return true;
    };
    end_requested_ = false;
    if (!drain()) {
        if (!end_requested_) {
            return std::move(error_);
        }
        // `End` in a Terminate handler: the program just ends.
        error_ = wfc::Evaluation{};
    }

    wfc::Evaluation result;
    result.success = true;
    result.output = std::exchange(output_, {});
    return result;
}

bool Interpreter::at_end() const noexcept {
    return offset_ == source_.size();
}

char Interpreter::current() const noexcept {
    return source_[offset_];
}

char Interpreter::peek(const std::size_t ahead) const noexcept {
    const auto index = offset_ + ahead;
    return index < source_.size() ? source_[index] : '\0';
}

void Interpreter::advance() noexcept {
    ++offset_;
}

void Interpreter::skip_horizontal_whitespace() noexcept {
    while (!at_end() && (current() == ' ' || current() == '\t' ||
                         current() == '\f' || current() == '\v')) {
        advance();
    }
}

bool Interpreter::consume_line_break() noexcept {
    if (at_end()) {
        return false;
    }
    if (current() == '\r') {
        advance();
        if (!at_end() && current() == '\n') {
            advance();
        }
        return true;
    }
    if (current() == '\n') {
        advance();
        return true;
    }
    return false;
}

void Interpreter::skip_comment_free_statement_text() noexcept {
    bool in_string = false;
    while (!at_end() && current() != '\r' && current() != '\n') {
        if (current() == '"') {
            in_string = !in_string;
        } else if (!in_string && (current() == ':' || current() == '\'')) {
            break;
        }
        advance();
    }
}

void Interpreter::skip_comment() noexcept {
    while (!at_end() && current() != '\r' && current() != '\n') {
        advance();
    }
}

void Interpreter::skip_program_leading_trivia() noexcept {
    while (true) {
        skip_horizontal_whitespace();
        if (!at_end() && current() == '\'') {
            skip_comment();
        }
        if (!consume_line_break()) {
            return;
        }
    }
}

void Interpreter::skip_rest_of_line() noexcept {
    skip_comment();  // skip_comment already just means "to end of line"
    static_cast<void>(consume_line_break());
}

bool Interpreter::skip_to_matching_end(const std::string_view keyword,
                                       std::size_t& body_end) {
    while (true) {
        skip_program_leading_trivia();
        if (at_end()) {
            return false;
        }
        const auto line_offset = offset_;
        if (consume_keyword("end")) {
            skip_horizontal_whitespace();
            if (consume_keyword(keyword)) {
                body_end = line_offset;
                // Leave the cursor right after "End <keyword>", not
                // past its line break: the caller (parse_statement,
                // when skipping a declaration during the main pass;
                // scan_procedures' own loop, when continuing to scan)
                // is responsible for consuming that statement
                // separator itself, matching every other statement
                // handler in this evaluator.
                return true;
            }
            offset_ = line_offset;
        }
        // `Sub F(): Print 1: End Sub` -- look for a `: End <keyword>` on this
        // line.
        bool in_string = false;
        while (!at_end() && current() != '\r' && current() != '\n') {
            const char ch = current();
            if (ch == '"') {
                in_string = !in_string;
            } else if (!in_string && ch == '\'') {
                break;
            } else if (!in_string && ch == ':') {
                advance();
                skip_horizontal_whitespace();
                const auto end_offset = offset_;
                if (consume_keyword("end")) {
                    skip_horizontal_whitespace();
                    if (consume_keyword(keyword)) {
                        body_end = end_offset;
                        return true;
                    }
                }
                offset_ = end_offset;
                continue;
            }
            advance();
        }
        skip_rest_of_line();
    }
}

bool Interpreter::consume_statement_end() {
    skip_horizontal_whitespace();
    if (pending_next_comma_ && !at_end() && current() == ',') {
        return true;  // `Next j, i`: the enclosing For consumes `, i`.
    }
    if (!at_end() && current() == '\'') {
        skip_comment();
    }
    if (at_end()) {
        return true;
    }
    if (current() == ':') {
        advance();
        return true;
    }
    if (consume_line_break()) {
        return true;
    }
    set_error("WFC0004", "unexpected trailing input", offset_);
    return false;
}

bool Interpreter::consume_case_line_end() {
    skip_horizontal_whitespace();
    if (!at_end() && current() == ':') {
        advance();
        return true;
    }
    return consume_block_line_end();
}

bool Interpreter::consume_loop_header_end() {
    skip_horizontal_whitespace();
    if (!at_end() && current() == ':') {
        advance();
        return true;
    }
    return consume_block_line_end();
}

bool Interpreter::consume_block_line_end() {
    skip_horizontal_whitespace();
    if (!at_end() && current() == '\'') {
        skip_comment();
    }
    if (consume_line_break()) {
        return true;
    }
    set_error("WFC0004", "expected line break", offset_);
    return false;
}

bool Interpreter::consume(const char character) noexcept {
    if (at_end() || current() != character) {
        return false;
    }
    advance();
    return true;
}

bool Interpreter::consume_keyword(const std::string_view keyword) {
    // Fast reject: most calls are made where some other token starts.
    if (keyword != "long") {
        if (offset_ >= source_.size() ||
            ascii_lower(source_[offset_]) != keyword.front()) {
            return false;
        }
    }
    return consume_keyword_slow(keyword);
}

bool Interpreter::consume_keyword_slow(const std::string_view keyword) {
    const auto start = offset_;
    if (keyword == "long") {
        // REQ-0237: an Enum's name is a Long-typed type name, optionally
        // qualified by the module or class that declares it (`Cfg.Mode`).
        std::size_t qualifier_end = offset_;
        while (qualifier_end < source_.size() &&
               is_identifier_part(source_[qualifier_end])) {
            ++qualifier_end;
        }
        if (qualifier_end > offset_ && qualifier_end + 1U < source_.size() &&
            source_[qualifier_end] == '.' &&
            is_identifier_start(source_[qualifier_end + 1U])) {
            std::string qualifier;
            for (std::size_t k = offset_; k < qualifier_end; ++k) {
                qualifier.push_back(ascii_lower(source_[k]));
            }
            if (module_names_.contains(qualifier) ||
                class_definitions_.contains(qualifier) ||
                is_constants_library(qualifier)) {
                offset_ = qualifier_end + 1U;
            }
        }
        for (const auto& enum_name : enum_names_) {
            std::size_t i = 0;
            while (i < enum_name.size() && offset_ + i < source_.size() &&
                   ascii_lower(source_[offset_ + i]) == enum_name[i]) {
                ++i;
            }
            if (i == enum_name.size() &&
                (offset_ + i == source_.size() ||
                 !is_identifier_part(source_[offset_ + i]))) {
                offset_ += i;
                return true;
            }
        }
        // So is an enumeration of the libraries (`As AlignmentConstants`),
        // unless the program has a class of that name.
        std::string name;
        std::size_t end = offset_;
        while (end < source_.size() && is_identifier_part(source_[end])) {
            name.push_back(ascii_lower(source_[end++]));
        }
        if (is_library_enumeration(name) &&
            !class_definitions_.contains(name) &&
            (end == source_.size() || source_[end] != '.')) {
            offset_ = end;
            return true;
        }
        offset_ = start;
    }
    for (const char expected : keyword) {
        if (at_end() || ascii_lower(current()) != expected) {
            offset_ = start;
            return false;
        }
        advance();
    }

    if (!at_end() && is_identifier_part(current())) {
        offset_ = start;
        return false;
    }
    return true;
}

bool Interpreter::at_with_member() const noexcept {
    return !with_names_.empty() && !at_end() && current() == '.' &&
           offset_ + 1 < source_.size() &&
           is_identifier_start(source_[offset_ + 1]);
}

bool Interpreter::at_with_argument() const noexcept {
    return at_with_member() && offset_ > 0U &&
           (source_[offset_ - 1U] == ' ' || source_[offset_ - 1U] == '\t');
}

std::optional<std::string> Interpreter::parse_identifier(
    char* const type_character) {
    // REQ-0236: a leading `.member` inside a With block reads as the
    // With object's hidden variable followed by the member access.
    if (at_with_member()) {
        if (type_character != nullptr) {
            *type_character = '\0';
        }
        return with_names_.back();
    }
    if (at_end() || !is_identifier_start(current())) {
        return std::nullopt;
    }

    const char* const start = source_.data() + offset_;
    std::string identifier;
    do {
        identifier.push_back(ascii_lower(current()));
        advance();
    } while (!at_end() && is_identifier_part(current()));
    if (start != of_module_at_ || identifier != of_module_.name) {
        of_module_ = {};
    }
    // `VBA.Left$(...)`, `Strings.Left`, `Conversion.Int`, ...: the library
    // qualifier is implied; drop it (and a second one: `VBA.Strings.Left`).
    for (int qualifiers = 0; qualifiers < 2; ++qualifiers) {
        static const std::set<std::string, std::less<>> libraries = {
            "vba",
            "strings",
            "math",
            "conversion",
            "datetime",
            "interaction",
            "filesystem",
            "information",
            "fileio",
            "financial",
            "constants",
            "globals",
            "vbruntime",
            "scripting",
            "vbscript_regexp_55",
            "vbscript_regexp_10"};
        if (!at_end() && current() == '.' && offset_ + 1 < source_.size() &&
            is_identifier_start(source_[offset_ + 1]) &&
            type_library_names_.contains(identifier)) {
            // `Lib.Class` names a class of a referenced type library.
            std::size_t probe = offset_ + 1;
            std::string next;
            while (probe < source_.size() &&
                   is_identifier_part(source_[probe])) {
                next.push_back(ascii_lower(source_[probe++]));
            }
            if (class_definitions_.contains(identifier + "." + next)) {
                identifier += "." + next;
                offset_ = probe;
                break;
            }
        }
        if (!at_end() && current() == '.' && offset_ + 1 < source_.size() &&
            is_identifier_start(source_[offset_ + 1]) &&
            (libraries.contains(identifier) ||
             type_library_names_.contains(identifier)) &&
            find_variable(identifier).value == nullptr &&
            !(module_names_.contains(identifier)) &&
            !class_definitions_.contains(identifier) &&
            std::find(enum_names_.begin(), enum_names_.end(), identifier) ==
                enum_names_.end()) {
            advance();
            identifier.clear();
            do {
                identifier.push_back(ascii_lower(current()));
                advance();
            } while (!at_end() && is_identifier_part(current()));
        } else {
            break;
        }
    }
    // `VBRUN.vbCenter`, `MSComctlLib.TabStyleConstants.tabTabs`: so is the
    // library of a constant or of an enumeration.
    if (!at_end() && current() == '.' && is_constants_library(identifier) &&
        find_variable(identifier).value == nullptr) {
        std::size_t end = offset_ + 1U;
        std::string next;
        while (end < source_.size() && is_identifier_part(source_[end])) {
            next.push_back(ascii_lower(source_[end++]));
        }
        if (is_library_enumeration(next) ||
            library_constant(next).has_value()) {
            identifier = std::move(next);
            offset_ = end;
        }
    }
    // REQ-0258: `Module1.Name` -- drop the module qualifier (standard
    // modules share one namespace), unless a variable shadows it.
    if (!module_names_.empty() && !at_end() && current() == '.' &&
        offset_ + 1 < source_.size() &&
        is_identifier_start(source_[offset_ + 1]) &&
        module_names_.contains(identifier) &&
        find_variable(identifier).value == nullptr) {
        const std::string qualifier = identifier;
        advance();
        identifier.clear();
        do {
            identifier.push_back(ascii_lower(current()));
            advance();
        } while (!at_end() && is_identifier_part(current()));
        // `Module1.Colors.Red`: the name of the Enum after the module's.
        if (!at_end() && current() == '.' && offset_ + 1 < source_.size() &&
            is_identifier_start(source_[offset_ + 1]) &&
            std::find(enum_names_.begin(), enum_names_.end(), identifier) !=
                enum_names_.end() &&
            find_variable(identifier).value == nullptr) {
            advance();
            identifier.clear();
            do {
                identifier.push_back(ascii_lower(current()));
                advance();
            } while (!at_end() && is_identifier_part(current()));
        }
        // An Enum of the class itself comes before one of a module.
        const auto own = class_enum_members_.find(own_class_constants());
        of_module_ = {identifier,
                      own != class_enum_members_.end() &&
                          own->second.contains(qualifier + "." + identifier)};
        of_module_at_ = source_.data() + offset_ - identifier.size();
    }
    if (type_character != nullptr) {
        *type_character = '\0';
        const bool bang_access =
            !at_end() && current() == '!' && offset_ + 1 < source_.size() &&
            is_identifier_start(source_[offset_ + 1]) && [&] {
                const auto object = find_variable_raw(identifier);
                return object.value != nullptr &&
                       std::holds_alternative<ObjectInstance>(*object.value);
            }();
        if (!at_end() && !bang_access &&
            strchr("$%&!#@", current()) != nullptr) {
            *type_character = current();
            advance();
        }
    }
    return identifier;
}

bool Interpreter::validate_type_character(const char type_character,
                                          const std::size_t identifier_offset) {
    if (type_character == '\0' || type_character == '$' ||
        type_character == '&' || type_character == '#' ||
        type_character == '!' || type_character == '@' ||
        type_character == '%') {
        return true;
    }
    set_error("WFC0097",
              "type-declaration character requires an unsupported value type",
              identifier_offset);
    return false;
}

std::size_t Interpreter::type_character_index(const char type_character) const {
    if (type_character == '$') {
        return Value{std::string{}}.index();
    }
    if (type_character == '#') {
        return Value{0.0}.index();
    }
    if (type_character == '!') {
        return Value{0.0f}.index();
    }
    if (type_character == '@') {
        return Value{Currency{}}.index();
    }
    if (type_character == '%') {
        return Value{Int16{}}.index();
    }
    return Value{Integer{}}.index();
}

auto Interpreter::parse_type_keyword() -> std::optional<TypeKeywordResult> {
    if (consume_keyword("long")) {
        return TypeKeywordResult{Value{Integer{}}, false};
    }
    if (consume_keyword("integer")) {
        return TypeKeywordResult{Value{Int16{}}, false};
    }
    if (consume_keyword("double")) {
        return TypeKeywordResult{Value{0.0}, false};
    }
    if (consume_keyword("single")) {
        return TypeKeywordResult{Value{0.0f}, false};
    }
    if (consume_keyword("currency")) {
        return TypeKeywordResult{Value{Currency{}}, false};
    }
    if (consume_keyword("date")) {
        return TypeKeywordResult{Value{DateValue{}}, false};
    }
    if (consume_keyword("byte")) {
        return TypeKeywordResult{Value{Byte{}}, false};
    }
    if (consume_keyword("decimal")) {
        return TypeKeywordResult{Value{Decimal{}}, false};
    }
    if (consume_keyword("string")) {
        return TypeKeywordResult{Value{std::string{}}, false};
    }
    if (consume_keyword("boolean")) {
        return TypeKeywordResult{Value{false}, false};
    }
    if (consume_keyword("variant")) {
        return TypeKeywordResult{Value{Empty{}}, true};
    }
    // The VBA enumerations, as types, are Long.
    for (const char* name :
         {"vbmsgboxresult", "vbmsgboxstyle", "vbcomparemethod", "vbtristate",
          "vbvartype", "vbdayofweek", "vbfirstweekofyear", "vbdateformat",
          "vbcalendar", "vbfiletype", "vbstrconv", "vbvarianttype",
          "vbappwinstyle", "vbfileattribute", "vbqueryclose", "vbmodal",
          "vbcalltype", "vbirrtype"}) {
        if (consume_keyword(name)) {
            return TypeKeywordResult{Value{Integer{}}, false};
        }
    }
    // The stdole property types are Long (or Boolean) underneath.
    for (const char* name :
         {"ole_handle", "ole_color", "ole_xpos_pixels", "ole_ypos_pixels",
          "ole_xsize_pixels", "ole_ysize_pixels", "ole_xpos_himetric",
          "ole_ypos_himetric", "ole_xsize_himetric", "ole_ysize_himetric",
          "ole_xpos_containerunits", "ole_ypos_containerunits",
          "ole_xsize_containerunits", "ole_ysize_containerunits"}) {
        if (consume_keyword(name)) {
            return TypeKeywordResult{Value{Integer{}}, false};
        }
    }
    if (consume_keyword("ole_optexclusive") ||
        consume_keyword("ole_canceldefault")) {
        return TypeKeywordResult{Value{false}, false};
    }
    return std::nullopt;
}

auto Interpreter::parse_scalar_object_or_class_type()
    -> std::optional<ResolvedType> {
    skip_horizontal_whitespace();
    if (consume_keyword("object")) {
        return ResolvedType{Value{Nothing{}}.index(), false, true, {}};
    }
    if (const auto type_result = parse_type_keyword()) {
        return ResolvedType{type_result->default_value.index(),
                            type_result->is_variant,
                            false,
                            {}};
    }
    const auto saved_offset = offset_;
    char class_type_character{};
    auto class_name = parse_identifier(&class_type_character);
    if (class_name.has_value() && class_type_character == '\0' && !at_end() &&
        current() == '.') {
        // `Library.Class`: a type of a referenced library or of MSComctlLib.
        const auto before_dot = offset_;
        advance();
        char second_type_character{};
        auto second = parse_identifier(&second_type_character);
        if (second.has_value() && second_type_character == '\0') {
            const std::string qualified = *class_name + "." + *second;
            if (class_definitions_.contains(qualified)) {
                return ResolvedType{Value{Nothing{}}.index(), false, true,
                                    qualified};
            }
            if (*class_name == "vb" && *second != "form") {
                // `VB.Image`, `VB.TextBox`...: an intrinsic control type, which
                // a project class of the same name must not shadow.
                return ResolvedType{Value{Nothing{}}.index(), false, true, {}};
            }
            if (class_definitions_.contains(*second)) {
                return ResolvedType{Value{Nothing{}}.index(), false, true,
                                    std::move(*second)};
            }
        }
        offset_ = before_dot;
    }
    if (class_name.has_value() && class_type_character == '\0' &&
        class_definitions_.contains(*class_name)) {
        return ResolvedType{Value{Nothing{}}.index(), false, true,
                            std::move(*class_name)};
    }
    offset_ = saved_offset;
    return std::nullopt;
}

std::optional<bool> Interpreter::parse_function_array_return_marker(
    const ResolvedType& type_result, const std::size_t type_offset) {
    skip_horizontal_whitespace();
    if (at_end() || current() != '(') {
        return false;
    }
    static_cast<void>(type_result);
    static_cast<void>(type_offset);
    advance();
    skip_horizontal_whitespace();
    if (!consume(')')) {
        set_error("WFC0150", "expected closing parenthesis", offset_);
        return std::nullopt;
    }
    return true;
}

bool Interpreter::type_character_matches(const Value& value,
                                         const char type_character,
                                         const std::size_t identifier_offset) {
    if (type_character == '\0') {
        return true;
    }
    if (!validate_type_character(type_character, identifier_offset)) {
        return false;
    }
    if (value.index() == type_character_index(type_character)) {
        return true;
    }
    set_error("WFC0016", "identifier type-declaration character mismatch",
              identifier_offset);
    return false;
}

bool Interpreter::resolve_default_value(Value& value,
                                        const std::size_t offset) {
    const auto* holder = std::get_if<ObjectInstance>(&value);
    if (holder == nullptr || !execute_ || holder->data == nullptr) {
        return true;
    }
    if (holder->data->com != nullptr) {
        com_default_value(value);
        return true;
    }
    if (holder->data->native != nullptr &&
        holder->data->class_name == "wfcnative") {
        const auto kept = holder->data;
        auto resolved = native_get_member(*kept, "_default", offset);
        if (resolved.has_value()) {
            value = std::move(*resolved);
        } else {
            error_ = wfc::Evaluation{};  // no default property: keep object
        }
        return true;
    }
    const auto class_iterator =
        class_definitions_.find(holder->data->class_name);
    if (class_iterator == class_definitions_.end() ||
        class_iterator->second.is_udt ||
        class_iterator->second.default_member.empty()) {
        return true;
    }
    const auto& class_def = class_iterator->second;
    if (const auto field =
            holder->data->fields.variables.find(class_def.default_member);
        field != holder->data->fields.variables.end() &&
        class_def.fields.contains(class_def.default_member)) {
        const Value fetched = field->second;  // the default field's value
        value = fetched;
        return true;
    }
    const ProcedureDef* definition = nullptr;
    if (const auto method = class_def.methods.find(class_def.default_member);
        method != class_def.methods.end()) {
        definition = &method->second;
    } else if (const auto getter =
                   class_def.property_get.find(class_def.default_member);
               getter != class_def.property_get.end()) {
        definition = &getter->second;
    }
    if (definition == nullptr) {
        return true;
    }
    const auto instance =
        holder->data;  // keep the object alive across the call
    auto result = invoke_definition(*definition, class_def.default_member, {},
                                    offset, class_def.source, instance.get());
    if (!result.has_value()) {
        return false;
    }
    value = std::move(*result);
    return true;
}

// Collection and Dictionary are not classes of the program: their errors are
// those of a library.
bool Interpreter::is_library_collection(const std::string& class_name) {
    return class_name == "collection" || class_name == "dictionary" ||
           class_name == "wfcdictionary";
}

bool Interpreter::let_value(Value& value, const std::size_t offset) {
    if (!execute_) {
        return true;
    }
    if (std::holds_alternative<Nothing>(value)) {
        return raise_runtime(91, vb_error_description(91), offset);
    }
    const auto* holder = std::get_if<ObjectInstance>(&value);
    if (holder == nullptr || holder->data == nullptr) {
        return true;
    }
    const auto instance = holder->data;  // kept alive across the calls
    if (instance->com != nullptr) {
        return com_let_value(value, offset);
    }
    if (instance->native != nullptr && instance->native->default_is_indexed()) {
        return raise_runtime(450, vb_error_description(450), offset);
    }
    if (instance->native != nullptr && instance->class_name == "wfcnative") {
        auto result = native_get_member(*instance, "_default", offset);
        if (!result.has_value()) {
            return false;
        }
        value = std::move(*result);
        // The Picture of a PictureBox or Image gives its Handle.
        if (const auto* inner = std::get_if<ObjectInstance>(&value);
            inner != nullptr && inner->data != nullptr &&
            inner->data->native != nullptr &&
            inner->data->native->is_picture()) {
            const auto picture = inner->data;
            result = native_get_member(*picture, "_default", offset);
            if (!result.has_value()) {
                return false;
            }
            value = std::move(*result);
        }
        return true;
    }
    const auto definition = class_definitions_.find(instance->class_name);
    if (definition == class_definitions_.end() || definition->second.is_udt) {
        return true;
    }
    const auto& class_def = definition->second;
    if (class_def.default_member.empty()) {
        return raise_runtime(438, vb_error_description(438), offset);
    }
    const ProcedureDef* routine = nullptr;
    if (const auto method = class_def.methods.find(class_def.default_member);
        method != class_def.methods.end()) {
        routine = &method->second;
    } else if (const auto getter =
                   class_def.property_get.find(class_def.default_member);
               getter != class_def.property_get.end()) {
        routine = &getter->second;
    }
    if (routine != nullptr && !routine->parameters.empty() &&
        !routine->parameters.front().is_optional &&
        !routine->parameters.front().is_param_array) {
        const Integer number =
            is_library_collection(instance->class_name) ? 450 : 449;
        return raise_runtime(number, vb_error_description(number), offset);
    }
    return resolve_default_value(value, offset);
}

bool Interpreter::operand_value(Value& value, const std::size_t offset,
                                const bool from_variant) {
    if (execute_ && from_variant && std::holds_alternative<Nothing>(value)) {
        return raise_runtime(13, vb_error_description(13), offset);
    }
    return let_value(value, offset);
}

std::string Interpreter::runtime_error_message(const Integer number) {
    // Measured (statement probe, "error messages ..."): the messages of the
    // Printer and Clipboard objects and of the common dialog are not in the
    // runtime, so Error(n) and Err.Raise n give the general one for them.
    switch (number) {
        case 483:
        case 485:
        case 486:
        case 520:
        case 521:
        case 31001:
            return "Application-defined or object-defined error";
        default:
            return vb_error_description(number);
    }
}

std::string Interpreter::vb_error_description(const Integer number) {
    switch (number) {
        case 0:
            return {};
#define WFC_ERROR_TEXT(code, text) \
    case code:                     \
        return text;
#include "error_texts.inc"
#undef WFC_ERROR_TEXT
        case 31001:
            return "Out of memory";
        default:
            return "Application-defined or object-defined error";
    }
}

Integer Interpreter::runtime_error_number() const {
    const std::string_view code =
        std::string_view(error_.diagnostic).substr(0, 7);
    if (code == "WFC0300") {
        return err_number_;
    }
    if (code == "WFC0016" || code == "WFC0007" || code == "WFC0018" ||
        code == "WFC0019" || code == "WFC0020" || code == "WFC0073" ||
        code == "WFC0086" || code == "WFC0087" || code == "WFC0088" ||
        code == "WFC0095" || code == "WFC0098" || code == "WFC0103" ||
        code == "WFC0105" || code == "WFC0060" || code == "WFC0053" ||
        code == "WFC0021" || code == "WFC0099") {
        return 13;  // Type mismatch
    }
    if (code == "WFC0142") {
        return 438;  // Object doesn't support this property or method
    }
    if (code == "WFC0136" || code == "WFC0107") {
        return 424;  // Object required
    }
    if (code == "WFC0008") {
        return 11;
    }
    if (code == "WFC0009" || code == "WFC0047") {
        return 6;
    }
    if (code == "WFC0111" || code == "WFC0115") {
        return 9;
    }
    if (code == "WFC0106" &&
        error_.diagnostic.find("Set requires") != std::string::npos) {
        return 424;
    }
    if (code == "WFC0137") {
        return 13;
    }
    if (code == "WFC0106" || code == "WFC0108") {
        return 91;
    }
    if (code == "WFC0104") {
        return 94;
    }
    if (code == "WFC0089" || code == "WFC0101" || code == "WFC0075" ||
        code == "WFC0078" || code == "WFC0076" || code == "WFC0077" ||
        code == "WFC0079" || code == "WFC0080" || code == "WFC0082" ||
        code == "WFC0083" || code == "WFC0091" || code == "WFC0092" ||
        code == "WFC0094" || code == "WFC0096") {
        return 5;
    }
    if (code == "WFC0148" || code == "WFC0151") {
        return 9;
    }
    if (code == "WFC0123") {
        return 28;
    }
    return 0;
}

bool Interpreter::raise_runtime(const Integer number,
                                const std::string& description,
                                const std::size_t offset) {
    err_number_ = number;
    err_erl_ = erl_;
    err_description_ = description;
    err_source_ = program_name();
    err_help_file_.clear();
    err_help_context_ = 0;
    set_error("WFC0300", description, offset);
    return false;
}

const std::string& Interpreter::program_name() const {
    return project_name_.empty() ? current_program().name : project_name_;
}

void Interpreter::reset_err_object() {
    err_number_ = 0;
    err_description_.clear();
    err_source_.clear();
    err_help_file_.clear();
    err_help_context_ = 0;
}

void Interpreter::set_error(const std::string_view code,
                            const std::string_view message,
                            const std::size_t offset) {
    if (code == "WFC0135" && execute_) {
        // An unknown member reached at run time is a catchable "Object doesn't
        // support..."
        err_number_ = 438;
        err_erl_ = erl_;
        err_description_ = "Object doesn't support this property or method";
        err_source_ = program_name();
        err_help_file_.clear();
        err_help_context_ = 0;
        error_ = failure("WFC0300", err_description_, offset);
        error_source_data_ = source_.data();
        return;
    }
    error_ = failure(code, message, offset);
    error_source_data_ = source_.data();
}

}  // namespace wfc::detail
