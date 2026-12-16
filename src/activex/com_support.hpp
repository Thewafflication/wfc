// Small helpers the ActiveX code shares: an owning COM pointer, type
// descriptions that give themselves back, and text conversion. Windows only;
// include it after <windows.h>.
#pragma once

#include <oleauto.h>

#include <string>
#include <utility>
#include <vector>

namespace wfc::activex {

template <typename T>
class ComPointer final {
public:
    ComPointer() = default;
    explicit ComPointer(T* const owned) : held_(owned) {}
    ComPointer(ComPointer&& other) noexcept
        : held_(std::exchange(other.held_, nullptr)) {}
    ComPointer& operator=(ComPointer&& other) noexcept {
        std::swap(held_, other.held_);
        return *this;
    }
    ComPointer(const ComPointer& other) : held_(other.held_) {
        if (held_ != nullptr) {
            held_->AddRef();
        }
    }
    ComPointer& operator=(const ComPointer& other) {
        ComPointer copy(other);
        std::swap(held_, copy.held_);
        return *this;
    }
    ~ComPointer() { reset(); }

    void reset() {
        if (T* const old = std::exchange(held_, nullptr); old != nullptr) {
            old->Release();
        }
    }
    // Where a function writes a pointer the caller owns.
    [[nodiscard]] T** put() {
        reset();
        return &held_;
    }
    [[nodiscard]] T* get() const { return held_; }
    [[nodiscard]] T* detach() { return std::exchange(held_, nullptr); }
    T* operator->() const { return held_; }
    explicit operator bool() const { return held_ != nullptr; }

private:
    T* held_{};
};

class TypeAttributes final {
public:
    explicit TypeAttributes(ITypeInfo* const info) : info_(info) {
        if (FAILED(info_->GetTypeAttr(&held_))) {
            held_ = nullptr;
        }
    }
    ~TypeAttributes() {
        if (held_ != nullptr) {
            info_->ReleaseTypeAttr(held_);
        }
    }
    TypeAttributes(const TypeAttributes&) = delete;
    TypeAttributes& operator=(const TypeAttributes&) = delete;
    const TYPEATTR* operator->() const {
        static const TYPEATTR nothing{};
        return held_ != nullptr ? held_ : &nothing;
    }

private:
    ITypeInfo* info_;
    TYPEATTR* held_{};
};

class FunctionDescription final {
public:
    FunctionDescription(ITypeInfo* const info, const UINT index) : info_(info) {
        if (FAILED(info_->GetFuncDesc(index, &held_))) {
            held_ = nullptr;
        }
    }
    ~FunctionDescription() {
        if (held_ != nullptr) {
            info_->ReleaseFuncDesc(held_);
        }
    }
    FunctionDescription(const FunctionDescription&) = delete;
    FunctionDescription& operator=(const FunctionDescription&) = delete;
    const FUNCDESC* operator->() const { return get(); }
    [[nodiscard]] const FUNCDESC* get() const {
        static const FUNCDESC nothing{};
        return held_ != nullptr ? held_ : &nothing;
    }

private:
    ITypeInfo* info_;
    FUNCDESC* held_{};
};

class VariableDescription final {
public:
    VariableDescription(ITypeInfo* const info, const UINT index) : info_(info) {
        if (FAILED(info_->GetVarDesc(index, &held_))) {
            held_ = nullptr;
        }
    }
    ~VariableDescription() {
        if (held_ != nullptr) {
            info_->ReleaseVarDesc(held_);
        }
    }
    VariableDescription(const VariableDescription&) = delete;
    VariableDescription& operator=(const VariableDescription&) = delete;
    const VARDESC* operator->() const {
        static const VARDESC nothing{};
        return held_ != nullptr ? held_ : &nothing;
    }

private:
    ITypeInfo* info_;
    VARDESC* held_{};
};

[[nodiscard]] inline std::wstring widen(const std::string& text) {
    if (text.empty()) {
        return {};
    }
    const int length = MultiByteToWideChar(
        CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring result(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                        result.data(), length);
    return result;
}

[[nodiscard]] inline std::string narrow(const wchar_t* const text) {
    if (text == nullptr || *text == L'\0') {
        return {};
    }
    const int length =
        WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    std::string result(static_cast<std::size_t>(length), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, -1, result.data(), length, nullptr,
                        nullptr);
    result.pop_back();
    return result;
}

// The name of a type, or of one of its members.
[[nodiscard]] inline std::string name_of(ITypeInfo* const info,
                                         const MEMBERID member = MEMBERID_NIL) {
    BSTR name = nullptr;
    if (info == nullptr || FAILED(info->GetDocumentation(member, &name, nullptr,
                                                         nullptr, nullptr))) {
        return {};
    }
    std::string result = narrow(name);
    SysFreeString(name);
    return result;
}

// The vtable side of a dual interface (the type itself when it is none).
[[nodiscard]] inline ComPointer<ITypeInfo> vtable_of(ITypeInfo* const info) {
    ComPointer<ITypeInfo> result;
    HREFTYPE type = 0;
    const TypeAttributes attributes(info);
    if (attributes->typekind == TKIND_DISPATCH &&
        (attributes->wTypeFlags & TYPEFLAG_FDUAL) != 0 &&
        SUCCEEDED(info->GetRefTypeOfImplType(static_cast<UINT>(-1), &type)) &&
        SUCCEEDED(info->GetRefTypeInfo(type, result.put()))) {
        return result;
    }
    info->AddRef();
    return ComPointer<ITypeInfo>(info);
}

// The interface a class implements in the way the flags say.
[[nodiscard]] inline ComPointer<ITypeInfo> implemented(
    ITypeInfo* const of_class, const INT wanted) {
    ComPointer<ITypeInfo> result;
    const TypeAttributes attributes(of_class);
    for (UINT i = 0; i < attributes->cImplTypes; ++i) {
        INT flags = 0;
        HREFTYPE type = 0;
        if (SUCCEEDED(of_class->GetImplTypeFlags(i, &flags)) &&
            flags == wanted &&
            SUCCEEDED(of_class->GetRefTypeOfImplType(i, &type)) &&
            SUCCEEDED(of_class->GetRefTypeInfo(type, result.put()))) {
            break;
        }
    }
    return result;
}

// Custom data of an interface: the ids of the earlier versions of it that
// its vtable still answers to, as `{...}{...}`.
// {7C1F0C5A-6B0E-5E6B-9D2A-57464341580A}
inline constexpr GUID kPreviousInterfaces = {
    0x7C1F0C5A,
    0x6B0E,
    0x5E6B,
    {0x9D, 0x2A, 0x57, 0x46, 0x43, 0x41, 0x58, 0x0A}};

// OLE Automation (stdole2.tlb).
inline constexpr GUID kOleLibrary = {
    0x00020430, 0, 0, {0xC0, 0, 0, 0, 0, 0, 0, 0x46}};

[[nodiscard]] inline std::wstring guid_text(const GUID& id) {
    wchar_t text[40] = {};
    static_cast<void>(StringFromGUID2(id, text, 40));
    return text;
}

[[nodiscard]] inline std::wstring guid_list(const std::vector<GUID>& ids) {
    std::wstring all;
    for (const auto& id : ids) {
        all += guid_text(id);
    }
    return all;
}

[[nodiscard]] inline std::vector<GUID> guids_in(const std::wstring& text) {
    constexpr std::size_t length = 38;
    std::vector<GUID> ids;
    for (std::size_t at = 0; at + length <= text.size(); at += length) {
        GUID id{};
        if (SUCCEEDED(CLSIDFromString(text.substr(at, length).c_str(), &id))) {
            ids.push_back(id);
        }
    }
    return ids;
}

}  // namespace wfc::activex
