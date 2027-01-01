#if defined(_WIN32) && !defined(__WINE__)

#define NOMINMAX
#include <windows.h>
// The order matters: windows.h comes first.
#include "interfaces.hpp"

#include <algorithm>
#include <cctype>
#include <utility>

namespace wfc::activex {

namespace {

// The type of a parameter; `by_address` when it is a pointer to the value.
[[nodiscard]] ComType read_type(ComLibrary& library, ITypeInfo* const info,
                                const TYPEDESC& type, bool& by_address) {
    ComType result;
    if (type.vt == VT_USERDEFINED) {
        ComPointer<ITypeInfo> target;
        if (FAILED(info->GetRefTypeInfo(type.hreftype, target.put()))) {
            return result;
        }
        const TypeAttributes attributes(target.get());
        if (attributes->typekind == TKIND_ENUM) {
            result.type = VT_I4;
        } else if (attributes->typekind == TKIND_ALIAS) {
            return read_type(library, target.get(), attributes->tdescAlias,
                             by_address);
        } else if (attributes->typekind == TKIND_RECORD) {
            result.type = VT_RECORD;
            result.record = library.record_of(target.get());
        } else {
            result.type = VT_DISPATCH;
            result.iid = attributes->guid;
        }
        return result;
    }
    if (type.vt == VT_PTR) {
        bool inner = false;
        result = read_type(library, info, *type.lptdesc, inner);
        // A pointer to an interface is the object itself.
        by_address = type.lptdesc->vt != VT_USERDEFINED ||
                     result.type != VT_DISPATCH || inner;
        return result;
    }
    if (type.vt == VT_SAFEARRAY) {
        bool inner = false;
        result = read_type(library, info, *type.lptdesc, inner);
        result.is_array = true;
        return result;
    }
    result.type = type.vt == VT_INT ? static_cast<VARTYPE>(VT_I4) : type.vt;
    return result;
}

[[nodiscard]] ComMember read_member(ComLibrary& library, ITypeInfo* const info,
                                    const FUNCDESC& function) {
    ComMember member;
    member.name = lower(name_of(info, function.memid));
    member.kind = function.invkind;
    member.id = function.memid;
    member.takes_rest = function.cParamsOpt == -1;
    for (SHORT i = 0; i < function.cParams; ++i) {
        const ELEMDESC& element = function.lprgelemdescParam[i];
        const USHORT flags = element.paramdesc.wParamFlags;
        ComParameter parameter;
        parameter.type =
            read_type(library, info, element.tdesc, parameter.by_address);
        if ((flags & PARAMFLAG_FRETVAL) != 0) {
            member.has_result = true;
            member.result = parameter.type;
            continue;
        }
        parameter.written = (flags & PARAMFLAG_FOUT) != 0;
        parameter.is_optional = (flags & PARAMFLAG_FOPT) != 0;
        parameter.has_default = (flags & PARAMFLAG_FHASDEFAULT) != 0;
        member.parameters.push_back(parameter);
    }
    return member;
}

}  // namespace

std::string lower(std::string text) {
    for (auto& c : text) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return text;
}

std::size_t ComType::size() const {
    if (is_array) {
        return sizeof(void*);
    }
    switch (type) {
        case VT_RECORD:
            return record != nullptr ? record->size : 0U;
        case VT_R8:
        case VT_CY:
        case VT_DATE:
        case VT_I8:
        case VT_UI8:
            return 8U;
        case VT_VARIANT:
            return sizeof(VARIANT);
        case VT_BSTR:
        case VT_DISPATCH:
        case VT_UNKNOWN:
            return sizeof(void*);
        case VT_UI1:
        case VT_I1:
            return 1U;
        case VT_I2:
        case VT_UI2:
        case VT_BOOL:
            return 2U;
        default:
            return 4U;
    }
}

std::string ComMember::key(const std::string& prefix) const {
    const char* const how = kind == INVOKE_PROPERTYGET      ? "get:"
                            : kind == INVOKE_PROPERTYPUT    ? "let:"
                            : kind == INVOKE_PROPERTYPUTREF ? "set:"
                                                            : "call:";
    return how + prefix + name;
}

std::uint32_t ComMember::argument_bytes() const {
    std::size_t bytes = sizeof(void*);
    for (const auto& parameter : parameters) {
        const std::size_t size =
            parameter.by_address ? sizeof(void*) : parameter.type.size();
        bytes += (size + 3U) & ~std::size_t{3U};
    }
    return static_cast<std::uint32_t>(bytes +
                                      (has_result ? sizeof(void*) : 0U));
}

bool ComInterface::answers_to(REFIID wanted) const {
    return wanted == iid ||
           std::any_of(previous.begin(), previous.end(),
                       [&](const GUID& id) { return id == wanted; });
}

const ComInterface* ComLibrary::interface_of(
    ITypeInfo* const info, const std::vector<const void*>& vtable_head,
    const StubTarget target) {
    auto made = std::make_unique<ComInterface>();
    const ComPointer<ITypeInfo> vtable = vtable_of(info);
    const TypeAttributes attributes(vtable.get());
    made->iid = attributes->guid;
    for (const auto& known : interfaces_) {
        if (known->iid == made->iid) {
            return known.get();
        }
    }
    made->name = lower(name_of(vtable.get()));
    made->name.erase(0, 1);  // `_Cart`
    if (FAILED(library_->GetTypeInfoOfGuid(made->iid, made->info.put()))) {
        return nullptr;
    }
    ComPointer<ITypeInfo2> more;
    if (SUCCEEDED(vtable->QueryInterface(
            IID_ITypeInfo2, reinterpret_cast<void**>(more.put())))) {
        VARIANT value;
        VariantInit(&value);
        if (SUCCEEDED(more->GetCustData(kPreviousInterfaces, &value)) &&
            value.vt == VT_BSTR && value.bstrVal != nullptr) {
            made->previous = guids_in(value.bstrVal);
        }
        VariantClear(&value);
    }
    constexpr int cell = sizeof(void*);
    std::map<int, ComMember> slots;
    for (UINT i = 0; i < attributes->cFuncs; ++i) {
        const FunctionDescription function(vtable.get(), i);
        const int slot =
            function->oVft / cell - static_cast<int>(vtable_head.size());
        if (slot >= 0) {
            slots.emplace(slot,
                          read_member(*this, vtable.get(), *function.get()));
        }
    }
    std::vector<std::uint32_t> bytes;
    for (auto& [slot, member] : slots) {
        if (slot != static_cast<int>(made->members.size())) {
            return nullptr;  // the writer leaves no holes
        }
        bytes.push_back(member.argument_bytes());
        made->members.push_back(std::move(member));
    }
    made->stubs = std::make_unique<Stubs>(bytes, target);
    if (!made->stubs->ready()) {
        return nullptr;
    }
    made->vtable = vtable_head;
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        made->vtable.push_back(made->stubs->entry(i));
    }
    return interfaces_.emplace_back(std::move(made)).get();
}

std::unique_ptr<ComLibrary> ComLibrary::read(
    const std::wstring& file, const std::vector<const void*>& vtable_head,
    const StubTarget target) {
    std::unique_ptr<ComLibrary> result(new ComLibrary);
    if (FAILED(LoadTypeLibEx(file.c_str(), REGKIND_NONE,
                             result->library_.put()))) {
        return nullptr;
    }
    const UINT count = result->library_->GetTypeInfoCount();
    for (UINT i = 0; i < count; ++i) {
        ComPointer<ITypeInfo> info;
        if (FAILED(result->library_->GetTypeInfo(i, info.put()))) {
            return nullptr;
        }
        const TypeAttributes attributes(info.get());
        if (attributes->typekind == TKIND_RECORD &&
            result->record_of(info.get()) == nullptr) {
            return nullptr;
        }
        if (attributes->typekind != TKIND_COCLASS) {
            continue;
        }
        auto item = std::make_unique<ComClass>();
        item->name = name_of(info.get());
        item->key = lower(item->name);
        item->clsid = attributes->guid;
        // (Visual Basic does not say that a control can be created.)
        item->is_control = (attributes->wTypeFlags & TYPEFLAG_FCONTROL) != 0;
        item->creatable = item->is_control ||
                          (attributes->wTypeFlags & TYPEFLAG_FCANCREATE) != 0;
        for (UINT k = 0; k < attributes->cImplTypes; ++k) {
            INT flags = 0;
            HREFTYPE type = 0;
            ComPointer<ITypeInfo> part;
            if (FAILED(info->GetImplTypeFlags(k, &flags)) ||
                FAILED(info->GetRefTypeOfImplType(k, &type)) ||
                FAILED(info->GetRefTypeInfo(type, part.put()))) {
                return nullptr;
            }
            if ((flags & IMPLTYPEFLAG_FSOURCE) != 0) {
                const TypeAttributes events(part.get());
                item->events_iid = events->guid;
                for (UINT e = 0; e < events->cFuncs; ++e) {
                    const FunctionDescription function(part.get(), e);
                    if (function->memid > 0 && function->memid < 0x10000) {
                        item->events.push_back(
                            read_member(*result, part.get(), *function.get()));
                    }
                }
                item->events_info = part;
                continue;
            }
            const auto* const face =
                result->interface_of(part.get(), vtable_head, target);
            if (face == nullptr) {
                return nullptr;
            }
            if ((flags & IMPLTYPEFLAG_FDEFAULT) != 0) {
                item->face = face;
            } else {
                item->implemented.push_back(face);
            }
        }
        if (item->face == nullptr) {
            return nullptr;
        }
        item->info = std::move(info);
        result->classes_.push_back(std::move(item));
    }
    return result;
}

const ComRecord* ComLibrary::record_of(ITypeInfo* const info) {
    const TypeAttributes attributes(info);
    if (const auto* const known = record_by_id(attributes->guid)) {
        return known;
    }
    auto made = std::make_unique<ComRecord>();
    made->name = lower(name_of(info));
    made->id = attributes->guid;
    made->size = attributes->cbSizeInstance;
    if (FAILED(GetRecordInfoFromTypeInfo(info, made->info.put()))) {
        return nullptr;
    }
    for (UINT i = 0; i < attributes->cVars; ++i) {
        const VariableDescription variable(info, i);
        const TYPEDESC* type = &variable->elemdescVar.tdesc;
        ComField field;
        field.name = lower(name_of(info, variable->memid));
        field.offset = variable->oInst;
        if (type->vt == VT_CARRAY) {
            field.count = 1U;
            for (USHORT d = 0; d < type->lpadesc->cDims; ++d) {
                field.count *= type->lpadesc->rgbounds[d].cElements;
            }
            type = &type->lpadesc->tdescElem;
        }
        bool by_address = false;
        field.type = read_type(*this, info, *type, by_address);
        made->fields.push_back(std::move(field));
    }
    return records_.emplace_back(std::move(made)).get();
}

const ComRecord* ComLibrary::record_by_name(const std::string& key) const {
    for (const auto& item : records_) {
        if (item->name == key) {
            return item.get();
        }
    }
    return nullptr;
}

const ComRecord* ComLibrary::record_by_id(REFGUID id) const {
    for (const auto& item : records_) {
        if (item->id == id) {
            return item.get();
        }
    }
    return nullptr;
}

const ComClass* ComLibrary::by_clsid(REFCLSID clsid) const {
    for (const auto& item : classes_) {
        if (item->clsid == clsid) {
            return item.get();
        }
    }
    return nullptr;
}

const ComClass* ComLibrary::by_name(const std::string& key) const {
    for (const auto& item : classes_) {
        if (item->key == key) {
            return item.get();
        }
    }
    return nullptr;
}

}  // namespace wfc::activex

#endif
