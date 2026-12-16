// The objects of an ActiveX DLL as other programs hold them (ADR-0015).
// Windows only; include it after <windows.h>.
#pragma once

#include <ocidl.h>
#include <olectl.h>

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "../compiler/native_library.hpp"
#include "interfaces.hpp"

namespace wfc::activex {

// How the server of a DLL finds its own objects among those a caller hands
// over: not for other programs.
// {E1C57A7F-95D2-5C3B-8B1E-57464341580B}
inline constexpr GUID kServedObject = {
    0xE1C57A7F,
    0x95D2,
    0x5C3B,
    {0x8B, 0x1E, 0x57, 0x46, 0x43, 0x41, 0x58, 0x0B}};

struct ServedIdentity : IUnknown {
    // The program the object belongs to, and the object there.
    virtual const void* STDMETHODCALLTYPE program() = 0;
    virtual void* STDMETHODCALLTYPE object() = 0;
};

class Exported;

// One DLL at work: its program, its interfaces and its objects in use.
class Server final : public wfc::detail::ComBridge {
public:
    Server(std::unique_ptr<wfc::compiler::NativeLibrary> program,
           std::unique_ptr<ComLibrary> library);
    ~Server();
    Server(const Server&) = delete;
    Server& operator=(const Server&) = delete;

    [[nodiscard]] wfc::compiler::NativeLibrary& program() { return *program_; }
    [[nodiscard]] const ComLibrary& library() const { return *library_; }
    // Visual Basic's apartment: one thread runs the program.
    [[nodiscard]] bool on_its_thread() const {
        return GetCurrentThreadId() == thread_;
    }
    [[nodiscard]] bool in_use() const { return uses_ != 0; }
    void use() { ++uses_; }
    void leave() { --uses_; }

    // The COM object for one of the program's: always the same one while it
    // is in use. A new reference.
    [[nodiscard]] IDispatch* dispatch_of(wfc::compiler::LibraryObject object);
    void add(wfc::compiler::LibraryObject object, Exported* exported);
    void remove(wfc::compiler::LibraryObject object);

    // ComBridge
    [[nodiscard]] void* export_object(
        wfc::detail::InstanceData& object) override;
    [[nodiscard]] std::shared_ptr<wfc::detail::InstanceData> import_object(
        void* unknown) override;
    [[nodiscard]] std::optional<wfc::detail::Value> new_record(
        const std::string& type) override;
    [[nodiscard]] bool export_record(const wfc::detail::Value& value,
                                     void* variant) override;
    [[nodiscard]] std::optional<wfc::detail::Value> import_record(
        const void* variant) override;

private:
    void raise(wfc::compiler::LibraryObject source, const std::string& name,
               std::vector<wfc::detail::Value>& arguments);

    std::unique_ptr<wfc::compiler::NativeLibrary> program_;
    std::unique_ptr<ComLibrary> library_;
    std::unordered_map<wfc::compiler::LibraryObject, Exported*> exported_;
    DWORD thread_{GetCurrentThreadId()};
    long uses_{};
};

// An object of the program in use outside: it keeps the object alive.
class Exported {
public:
    Exported(Server& server, wfc::compiler::LibraryObject object);
    virtual ~Exported();
    Exported(const Exported&) = delete;
    Exported& operator=(const Exported&) = delete;

    // Not a new reference.
    [[nodiscard]] virtual IDispatch* dispatch() = 0;
    virtual void raise(const std::string& /*name*/,
                       std::vector<wfc::detail::Value>& /*arguments*/) {}

protected:
    [[nodiscard]] Server& server() const { return server_; }
    [[nodiscard]] wfc::compiler::LibraryObject object() const {
        return object_;
    }

private:
    Server& server_;
    wfc::compiler::LibraryObject object_;
};

// The vtable entries every interface of an object starts with, and the
// function behind its members.
[[nodiscard]] const std::vector<const void*>& vtable_head();
[[nodiscard]] long run_member(std::uint32_t member,
                              const RawArguments* arguments);

// Hands an error to the caller: Err for a Visual Basic program, IErrorInfo
// for others. The result is the HRESULT to return.
[[nodiscard]] HRESULT report(const wfc::compiler::LibraryFailure& failure);

}  // namespace wfc::activex
