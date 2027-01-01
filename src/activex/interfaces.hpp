// The interfaces of an ActiveX DLL as its COM server uses them (ADR-0015),
// read from the type library in the DLL. Windows only; include it after
// <windows.h>.
#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "com_support.hpp"
#include "stubs.hpp"

namespace wfc::activex {

struct ComRecord;

// The type of a parameter, a result or a field, as COM passes it.
struct ComType final {
    VARTYPE type{VT_VARIANT};  // of the elements when it is an array
    bool is_array{};
    IID iid{};  // the interface of an object; IID_NULL for a plain one
    const ComRecord* record{};  // of a VT_RECORD

    [[nodiscard]] std::size_t size() const;
    [[nodiscard]] bool is_float() const {
        return !is_array && (type == VT_R4 || type == VT_R8 || type == VT_DATE);
    }
};

// A field of a record. `count` elements lie in the record itself when it is
// an array with bounds.
struct ComField final {
    std::string name;  // lower case
    ComType type;
    std::size_t offset{};
    std::size_t count{};  // 0: no array, or a dynamic one
};

// A user-defined type of the library.
struct ComRecord final {
    std::string name;  // lower case, as the program knows it
    GUID id{};
    std::size_t size{};
    ComPointer<IRecordInfo> info;
    std::vector<ComField> fields;
};

struct ComParameter final {
    ComType type;
    bool by_address{};  // a pointer to the value
    bool written{};     // ByRef: the new value goes back
    bool is_optional{};
    bool has_default{};
};

struct ComMember final {
    std::string name;  // lower case
    INVOKEKIND kind{INVOKE_FUNC};
    DISPID id{};
    std::vector<ComParameter> parameters;
    bool takes_rest{};  // the last one is a ParamArray
    bool has_result{};
    ComType result;

    // How the program knows the member: "call:name", "get:name", ...
    [[nodiscard]] std::string key(const std::string& prefix) const;
    // What the caller puts on the stack (x86), the object included.
    [[nodiscard]] std::uint32_t argument_bytes() const;
};

struct ComInterface final {
    IID iid{};
    std::vector<GUID> previous;  // earlier versions it answers to
    std::string name;            // of its class, in lower case
    ComPointer<ITypeInfo> info;
    std::vector<ComMember> members;  // in the order of the vtable
    // The functions of IUnknown and IDispatch, then one for each member.
    std::vector<const void*> vtable;
    std::unique_ptr<Stubs> stubs;

    [[nodiscard]] bool answers_to(REFIID wanted) const;
};

struct ComClass final {
    std::string name;  // as declared
    std::string key;   // in lower case
    CLSID clsid{};
    bool creatable{};
    bool is_control{};
    ComPointer<ITypeInfo> info;
    const ComInterface* face{};
    std::vector<const ComInterface*> implemented;
    IID events_iid{};
    ComPointer<ITypeInfo> events_info;  // null: it raises none
    std::vector<ComMember> events;
};

// Everything the type library of a DLL says. `vtable_head` are the seven
// functions every interface starts with.
class ComLibrary final {
public:
    [[nodiscard]] static std::unique_ptr<ComLibrary> read(
        const std::wstring& file, const std::vector<const void*>& vtable_head,
        StubTarget target);

    [[nodiscard]] ITypeLib* type_library() const { return library_.get(); }
    [[nodiscard]] const ComClass* by_clsid(REFCLSID clsid) const;
    [[nodiscard]] const ComClass* by_name(const std::string& key) const;
    [[nodiscard]] const ComRecord* record_by_name(const std::string& key) const;
    [[nodiscard]] const ComRecord* record_by_id(REFGUID id) const;
    // The record a type information describes; null for another library's.
    [[nodiscard]] const ComRecord* record_of(ITypeInfo* info);
    [[nodiscard]] const std::vector<std::unique_ptr<ComClass>>& classes()
        const {
        return classes_;
    }

private:
    [[nodiscard]] const ComInterface* interface_of(
        ITypeInfo* info, const std::vector<const void*>& vtable_head,
        StubTarget target);

    ComPointer<ITypeLib> library_;
    std::vector<std::unique_ptr<ComClass>> classes_;
    std::vector<std::unique_ptr<ComInterface>> interfaces_;
    std::vector<std::unique_ptr<ComRecord>> records_;
};

[[nodiscard]] std::string lower(std::string text);

}  // namespace wfc::activex
