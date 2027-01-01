#pragma once

// The program of an ActiveX DLL (ADR-0015): a generated image that lives in a
// process of someone else. It is loaded once, its objects are made and called
// from outside, and it ends when the DLL goes away. Every function makes the
// program the current one for its time.

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "../interpreter/program_context.hpp"
#include "../interpreter/vb_value.hpp"
#include "native_image.hpp"

namespace wfc::detail {
struct EngineSetup;
class NativeEngine;
struct NativeError;
}  // namespace wfc::detail

namespace wfc::compiler {

// A run-time error that leaves the program: Err as the caller will see it.
struct LibraryFailure final {
    std::int32_t number{};  // 0: none
    std::string description;
    std::string source;
    std::string help_file;
    std::int32_t help_context{};
};

// An argument of a call into the program.
struct LibraryArgument final {
    wfc::detail::Value value;
    bool omitted{};  // an Optional argument that was left out
    bool stored{};   // a ByRef argument that the member may have changed
};

// An object of the program. Whoever keeps one holds a reference.
using LibraryObject = void*;

class NativeLibrary final {
public:
    // `RaiseEvent` of any object, with arguments that a handler may change.
    using EventHook = std::function<void(
        LibraryObject source, const std::string& name,
        std::vector<wfc::detail::Value>& arguments, LibraryFailure& failure)>;

    // Null when the image cannot be loaded (`error` says why). `name` is the
    // project's, `file` the DLL.
    [[nodiscard]] static std::unique_ptr<NativeLibrary> load(
        const NativeImage& image, const wfc::detail::EngineSetup& setup,
        const std::string& code_dll, const std::string& name,
        const std::string& file, std::string& error);
    ~NativeLibrary();
    NativeLibrary(const NativeLibrary&) = delete;
    NativeLibrary& operator=(const NativeLibrary&) = delete;

    [[nodiscard]] wfc::detail::ProgramContext& context() const;
    void on_event(EventHook hook);

    // The module-level arrays and Sub Main, once, before the first object.
    [[nodiscard]] bool start(LibraryFailure& failure);
    // A new object of the class (its name in lower case) with one reference;
    // null when Class_Initialize fails.
    [[nodiscard]] LibraryObject create(const std::string& class_name,
                                       LibraryFailure& failure);
    void retain(LibraryObject object) const;
    void release(LibraryObject object) const;
    // The class, in lower case.
    [[nodiscard]] std::string class_of(LibraryObject object) const;
    // The public members: "call:name", "get:name", "let:name" and
    // "set:name", in lower case.
    [[nodiscard]] std::vector<std::string> members(LibraryObject object) const;
    // Calls a member by such a key; false when the class has none. The new
    // value of a property is the last argument.
    [[nodiscard]] bool call(LibraryObject object, const std::string& key,
                            std::vector<LibraryArgument>& arguments,
                            wfc::detail::Value& result,
                            LibraryFailure& failure) const;
    // Work with the engine of the program, which has its UserControls (the
    // functions for controls in native_engine.hpp). False: `failure` says why.
    [[nodiscard]] bool with_engine(
        const std::function<bool(wfc::detail::NativeEngine&,
                                 wfc::detail::NativeError&)>& work,
        LibraryFailure& failure) const;
    // The object of a UserControl of the engine, and back (null for others).
    [[nodiscard]] LibraryObject control_object(
        const wfc::detail::InstanceData& control) const;
    [[nodiscard]] std::shared_ptr<wfc::detail::InstanceData> control_of(
        LibraryObject object) const;
    // An error nobody took, shown as Visual Basic shows it.
    void show(const LibraryFailure& failure) const;
    // The object as the program's own code holds it in a Variant, and back
    // (null for anything else).
    [[nodiscard]] wfc::detail::Value wrap(LibraryObject object) const;
    [[nodiscard]] LibraryObject unwrap(const wfc::detail::Value& value) const;
    // A new record of a user-defined type, and the type (in lower case) of
    // the record, or of the records of the array, that a value is.
    [[nodiscard]] std::optional<wfc::detail::Value> new_record(
        const std::string& type) const;
    [[nodiscard]] std::string record_type(
        const wfc::detail::Value& value) const;

private:
    struct State;
    NativeLibrary();
    std::unique_ptr<State> state_;
};

}  // namespace wfc::compiler
