#include "interface_model.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>
#include <set>
#include <sstream>
#include <utility>

#include "../compiler/lexer.hpp"
#include "wfc/evaluator.hpp"

#include "../interpreter/library_constants.hpp"
#include "../interpreter/vb_text.hpp"

namespace wfc::activex {

namespace {

using compiler::Token;
using compiler::TokenKind;

[[nodiscard]] std::string lower(std::string text) {
    for (auto& c : text) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return text;
}

// The attributes of a class file, which the loader takes out of the source.
struct Attributes final {
    std::map<std::string, std::string> of_class;
    // member (lower case) -> attribute (lower case) -> value
    std::map<std::string, std::map<std::string, std::string>> of_member;

    [[nodiscard]] bool flag(const std::string& name) const {
        const auto found = of_class.find(name);
        return found != of_class.end() && lower(found->second) == "true";
    }
};

[[nodiscard]] Attributes read_attributes(const std::string& raw) {
    Attributes result;
    std::istringstream lines(raw);
    std::string line;
    while (std::getline(lines, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) {
            line.pop_back();
        }
        const std::string head = "attribute ";
        const auto start = line.find_first_not_of(" \t");
        const auto equals = line.find('=');
        if (start == std::string::npos || equals == std::string::npos ||
            lower(line.substr(start, head.size())) != head) {
            continue;
        }
        std::string name =
            lower(line.substr(start + head.size(), equals - start - 10U));
        while (!name.empty() && name.back() == ' ') {
            name.pop_back();
        }
        std::string value = line.substr(equals + 1U);
        value.erase(0, std::min(value.find_first_not_of(' '), value.size()));
        if (value.size() >= 2U && value.front() == '"' && value.back() == '"') {
            std::string plain;
            for (std::size_t i = 1; i + 1U < value.size(); ++i) {
                plain += value[i];
                if (value[i] == '"' && value[i + 1U] == '"') {
                    ++i;
                }
            }
            value = std::move(plain);
        }
        if (const auto dot = name.find('.'); dot != std::string::npos) {
            result.of_member[name.substr(0, dot)][name.substr(dot + 1U)] =
                value;
        } else {
            result.of_class.emplace(name, value);
        }
    }
    return result;
}

struct Names final {
    std::map<std::string, std::string> public_classes;   // lower -> as written
    std::map<std::string, std::string> private_classes;  // also the forms
    std::map<std::string, std::string> enums;            // of public classes
    std::set<std::string> types;                         // the Types
};

class Reader final {
public:
    Reader(const ClassText& text, const Names& names,
           const std::map<std::string, std::int64_t>& constants,
           ModelError& error)
        : text_(text), names_(names), constants_(constants), error_(error) {
        auto lexed = compiler::tokenize(text.source, 2000);
        tokens_ = std::move(lexed.tokens);
        if (tokens_.empty() || tokens_.back().kind != TokenKind::end_of_file) {
            tokens_.emplace_back();
        }
    }

    void read(ClassInfo& info, std::vector<EnumInfo>& enums) {
        attributes_ = read_attributes(text_.raw);
        std::vector<MemberInfo> variables;
        while (!at_end() && error_.text.empty()) {
            statement(info, variables, enums);
            next_statement();
        }
        info.members.insert(info.members.begin(), variables.begin(),
                            variables.end());
        for (auto& member : info.members) {
            const auto found = attributes_.of_member.find(lower(member.name));
            if (found == attributes_.of_member.end()) {
                continue;
            }
            const auto& values = found->second;
            if (const auto at = values.find("vb_description");
                at != values.end()) {
                member.description = at->second;
            } else if (const auto of_variable =
                           values.find("vb_vardescription");
                       of_variable != values.end()) {
                member.description = of_variable->second;
            }
            for (const char* const id : {"vb_usermemid", "vb_varusermemid"}) {
                if (const auto at = values.find(id); at != values.end()) {
                    member.user_id =
                        std::strtol(at->second.c_str(), nullptr, 10);
                }
            }
            if (const auto at = values.find("vb_memberflags");
                at != values.end()) {
                member.hidden =
                    (std::strtol(at->second.c_str(), nullptr, 16) & 0x40) != 0;
            }
        }
    }

private:
    [[nodiscard]] const Token& current() const { return tokens_[at_]; }
    [[nodiscard]] bool at_end() const {
        return current().kind == TokenKind::end_of_file;
    }
    void next() {
        if (!at_end()) {
            ++at_;
        }
    }
    [[nodiscard]] bool ends() const {
        return at_end() || current().kind == TokenKind::end_of_statement;
    }
    void next_statement() {
        while (!ends()) {
            next();
        }
        next();
    }
    [[nodiscard]] bool word(const std::string_view text) const {
        return current().kind == TokenKind::identifier &&
               current().text == text;
    }
    bool take(const std::string_view text) {
        if (word(text)) {
            next();
            return true;
        }
        return false;
    }
    [[nodiscard]] bool symbol(const std::string_view text) const {
        return current().kind == TokenKind::symbol && current().text == text;
    }
    bool take_symbol(const std::string_view text) {
        if (symbol(text)) {
            next();
            return true;
        }
        return false;
    }
    void fail(const std::string& text) {
        if (error_.text.empty()) {
            error_ = ModelError{text, text_.file, current().line};
        }
    }

    // A declared name: the type of its suffix (`Count%`) goes to `type`.
    [[nodiscard]] std::string declared_name(std::optional<TypeRef>& type) {
        std::string name = current().spelling;
        next();
        constexpr std::array<std::pair<char, Kind>, 6> suffixes{{
            {'%', Kind::integer},
            {'&', Kind::long_integer},
            {'!', Kind::single_precision},
            {'#', Kind::double_precision},
            {'@', Kind::currency},
            {'$', Kind::string},
        }};
        for (const auto& [mark, kind] : suffixes) {
            if (name.size() > 1U && name.back() == mark) {
                name.pop_back();
                type = TypeRef{kind, {}, false};
                break;
            }
        }
        return name;
    }

    // The type of a name without one: `DefLng A-Z`, else Variant.
    [[nodiscard]] TypeRef implied(const std::string& name) const {
        const char first = lower(name).front();
        for (const auto& [from, to, kind] : defaults_) {
            if (first >= from && first <= to) {
                return TypeRef{kind, {}, false};
            }
        }
        return TypeRef{};
    }

    void default_types(const std::string& keyword) {
        static const std::map<std::string, Kind> kinds{
            {"defbool", Kind::boolean},
            {"defbyte", Kind::byte},
            {"defint", Kind::integer},
            {"deflng", Kind::long_integer},
            {"defcur", Kind::currency},
            {"defsng", Kind::single_precision},
            {"defdbl", Kind::double_precision},
            {"defdate", Kind::date},
            {"defstr", Kind::string},
            {"defobj", Kind::object},
            {"defvar", Kind::variant}};
        const auto kind = kinds.find(keyword);
        if (kind == kinds.end()) {
            return;
        }
        next();
        while (!ends()) {
            const char from = current().text.front();
            char to = from;
            next();
            if (take_symbol("-") && !ends()) {
                to = current().text.front();
                next();
            }
            defaults_.push_back({from, to, kind->second});
            take_symbol(",");
        }
    }

    // What follows `As`.
    [[nodiscard]] TypeRef named_type() {
        static const std::map<std::string, Kind> builtin{
            {"byte", Kind::byte},
            {"integer", Kind::integer},
            {"long", Kind::long_integer},
            {"single", Kind::single_precision},
            {"double", Kind::double_precision},
            {"currency", Kind::currency},
            {"date", Kind::date},
            {"string", Kind::string},
            {"boolean", Kind::boolean},
            {"variant", Kind::variant},
            {"object", Kind::object},
            {"iunknown", Kind::unknown}};
        std::string spelled = current().spelling;
        std::string name = current().text;
        next();
        bool qualified = false;
        while (take_symbol(".")) {
            qualified = name != lower(library_);
            name = current().text;
            spelled = current().spelling;
            next();
        }
        if (const auto found = builtin.find(name); found != builtin.end()) {
            return TypeRef{found->second, {}, false};
        }
        if (!qualified) {
            if (const auto found = names_.public_classes.find(name);
                found != names_.public_classes.end()) {
                return TypeRef{Kind::project_class, found->second, false};
            }
            if (names_.private_classes.contains(name)) {
                fail(
                    "a public member of a public class uses the private "
                    "class '" +
                    spelled + "'; make the class public or use Object");
                return {};
            }
            if (const auto found = names_.enums.find(name);
                found != names_.enums.end()) {
                return TypeRef{Kind::project_enum, found->second, false};
            }
            if (names_.types.contains(name)) {
                fail("a public member of a public class uses the type '" +
                     spelled +
                     "'; a user-defined type in the interface of an ActiveX "
                     "DLL is not supported yet");
                return {};
            }
        }
        // An enum is a whole number wherever it is declared; anything else
        // of another library is an object, which callers reach through
        // IDispatch.
        const auto last =
            name.substr(std::min(name.size(), name.rfind('.') + 1U));
        if (constants_.contains("enum " + name) ||
            wfc::detail::is_library_enumeration(last) || last == "vbtristate" ||
            last == "vbdateformat" || last == "vbappwinstyle" ||
            last == "vbqueryclose") {
            return TypeRef{Kind::long_integer, {}, false};
        }
        return TypeRef{Kind::object, {}, false};
    }

    [[nodiscard]] std::optional<Constant> constant_value() {
        double sign = 1.0;
        while (symbol("-") || symbol("+")) {
            sign = symbol("-") ? -sign : sign;
            next();
        }
        const Token token = current();
        std::string name = token.text;
        next();
        if (token.kind == TokenKind::integer) {
            return Constant{sign * static_cast<double>(token.number)};
        }
        if (token.kind == TokenKind::real || token.kind == TokenKind::date) {
            return Constant{sign * std::strtod(token.text.c_str(), nullptr)};
        }
        if (token.kind == TokenKind::string) {
            return Constant{token.text};
        }
        if (token.kind != TokenKind::identifier) {
            return std::nullopt;
        }
        if (name == "true") {
            return Constant{-1.0};
        }
        if (name == "false" || name == "nothing" || name == "empty") {
            return Constant{0.0};
        }
        if (name == "vbnullstring") {
            return Constant{std::string{}};
        }
        while (take_symbol(".")) {
            name += "." + current().text;
            next();
        }
        for (const std::string& key :
             {lower(text_.name) + ":" + name, name,
              name.substr(std::min(name.size(), name.rfind('.') + 1U))}) {
            if (const auto found = constants_.find(key);
                found != constants_.end()) {
                return Constant{sign * static_cast<double>(found->second)};
            }
            // Visual Basic's own: vbTextCompare, VbCompareMethod.vbTextCompare.
            if (const auto own = wfc::detail::vba_constant_value(key)) {
                return Constant{sign * static_cast<double>(*own)};
            }
            if (const auto shared = wfc::detail::library_constant(key)) {
                return Constant{sign * static_cast<double>(*shared)};
            }
        }
        return std::nullopt;
    }

    [[nodiscard]] std::vector<ParameterInfo> parameters() {
        std::vector<ParameterInfo> list;
        if (!take_symbol("(")) {
            return list;
        }
        while (!ends() && !symbol(")")) {
            ParameterInfo item;
            item.is_optional = take("optional");
            item.by_value = take("byval");
            if (!item.by_value) {
                static_cast<void>(take("byref"));
            }
            item.is_param_array = take("paramarray");
            std::optional<TypeRef> type;
            item.name = declared_name(type);
            bool is_array = false;
            if (take_symbol("(")) {
                take_symbol(")");
                is_array = true;
            }
            if (take("as")) {
                type = named_type();
            }
            item.type = type.value_or(implied(item.name));
            item.type.is_array = is_array;
            if (take_symbol("=")) {
                item.default_value = constant_value();
                if (!item.default_value || !(symbol(",") || symbol(")"))) {
                    fail("the default value of '" + item.name +
                         "' must be a literal, an enum member or a whole "
                         "number constant in the interface of an ActiveX DLL");
                    return list;
                }
            }
            list.push_back(std::move(item));
            if (!take_symbol(",")) {
                break;
            }
        }
        take_symbol(")");
        return list;
    }

    void skip_to_end(const std::string_view what) {
        while (!at_end()) {
            next_statement();
            if (word("end") && tokens_[at_ + 1U].text == what) {
                return;
            }
        }
    }

    void statement(ClassInfo& info, std::vector<MemberInfo>& variables,
                   std::vector<EnumInfo>& enums) {
        if (current().kind != TokenKind::identifier) {
            return;
        }
        default_types(current().text);
        bool is_public = false;
        bool qualified = false;
        bool variable = false;
        for (;;) {
            if (take("public")) {
                is_public = true;
                qualified = true;
            } else if (word("private") || word("friend")) {
                next();
                qualified = true;
            } else if (take("static")) {
                continue;
            } else if (take("dim")) {
                variable = true;
            } else if (take("withevents")) {
                variable = true;
            } else {
                break;
            }
        }
        // A procedure without a word for it is public; a variable is not.
        const bool shown = is_public || !qualified;
        MemberInfo member;
        member.line = current().line;
        if (take("implements")) {
            std::string name = current().spelling;
            next();
            while (take_symbol(".")) {
                name = current().spelling;
                next();
            }
            info.implements.push_back(std::move(name));
            return;
        }
        if (word("declare") || word("const") || word("option") ||
            word("attribute")) {
            return;
        }
        if (take("event")) {
            std::optional<TypeRef> none;
            member.name = declared_name(none);
            member.parameters = parameters();
            info.events.push_back(std::move(member));
            return;
        }
        if (take("enum")) {
            enumeration(shown, enums);
            return;
        }
        if (take("type")) {
            skip_to_end("type");
            return;
        }
        for (const char* const kind : {"sub", "function", "property"}) {
            if (variable || !word(kind)) {
                continue;
            }
            next();
            procedure(kind, shown, std::move(member), info);
            skip_to_end(kind);
            return;
        }
        if (is_public) {
            fields(variables);
        }
    }

    void enumeration(const bool shown, std::vector<EnumInfo>& enums) {
        EnumInfo item;
        item.name = current().spelling;
        const std::string key = current().text;
        next_statement();
        while (!at_end() &&
               !(word("end") && tokens_[at_ + 1U].text == "enum")) {
            if (current().kind == TokenKind::identifier) {
                const auto found = constants_.find(key + "." + current().text);
                if (found != constants_.end()) {
                    item.members.emplace_back(
                        current().spelling,
                        static_cast<std::int32_t>(found->second));
                }
            }
            next_statement();
        }
        if (shown) {
            enums.push_back(std::move(item));
        }
    }

    void procedure(const std::string& kind, const bool shown, MemberInfo member,
                   ClassInfo& info) {
        if (kind == "property") {
            member.kind = word("get")   ? MemberKind::get
                          : word("let") ? MemberKind::let
                                        : MemberKind::set;
            next();
        }
        if (!shown) {
            return;
        }
        std::optional<TypeRef> result;
        member.name = declared_name(result);
        member.parameters = parameters();
        if (take("as")) {
            result = named_type();
        }
        if (take_symbol("(") && result) {
            result->is_array = true;
        }
        if (kind == "function" || member.kind == MemberKind::get) {
            member.result = result.value_or(implied(member.name));
        }
        info.members.push_back(std::move(member));
    }

    // `Public A As Long, B As Item`: a property each, Get then Let (or Set).
    void fields(std::vector<MemberInfo>& variables) {
        while (current().kind == TokenKind::identifier) {
            MemberInfo get;
            get.line = current().line;
            get.kind = MemberKind::get;
            get.is_variable = true;
            std::optional<TypeRef> type;
            get.name = declared_name(type);
            if (symbol("(")) {
                fail("'" + get.name +
                     "': an array cannot be a public variable of a class");
                return;
            }
            if (take("as")) {
                static_cast<void>(take("new"));
                type = named_type();
                if (take_symbol("*")) {
                    fail("'" + get.name +
                         "': a fixed-length String cannot be a public "
                         "variable of a class");
                    return;
                }
            }
            get.result = type.value_or(implied(get.name));
            MemberInfo put = get;
            ParameterInfo value;
            value.type = *get.result;
            value.by_value = get.result->kind != Kind::variant;
            value.by_address = !value.by_value;
            put.result.reset();
            put.parameters.push_back(value);
            const Kind kind = get.result->kind;
            const bool is_object = kind == Kind::object ||
                                   kind == Kind::unknown ||
                                   kind == Kind::project_class;
            variables.push_back(get);
            if (!is_object) {
                put.kind = MemberKind::let;
                variables.push_back(put);
            }
            if (is_object || kind == Kind::variant) {
                put.kind = MemberKind::set;
                variables.push_back(put);
            }
            if (!take_symbol(",")) {
                break;
            }
        }
    }

    struct DefaultType final {
        char from;
        char to;
        Kind kind;
    };

    const ClassText& text_;
    const Names& names_;
    const std::map<std::string, std::int64_t>& constants_;
    ModelError& error_;
    std::string library_;
    Attributes attributes_;
    std::vector<DefaultType> defaults_;
    std::vector<Token> tokens_;
    std::size_t at_{};
};

constexpr long kNewEnumId = -4;

// The names of the Enums and Types a class declares publicly.
void collect(const ClassText& text, const bool is_public, Names& names) {
    const auto lexed = compiler::tokenize(text.source, 2000);
    for (std::size_t i = 0; i + 1U < lexed.tokens.size(); ++i) {
        const auto& token = lexed.tokens[i];
        const bool first =
            i == 0U ||
            lexed.tokens[i - 1U].kind == TokenKind::end_of_statement ||
            lexed.tokens[i - 1U].text == "public" ||
            lexed.tokens[i - 1U].text == "private";
        if (token.kind != TokenKind::identifier || !first ||
            lexed.tokens[i + 1U].kind != TokenKind::identifier) {
            continue;
        }
        if (token.text == "type") {
            names.types.insert(lexed.tokens[i + 1U].text);
        } else if (token.text == "enum" && is_public &&
                   !(i > 0U && lexed.tokens[i - 1U].text == "private")) {
            names.enums.emplace(lexed.tokens[i + 1U].text,
                                lexed.tokens[i + 1U].spelling);
        }
    }
}

}  // namespace

LibraryInfo read_library(const std::string& name,
                         const std::string& description,
                         const std::vector<ClassText>& classes,
                         const std::map<std::string, std::int64_t>& constants,
                         ModelError& error) {
    LibraryInfo library;
    library.name = name;
    library.description = description;
    Names names;
    std::vector<std::pair<const ClassText*, Attributes>> exposed;
    for (const auto& item : classes) {
        auto attributes = read_attributes(item.raw);
        const bool is_public = !item.is_form && attributes.flag("vb_exposed");
        (is_public ? names.public_classes : names.private_classes)
            .emplace(lower(item.name), item.name);
        collect(item, is_public, names);
        if (is_public) {
            exposed.emplace_back(&item, std::move(attributes));
        }
    }
    for (const auto& [item, attributes] : exposed) {
        ClassInfo info;
        info.name = item->name;
        info.creatable = attributes.flag("vb_creatable");
        info.global = attributes.flag("vb_globalnamespace");
        if (const auto text = attributes.of_class.find("vb_description");
            text != attributes.of_class.end()) {
            info.description = text->second;
        }
        Reader reader(*item, names, constants, error);
        reader.read(info, library.enums);
        if (!error.text.empty()) {
            return library;
        }
        for (auto& member : info.members) {
            // `NewEnum`: the loader reads `As IUnknown` as `As Object`.
            if (member.user_id == kNewEnumId && member.result &&
                member.result->kind == Kind::object) {
                member.result->kind = Kind::unknown;
            }
        }
        library.classes.push_back(std::move(info));
    }
    if (library.classes.empty()) {
        error.text =
            "an ActiveX DLL needs a public class (an Instancing other than "
            "Private)";
    }
    return library;
}

}  // namespace wfc::activex
