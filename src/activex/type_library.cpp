#include "type_library.hpp"

#if defined(_WIN32) && !defined(__WINE__)

#define NOMINMAX
#include <windows.h>
// The order matters: windows.h comes first.
#include <oleauto.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <utility>

#include "../com_server.hpp"
#include "com_support.hpp"

namespace wfc::activex {

namespace {

[[nodiscard]] std::string lower(std::string text) {
    for (auto& c : text) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return text;
}

// Ids derived from names: the same project gives the same ids in every
// build, without a registry or a side file.
[[nodiscard]] GUID guid_from(const std::string& text) {
    GUID guid{};
    CLSIDFromString(widen(wfc::clsid_for_progid(text)).c_str(), &guid);
    return guid;
}

// The functions of a dual interface follow the seven of IDispatch.
constexpr int kFirstSlot = 7;
// The high word of the ids of the slots an earlier build left empty.
constexpr MEMBERID kGapIds = 0x6004;

// A function of an interface as a client sees it.
struct FunctionShape final {
    std::string name;
    INVOKEKIND kind{INVOKE_FUNC};
    MEMBERID id{};
    int slot{};
    std::string signature;
};

struct InterfaceShape final {
    GUID iid{};
    std::vector<GUID> previous;  // ids that the same vtable also answers to
    std::vector<FunctionShape> functions;

    // Everything a client compiled against it relies on.
    [[nodiscard]] std::string text() const {
        std::string all;
        for (const auto& item : functions) {
            all += std::to_string(item.slot) + ' ' + std::to_string(item.id) +
                   ' ' + std::to_string(item.kind) + ' ' + lower(item.name) +
                   item.signature + '\n';
        }
        return all;
    }
};

struct ClassShape final {
    GUID clsid{};
    InterfaceShape face;
    InterfaceShape events;
};

// A record and what a client relies on: its fields and their types.
struct RecordShape final {
    GUID id{};
    std::string text;
};

struct LibraryShape final {
    GUID id{};
    std::map<std::string, ClassShape> classes;   // by lower-case name
    std::map<std::string, RecordShape> records;  // the same
};

[[nodiscard]] GUID library_of(ITypeInfo* const info) {
    GUID id{};
    ComPointer<ITypeLib> library;
    UINT index = 0;
    TLIBATTR* attributes = nullptr;
    if (SUCCEEDED(info->GetContainingTypeLib(library.put(), &index)) &&
        SUCCEEDED(library->GetLibAttr(&attributes))) {
        id = attributes->guid;
        library->ReleaseTLibAttr(attributes);
    }
    return id;
}

[[nodiscard]] std::string record_text(ITypeInfo* record);

[[nodiscard]] std::string type_text(ITypeInfo* const info,
                                    const TYPEDESC& type) {
    if (type.vt == VT_PTR) {
        // A pointer to a class of another library is a plain object, as the
        // writer declares it; Visual Basic points to IUnknown of `stdole`.
        const std::string target = type_text(info, *type.lptdesc);
        return target == "foreign"   ? std::string("object")
               : target == "unknown" ? std::to_string(VT_UNKNOWN)
                                     : target + "*";
    }
    if (type.vt == VT_SAFEARRAY) {
        return "array(" + type_text(info, *type.lptdesc) + ")";
    }
    if (type.vt == VT_CARRAY) {
        const ARRAYDESC& array = *type.lpadesc;
        std::string text = type_text(info, array.tdescElem);
        for (USHORT d = 0; d < array.cDims; ++d) {
            text += "[" + std::to_string(array.rgbounds[d].lLbound) + ":" +
                    std::to_string(array.rgbounds[d].cElements) + "]";
        }
        return text;
    }
    if (type.vt == VT_DISPATCH) {
        return "object";
    }
    if (type.vt != VT_USERDEFINED) {
        return std::to_string(type.vt);
    }
    ComPointer<ITypeInfo> target;
    if (FAILED(info->GetRefTypeInfo(type.hreftype, target.put()))) {
        return "?";
    }
    if (library_of(target.get()) != library_of(info)) {
        const TypeAttributes attributes(target.get());
        return attributes->typekind == TKIND_ENUM ? std::to_string(VT_I4)
               : attributes->guid == IID_IUnknown ? "unknown"
                                                  : "foreign";
    }
    // Who uses a record relies on what is in it.
    return lower(name_of(target.get())) + record_text(target.get());
}

// The fields of a record; empty for any other type.
std::string record_text(ITypeInfo* const record) {
    const TypeAttributes attributes(record);
    if (attributes->typekind != TKIND_RECORD) {
        return {};
    }
    std::string text = "{";
    for (UINT i = 0; i < attributes->cVars; ++i) {
        const VariableDescription field(record, i);
        text += lower(name_of(record, field->memid)) + ' ' +
                type_text(record, field->elemdescVar.tdesc) + ';';
    }
    return text + "}";
}

[[nodiscard]] InterfaceShape describe(ITypeInfo* const declared) {
    InterfaceShape shape;
    const ComPointer<ITypeInfo> info = vtable_of(declared);
    const TypeAttributes attributes(info.get());
    shape.iid = attributes->guid;
    ComPointer<ITypeInfo2> info2;
    if (SUCCEEDED(info->QueryInterface(
            IID_ITypeInfo2, reinterpret_cast<void**>(info2.put())))) {
        VARIANT value;
        VariantInit(&value);
        if (SUCCEEDED(info2->GetCustData(kPreviousInterfaces, &value)) &&
            value.vt == VT_BSTR && value.bstrVal != nullptr) {
            shape.previous = guids_in(value.bstrVal);
        }
        VariantClear(&value);
    }
    const bool is_vtable = attributes->typekind == TKIND_INTERFACE;
    constexpr int cell = sizeof(void*);
    for (UINT i = 0; i < attributes->cFuncs; ++i) {
        const FunctionDescription function(info.get(), i);
        if (is_vtable && (function->oVft < kFirstSlot * cell ||
                          (function->memid >> 16) == kGapIds)) {
            continue;
        }
        FunctionShape item;
        item.kind = function->invkind;
        item.id = function->memid;
        item.slot = is_vtable ? function->oVft / cell : 0;
        item.name = name_of(info.get(), function->memid);
        item.signature = "(";
        for (SHORT k = 0; k < function->cParams; ++k) {
            const ELEMDESC& element = function->lprgelemdescParam[k];
            item.signature += type_text(info.get(), element.tdesc) + ':' +
                              std::to_string(element.paramdesc.wParamFlags) +
                              ',';
        }
        item.signature += ")" + std::to_string(function->cParamsOpt);
        shape.functions.push_back(std::move(item));
    }
    std::sort(shape.functions.begin(), shape.functions.end(),
              [is_vtable](const auto& a, const auto& b) {
                  return is_vtable ? a.slot < b.slot : a.id < b.id;
              });
    return shape;
}

[[nodiscard]] std::optional<LibraryShape> read_shape(
    const std::filesystem::path& path) {
    ComPointer<ITypeLib> library;
    if (FAILED(LoadTypeLibEx(path.wstring().c_str(), REGKIND_NONE,
                             library.put()))) {
        return std::nullopt;
    }
    LibraryShape shape;
    TLIBATTR* attributes = nullptr;
    if (SUCCEEDED(library->GetLibAttr(&attributes))) {
        shape.id = attributes->guid;
        library->ReleaseTLibAttr(attributes);
    }
    for (UINT i = 0; i < library->GetTypeInfoCount(); ++i) {
        ComPointer<ITypeInfo> info;
        if (FAILED(library->GetTypeInfo(i, info.put()))) {
            continue;
        }
        const TypeAttributes type(info.get());
        if (type->typekind == TKIND_RECORD) {
            shape.records.emplace(
                lower(name_of(info.get())),
                RecordShape{type->guid, record_text(info.get())});
        }
        if (type->typekind != TKIND_COCLASS) {
            continue;
        }
        ClassShape item;
        item.clsid = type->guid;
        if (const auto face = implemented(info.get(), IMPLTYPEFLAG_FDEFAULT)) {
            item.face = describe(face.get());
        }
        if (const auto events = implemented(
                info.get(), IMPLTYPEFLAG_FDEFAULT | IMPLTYPEFLAG_FSOURCE)) {
            item.events = describe(events.get());
        }
        shape.classes.emplace(lower(name_of(info.get())), std::move(item));
    }
    return shape;
}

// What is written for one class: its members in the order of the vtable.
struct Slot final {
    const MemberInfo* member{};  // null: a slot an earlier build left empty
    MEMBERID id{};
};

struct ClassPlan final {
    const ClassInfo* info{};
    GUID clsid{};
    GUID iid{};
    GUID events_iid{};
    std::vector<GUID> previous;
    std::vector<Slot> slots;
};

[[nodiscard]] INVOKEKIND invoke_kind(const MemberKind kind) {
    return kind == MemberKind::get   ? INVOKE_PROPERTYGET
           : kind == MemberKind::let ? INVOKE_PROPERTYPUT
           : kind == MemberKind::set ? INVOKE_PROPERTYPUTREF
                                     : INVOKE_FUNC;
}

// The order and the ids Visual Basic gives: the public variables, then the
// procedures as declared. The members of an earlier build keep their places
// and ids; new ones follow.
void plan_slots(ClassPlan& plan, const InterfaceShape* const earlier) {
    const auto& members = plan.info->members;
    std::vector<bool> placed(members.size(), false);
    std::map<std::string, MEMBERID> ids;
    MEMBERID next_variable = 0;
    MEMBERID next_procedure = 0;
    if (earlier != nullptr) {
        int expected = kFirstSlot;
        for (const auto& old : earlier->functions) {
            for (; expected < old.slot; ++expected) {
                plan.slots.push_back({nullptr, 0});
            }
            expected = old.slot + 1;
            const MEMBERID index = old.id & 0xFFFF;
            if ((old.id >> 16) == 0x4003) {
                next_variable = std::max(next_variable, index + 1);
            } else if (old.id > 0) {
                next_procedure = std::max(next_procedure, index + 1);
            }
            const MemberInfo* match = nullptr;
            for (std::size_t i = 0; i < members.size(); ++i) {
                if (!placed[i] && lower(members[i].name) == lower(old.name) &&
                    invoke_kind(members[i].kind) == old.kind) {
                    match = &members[i];
                    placed[i] = true;
                    ids[lower(match->name)] = old.id;
                    break;
                }
            }
            plan.slots.push_back({match, old.id});
        }
    }
    for (std::size_t i = 0; i < members.size(); ++i) {
        if (placed[i]) {
            continue;
        }
        const auto& member = members[i];
        const std::string key = lower(member.name);
        auto known = ids.find(key);
        if (known == ids.end()) {
            MEMBERID id = member.is_variable ? 0x40030000 + next_variable++
                          : member.kind == MemberKind::method
                              ? 0x60030000 + next_procedure++
                              : 0x68030000 + next_procedure++;
            for (const auto& other : members) {
                if (other.user_id && lower(other.name) == key) {
                    id = *other.user_id;
                }
            }
            known = ids.emplace(key, id).first;
        }
        plan.slots.push_back({&member, known->second});
    }
}

class Writer final {
public:
    // `records` are the ids of the records by their names in lower case.
    Writer(const LibraryInfo& library, const std::vector<ClassPlan>& plans,
           const GUID& id, const std::map<std::string, GUID>& records)
        : library_(library), plans_(plans), id_(id), record_ids_(records) {}
    ~Writer() {
        for (auto& item : defaults_) {
            VariantClear(&item.varDefaultValue);
        }
    }
    Writer(const Writer&) = delete;
    Writer& operator=(const Writer&) = delete;

    [[nodiscard]] bool write(const std::filesystem::path& path,
                             const bool is_64_bit) {
        is_64_bit_ = is_64_bit;
        ComPointer<ITypeLib> ole;
        if (failed(LoadRegTypeLib(kOleLibrary, 2, 0, 0, ole.put())) ||
            failed(ole->GetTypeInfoOfGuid(IID_IDispatch, dispatch_.put()))) {
            return false;
        }
        if (failed(CreateTypeLib2(is_64_bit ? SYS_WIN64 : SYS_WIN32,
                                  path.wstring().c_str(), creator_.put()))) {
            return false;
        }
        creator_->SetName(text(library_.name));
        if (!library_.description.empty()) {
            creator_->SetDocString(text(library_.description));
        }
        creator_->SetGuid(id_);
        creator_->SetVersion(1, 0);
        creator_->SetLcid(0);
        return enums() && declare() && records() && interfaces() &&
               coclasses() && !failed(creator_->SaveAllChanges());
    }

    // Why `write` failed.
    [[nodiscard]] std::string failure() const {
        char code[16] = {};
        std::snprintf(code, sizeof(code), "%08lX",
                      static_cast<unsigned long>(result_));
        return "cannot write the type library (error " + std::string(code) +
               (at_.empty() ? "" : ", at " + at_) + ")";
    }

private:
    // A wide copy that lives as long as the writer.
    [[nodiscard]] LPOLESTR text(const std::string& utf8) {
        return texts_.emplace_back(widen(utf8)).data();
    }

    [[nodiscard]] bool make(const std::string& name, const TYPEKIND kind,
                            const GUID& id, const UINT flags,
                            ComPointer<ICreateTypeInfo2>& made) {
        ComPointer<ICreateTypeInfo> first;
        return !failed(
                   creator_->CreateTypeInfo(text(name), kind, first.put())) &&
               !failed(first->QueryInterface(
                   IID_ICreateTypeInfo2,
                   reinterpret_cast<void**>(made.put()))) &&
               !failed(made->SetGuid(id)) && !failed(made->SetVersion(1, 0)) &&
               !failed(made->SetTypeFlags(flags));
    }

    // Remembers the first call that fails, for the message.
    [[nodiscard]] bool failed(const HRESULT result) {
        if (result < 0 && result_ >= 0) {
            result_ = result;
        }
        return result < 0;
    }

    [[nodiscard]] static ComPointer<ITypeInfo> as_info(
        ICreateTypeInfo2* const made) {
        ComPointer<ITypeInfo> info;
        static_cast<void>(made->QueryInterface(
            IID_ITypeInfo, reinterpret_cast<void**>(info.put())));
        return info;
    }

    [[nodiscard]] bool enums() {
        for (const auto& item : library_.enums) {
            ComPointer<ICreateTypeInfo2> made;
            if (!make(item.name, TKIND_ENUM,
                      guid_from(library_.name + ".enum." + item.name), 0,
                      made)) {
                return false;
            }
            UINT index = 0;
            for (const auto& [name, number] : item.members) {
                VARIANT value;
                VariantInit(&value);
                value.vt = VT_I4;
                value.lVal = number;
                VARDESC description{};
                description.memid = 0x40000000 + static_cast<MEMBERID>(index);
                description.lpvarValue = &value;
                description.elemdescVar.tdesc.vt = VT_I4;
                description.varkind = VAR_CONST;
                if (failed(made->AddVarDesc(index, &description)) ||
                    failed(made->SetVarName(index, text(name)))) {
                    return false;
                }
                ++index;
            }
            if (failed(made->LayOut())) {
                return false;
            }
            types_.emplace(lower(item.name), as_info(made.get()));
        }
        return true;
    }

    // Every interface exists before a member names one.
    [[nodiscard]] bool declare() {
        for (const auto& plan : plans_) {
            const std::string name = "_" + plan.info->name;
            auto& made = interfaces_.emplace_back();
            HREFTYPE base = 0;
            if (!make(name, TKIND_INTERFACE, plan.iid,
                      TYPEFLAG_FHIDDEN | TYPEFLAG_FDUAL |
                          TYPEFLAG_FNONEXTENSIBLE | TYPEFLAG_FOLEAUTOMATION |
                          TYPEFLAG_FDISPATCHABLE,
                      made) ||
                failed(made->AddRefTypeInfo(dispatch_.get(), &base)) ||
                failed(made->AddImplType(0, base))) {
                return false;
            }
            types_.emplace(lower(name), as_info(made.get()));
        }
        return true;
    }

    // The public types: a record each, its fields where Visual Basic has
    // them (an alignment of at most 4 bytes in a 32-bit process).
    [[nodiscard]] bool records() {
        for (const auto& item : library_.records) {
            at_ = item.name;
            ComPointer<ICreateTypeInfo2> made;
            const auto id = record_ids_.find(lower(item.name));
            if (!make(item.name, TKIND_RECORD,
                      id != record_ids_.end()
                          ? id->second
                          : guid_from(library_.name + ".type." + item.name),
                      0, made) ||
                failed(made->SetAlignment(is_64_bit_ ? 8 : 4))) {
                return false;
            }
            UINT index = 0;
            for (const auto& field : item.fields) {
                VARDESC description{};
                description.memid = 0x40000000 + static_cast<MEMBERID>(index);
                description.varkind = VAR_PERINSTANCE;
                if (!type_of(made.get(), field.type,
                             description.elemdescVar.tdesc)) {
                    return false;
                }
                if (field.bounds) {
                    auto& array = arrays_.emplace_back();
                    array.tdescElem = description.elemdescVar.tdesc;
                    array.cDims = 1;
                    array.rgbounds[0].lLbound = field.bounds->first;
                    array.rgbounds[0].cElements = static_cast<ULONG>(
                        field.bounds->second - field.bounds->first + 1);
                    description.elemdescVar.tdesc = TYPEDESC{};
                    description.elemdescVar.tdesc.vt = VT_CARRAY;
                    description.elemdescVar.tdesc.lpadesc = &array;
                }
                if (failed(made->AddVarDesc(index, &description)) ||
                    failed(made->SetVarName(index, text(field.name)))) {
                    return false;
                }
                ++index;
            }
            if (failed(made->LayOut())) {
                return false;
            }
            types_.emplace(lower(item.name), as_info(made.get()));
        }
        return true;
    }

    [[nodiscard]] bool reference_to(ICreateTypeInfo2* const in,
                                    const std::string& name, HREFTYPE& type) {
        const auto found = types_.find(lower(name));
        return found != types_.end() &&
               !failed(in->AddRefTypeInfo(found->second.get(), &type));
    }

    [[nodiscard]] TYPEDESC pointer_to(const TYPEDESC& target) {
        TYPEDESC type{};
        type.vt = VT_PTR;
        type.lptdesc = &parts_.emplace_back(target);
        return type;
    }

    [[nodiscard]] static VARTYPE plain_type(const Kind kind) {
        switch (kind) {
            case Kind::byte:
                return VT_UI1;
            case Kind::integer:
                return VT_I2;
            case Kind::long_integer:
                return VT_I4;
            case Kind::single_precision:
                return VT_R4;
            case Kind::double_precision:
                return VT_R8;
            case Kind::currency:
                return VT_CY;
            case Kind::date:
                return VT_DATE;
            case Kind::string:
                return VT_BSTR;
            case Kind::boolean:
                return VT_BOOL;
            case Kind::object:
                return VT_DISPATCH;
            case Kind::unknown:
                return VT_UNKNOWN;
            case Kind::project_enum:
                return VT_I4;
            default:
                return VT_VARIANT;
        }
    }

    [[nodiscard]] bool type_of(ICreateTypeInfo2* const in,
                               const TypeRef& wanted, TYPEDESC& type) {
        type = TYPEDESC{};
        if (wanted.kind == Kind::project_enum ||
            wanted.kind == Kind::project_record) {
            type.vt = VT_USERDEFINED;
            if (!reference_to(in, wanted.name, type.hreftype)) {
                return false;
            }
        } else if (wanted.kind == Kind::project_class) {
            TYPEDESC target{};
            target.vt = VT_USERDEFINED;
            if (!reference_to(in, "_" + wanted.name, target.hreftype)) {
                return false;
            }
            type = pointer_to(target);
        } else {
            type.vt = plain_type(wanted.kind);
        }
        if (wanted.is_array) {
            const TYPEDESC element = type;
            type = TYPEDESC{};
            type.vt = VT_SAFEARRAY;
            type.lptdesc = &parts_.emplace_back(element);
        }
        return true;
    }

    void set_default(const ParameterInfo& parameter, ELEMDESC& element) {
        auto& kept = defaults_.emplace_back();
        kept.cBytes = sizeof(kept);
        VARIANT& value = kept.varDefaultValue;
        VariantInit(&value);
        if (const auto* number =
                std::get_if<double>(&*parameter.default_value)) {
            value.vt = VT_R8;
            value.dblVal = *number;
        } else {
            value.vt = VT_BSTR;
            value.bstrVal = SysAllocString(
                widen(std::get<std::string>(*parameter.default_value)).c_str());
        }
        const VARTYPE wanted = plain_type(parameter.type.kind);
        if (wanted != VT_VARIANT && wanted != value.vt) {
            VariantChangeType(&value, &value, 0, wanted);
        }
        element.paramdesc.pparamdescex = &kept;
        element.paramdesc.wParamFlags |= PARAMFLAG_FHASDEFAULT;
    }

    [[nodiscard]] bool add_function(ICreateTypeInfo2* const in,
                                    const UINT index, const MemberInfo& member,
                                    const MEMBERID id, const bool is_event) {
        at_ = member.name;
        std::vector<ELEMDESC> elements;
        std::vector<LPOLESTR> names{text(member.name)};
        bool rest = false;
        for (const auto& parameter : member.parameters) {
            ELEMDESC element{};
            if (!type_of(in, parameter.type, element.tdesc)) {
                return false;
            }
            element.paramdesc.wParamFlags = PARAMFLAG_FIN;
            if (!parameter.by_value) {
                element.tdesc = pointer_to(element.tdesc);
                if (!parameter.by_address) {
                    element.paramdesc.wParamFlags |= PARAMFLAG_FOUT;
                }
            }
            if (parameter.is_optional) {
                element.paramdesc.wParamFlags |= PARAMFLAG_FOPT;
            }
            if (parameter.default_value) {
                set_default(parameter, element);
            }
            rest = rest || parameter.is_param_array;
            elements.push_back(element);
            names.push_back(text(parameter.name));
        }
        if (member.kind == MemberKind::let || member.kind == MemberKind::set) {
            names.pop_back();  // the value has no name
        }
        if (member.result) {
            ELEMDESC element{};
            if (!type_of(in, *member.result, element.tdesc)) {
                return false;
            }
            element.tdesc = pointer_to(element.tdesc);
            element.paramdesc.wParamFlags = PARAMFLAG_FOUT | PARAMFLAG_FRETVAL;
            elements.push_back(element);
            names.push_back(text(member.is_variable ? member.name : ""));
        }
        FUNCDESC description{};
        description.memid = id;
        description.funckind = is_event ? FUNC_DISPATCH : FUNC_PUREVIRTUAL;
        description.invkind = invoke_kind(member.kind);
        description.callconv = CC_STDCALL;
        description.cParams = static_cast<SHORT>(elements.size());
        // The Variants at the end that may be left out, as Visual Basic counts.
        const auto given = std::find_if(
            member.parameters.rbegin(), member.parameters.rend(),
            [](const ParameterInfo& parameter) {
                return !parameter.is_optional || parameter.default_value ||
                       parameter.type.kind != Kind::variant;
            });
        description.cParamsOpt = static_cast<SHORT>(
            rest ? -1 : std::distance(member.parameters.rbegin(), given));
        description.lprgelemdescParam =
            elements.empty() ? nullptr : elements.data();
        description.elemdescFunc.tdesc.vt =
            static_cast<VARTYPE>(is_event ? VT_VOID : VT_HRESULT);
        description.wFuncFlags =
            static_cast<WORD>(member.hidden ? FUNCFLAG_FHIDDEN : 0);
        if (failed(in->AddFuncDesc(index, &description)) ||
            failed(in->SetFuncAndParamNames(index, names.data(),
                                            static_cast<UINT>(names.size())))) {
            return false;
        }
        if (!member.description.empty()) {
            in->SetFuncDocString(index, text(member.description));
        }
        return true;
    }

    [[nodiscard]] bool interfaces() {
        for (std::size_t c = 0; c < plans_.size(); ++c) {
            const auto& plan = plans_[c];
            auto* const made = interfaces_[c].get();
            UINT index = 0;
            for (const auto& slot : plan.slots) {
                MemberInfo gap;
                gap.name = "WfcReserved" + std::to_string(index);
                gap.hidden = true;
                const bool is_gap = slot.member == nullptr;
                const MEMBERID id =
                    is_gap ? (kGapIds << 16) + static_cast<MEMBERID>(index)
                           : slot.id;
                if (!add_function(made, index, is_gap ? gap : *slot.member, id,
                                  false)) {
                    return false;
                }
                ++index;
            }
            if (!plan.previous.empty()) {
                VARIANT value;
                VariantInit(&value);
                value.vt = VT_BSTR;
                value.bstrVal =
                    SysAllocString(guid_list(plan.previous).c_str());
                made->SetCustData(kPreviousInterfaces, &value);
                VariantClear(&value);
            }
            if (failed(made->LayOut())) {
                return false;
            }
        }
        return true;
    }

    // The event interface `__Class` of a class.
    [[nodiscard]] bool events_of(const ClassPlan& plan,
                                 ComPointer<ICreateTypeInfo2>& events) {
        HREFTYPE base = 0;
        if (!make("__" + plan.info->name, TKIND_DISPATCH, plan.events_iid,
                  TYPEFLAG_FHIDDEN | TYPEFLAG_FNONEXTENSIBLE |
                      TYPEFLAG_FDISPATCHABLE,
                  events) ||
            failed(events->AddRefTypeInfo(dispatch_.get(), &base)) ||
            failed(events->AddImplType(0, base))) {
            return false;
        }
        UINT index = 0;
        for (const auto& event : plan.info->events) {
            if (!add_function(events.get(), index, event,
                              static_cast<MEMBERID>(index) + 1, true)) {
                return false;
            }
            ++index;
        }
        return !failed(events->LayOut());
    }

    [[nodiscard]] bool coclasses() {
        for (const auto& plan : plans_) {
            const auto& info = *plan.info;
            ComPointer<ICreateTypeInfo2> events;
            if (!info.events.empty() && !events_of(plan, events)) {
                return false;
            }
            ComPointer<ICreateTypeInfo2> made;
            const UINT flags =
                (info.creatable ? static_cast<UINT>(TYPEFLAG_FCANCREATE) : 0U) |
                (info.is_control ? static_cast<UINT>(TYPEFLAG_FCONTROL) : 0U) |
                (info.global ? static_cast<UINT>(TYPEFLAG_FAPPOBJECT |
                                                 TYPEFLAG_FPREDECLID)
                             : 0U);
            if (!make(info.name, TKIND_COCLASS, plan.clsid, flags, made)) {
                return false;
            }
            if (!info.description.empty()) {
                made->SetDocString(text(info.description));
            }
            UINT index = 0;
            const auto implement = [&](const HREFTYPE type, const INT how) {
                return !failed(made->AddImplType(index, type)) &&
                       !failed(made->SetImplTypeFlags(index++, how));
            };
            HREFTYPE type = 0;
            if (!reference_to(made.get(), "_" + info.name, type) ||
                !implement(type, IMPLTYPEFLAG_FDEFAULT)) {
                return false;
            }
            for (const auto& name : info.implements) {
                // Not one of another library, or of a private class.
                if (reference_to(made.get(), "_" + name, type) &&
                    !implement(type, 0)) {
                    return false;
                }
            }
            if (events) {
                const auto source = as_info(events.get());
                if (failed(made->AddRefTypeInfo(source.get(), &type)) ||
                    !implement(type,
                               IMPLTYPEFLAG_FDEFAULT | IMPLTYPEFLAG_FSOURCE)) {
                    return false;
                }
            }
            if (failed(made->LayOut())) {
                return false;
            }
        }
        return true;
    }

    HRESULT result_{S_OK};
    std::string at_;  // what is being written
    const LibraryInfo& library_;
    const std::vector<ClassPlan>& plans_;
    GUID id_;
    const std::map<std::string, GUID>& record_ids_;
    bool is_64_bit_{};
    std::deque<std::wstring> texts_;
    std::deque<TYPEDESC> parts_;
    std::deque<ARRAYDESC> arrays_;
    std::deque<PARAMDESCEX> defaults_;
    ComPointer<ITypeInfo> dispatch_;
    ComPointer<ICreateTypeLib2> creator_;
    std::vector<ComPointer<ICreateTypeInfo2>> interfaces_;
    std::map<std::string, ComPointer<ITypeInfo>> types_;
};

// A file that goes away with the object.
struct TemporaryFile final {
    TemporaryFile() {
        static int serial = 0;
        path = std::filesystem::temp_directory_path() /
               ("wfc-" + std::to_string(GetCurrentProcessId()) + "-" +
                std::to_string(++serial) + ".tlb");
    }
    ~TemporaryFile() {
        std::error_code ignored;
        std::filesystem::remove(path, ignored);
    }
    TemporaryFile(const TemporaryFile&) = delete;
    TemporaryFile& operator=(const TemporaryFile&) = delete;
    std::filesystem::path path;
};

// Whether a client of `old` can use `now`: its functions are there, at their
// places, unchanged. Names the first one that is not.
[[nodiscard]] bool extends(const InterfaceShape& now, const InterfaceShape& old,
                           std::string& missing) {
    for (const auto& wanted : old.functions) {
        const bool kept = std::any_of(
            now.functions.begin(), now.functions.end(), [&](const auto& item) {
                return item.slot == wanted.slot && item.id == wanted.id &&
                       item.kind == wanted.kind &&
                       lower(item.name) == lower(wanted.name) &&
                       item.signature == wanted.signature;
            });
        if (!kept) {
            missing = wanted.name;
            return false;
        }
    }
    return true;
}

// The ids of the class once its interfaces are known: those of the earlier
// build while they look the same, new ones otherwise.
[[nodiscard]] bool settle_ids(ClassPlan& plan, const ClassShape& now,
                              const ClassShape* const old, const bool binary,
                              const std::string& progid, std::string& problem) {
    plan.iid = guid_from(progid + "\n" + now.face.text());
    plan.events_iid = guid_from(progid + " events\n" + now.events.text());
    if (old == nullptr) {
        return true;
    }
    if (now.face.text() == old->face.text()) {
        plan.iid = old->face.iid;
        plan.previous = old->face.previous;
    } else if (binary) {
        std::string missing;
        if (!extends(now.face, old->face, missing)) {
            problem = "the member '" + missing + "' of the class '" +
                      plan.info->name +
                      "' is gone or has changed, which breaks the binary "
                      "compatibility the project asks for with ";
            return false;
        }
        plan.previous = old->face.previous;
        plan.previous.push_back(old->face.iid);
    }
    if (now.events.text() == old->events.text()) {
        plan.events_iid = old->events.iid;
    } else if (binary && !old->events.functions.empty()) {
        problem = "the events of the class '" + plan.info->name +
                  "' have changed, which breaks the binary compatibility the "
                  "project asks for with ";
        return false;
    }
    return true;
}

// The ids of the records: those of the earlier build while they look the
// same, new ones otherwise.
[[nodiscard]] bool settle_records(const LibraryInfo& library,
                                  const LibraryShape& now,
                                  const LibraryShape* const old,
                                  const bool binary,
                                  std::map<std::string, GUID>& ids,
                                  std::string& problem) {
    for (const auto& [name, record] : now.records) {
        ids[name] =
            guid_from(library.name + ".type." + name + "\n" + record.text);
    }
    if (old == nullptr) {
        return true;
    }
    for (const auto& [name, record] : old->records) {
        const auto found = now.records.find(name);
        if (found != now.records.end() && found->second.text == record.text) {
            ids[name] = record.id;
        } else if (binary) {
            problem = "the type '" + name +
                      "' is gone or has changed, which breaks the binary "
                      "compatibility the project asks for with ";
            return false;
        }
    }
    return true;
}

}  // namespace

std::string write_type_library(const LibraryInfo& library,
                               const TypeLibraryRequest& request,
                               std::string& problem) {
    std::optional<LibraryShape> earlier;
    const bool binary = request.compatibility == Compatibility::binary &&
                        !request.reference.empty();
    if (request.compatibility != Compatibility::none &&
        !request.reference.empty()) {
        earlier = read_shape(std::filesystem::path(widen(request.reference)));
        if (!earlier && binary) {
            problem = "the project asks for binary compatibility with " +
                      request.reference + ", which has no type library to read";
            return {};
        }
    }
    std::vector<ClassPlan> plans;
    for (const auto& info : library.classes) {
        ClassPlan plan;
        plan.info = &info;
        const std::string progid = library.name + "." + info.name;
        plan.clsid = guid_from(progid);
        plan.iid = guid_from(progid + "._interface");
        plan.events_iid = guid_from(progid + "._events");
        const InterfaceShape* old = nullptr;
        if (earlier) {
            const auto found = earlier->classes.find(lower(info.name));
            if (found != earlier->classes.end()) {
                plan.clsid = found->second.clsid;
                old = binary ? &found->second.face : nullptr;
            }
        }
        plan_slots(plan, old);
        plans.push_back(std::move(plan));
    }
    if (binary) {
        for (const auto& [name, item] : earlier->classes) {
            if (std::none_of(plans.begin(), plans.end(), [&](const auto& plan) {
                    return lower(plan.info->name) == name;
                })) {
                problem = "the class '" + name +
                          "' is gone, which breaks the binary compatibility "
                          "the project asks for with " +
                          request.reference;
                return {};
            }
        }
    }
    const GUID id =
        earlier ? earlier->id : guid_from(library.name + ".typelib");
    // Written twice: the id of an interface follows from what it looks like,
    // which the first writing shows.
    const TemporaryFile draft;
    std::optional<LibraryShape> shape;
    std::map<std::string, GUID> records;
    {
        Writer writer(library, plans, id, records);
        if (writer.write(draft.path, request.is_64_bit)) {
            shape = read_shape(draft.path);
        }
        if (!shape) {
            problem = writer.failure();
            return {};
        }
    }
    // The types first: a member that uses one has changed with it.
    if (!settle_records(library, *shape, earlier ? &*earlier : nullptr, binary,
                        records, problem)) {
        problem += request.reference;
        return {};
    }
    for (auto& plan : plans) {
        const std::string key = lower(plan.info->name);
        const ClassShape* old = nullptr;
        if (earlier && earlier->classes.contains(key)) {
            old = &earlier->classes.at(key);
        }
        if (!settle_ids(plan, shape->classes[key], old, binary,
                        library.name + "." + plan.info->name, problem)) {
            problem += request.reference;
            return {};
        }
    }
    const TemporaryFile finished;
    std::string bytes;
    Writer writer(library, plans, id, records);
    if (writer.write(finished.path, request.is_64_bit)) {
        std::ifstream stream(finished.path, std::ios::binary);
        bytes.assign(std::istreambuf_iterator<char>(stream),
                     std::istreambuf_iterator<char>());
    }
    if (bytes.empty()) {
        problem = writer.failure();
    }
    return bytes;
}

}  // namespace wfc::activex

#else

namespace wfc::activex {

std::string write_type_library(const LibraryInfo& /*library*/,
                               const TypeLibraryRequest& /*request*/,
                               std::string& problem) {
    problem = "ActiveX DLLs are built on Windows only";
    return {};
}

}  // namespace wfc::activex

#endif
