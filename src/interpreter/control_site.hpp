// A UserControl of the program in a container of another program (ADR-0015,
// REQ-0323): what the runtime tells the COM side of an ActiveX control, and
// what it asks of it. Internal to the WFC runtime; not part of the public API.
#pragma once

#include <cctype>
#include <cstdint>
#include <optional>
#include <string>

#include "vb_value.hpp"

namespace wfc::detail {

struct InstanceData;

// What happens inside the controls of the program.
class ControlEvents {
public:
    ControlEvents() = default;
    ControlEvents(const ControlEvents&) = delete;
    ControlEvents& operator=(const ControlEvents&) = delete;
    // Events of the windows wait: `NativeEngine::control_drain` runs them. The
    // container has the message loop, so nobody else does.
    virtual void events_wait() = 0;
    // PropertyChanged, with the name as it was given.
    virtual void property_changed(const InstanceData& control,
                                  const std::string& name) = 0;
    // The control gave itself a size, in twips.
    virtual void resized(const InstanceData& control, double width,
                         double height) = 0;
    // The keyboard focus came into the windows of the control, or left them.
    virtual void focus_moved(const InstanceData& control, bool inside) = 0;

protected:
    ~ControlEvents() = default;
};

// Where the PropertyBag of ReadProperties and WriteProperties leads.
class PropertyStore {
public:
    PropertyStore() = default;
    PropertyStore(const PropertyStore&) = delete;
    PropertyStore& operator=(const PropertyStore&) = delete;
    // False when it does not have the property.
    [[nodiscard]] virtual bool read(const std::string& name, Value& value) = 0;
    // False when it cannot keep such a value.
    [[nodiscard]] virtual bool write(const std::string& name,
                                     const Value& value) = 0;

protected:
    ~PropertyStore() = default;
};

// The ambient properties of the container; what it does not say keeps the
// value a form of Visual Basic has.
struct AmbientProperties final {
    std::string display_name;
    bool user_mode{true};
    std::optional<std::int32_t> back_color;
    std::optional<std::int32_t> fore_color;
};

// Whether the design of a form file is a UserControl.
[[nodiscard]] inline bool is_control_design(const std::string& design) {
    std::string text;
    for (const char c : design) {
        text += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return text.find("begin vb.usercontrol ") != std::string::npos;
}

// The form that stands for the container of a control inside the runtime
// (Extender and Ambient work on it as on any form); one for each class.
inline constexpr const char* kSiteFormPrefix = "WfcSite_";

// The form file of it.
[[nodiscard]] inline std::string site_form_text(const std::string& project,
                                                const std::string& control) {
    const std::string name = kSiteFormPrefix + control;
    return "VERSION 5.00\nBegin VB.Form " + name +
           "\n   BorderStyle     =   0\n   ClientHeight    =   15\n"
           "   ClientWidth     =   15\n   Begin " +
           project + "." + control +
           " Control1\n      Left            =   0\n"
           "      Top             =   0\n   End\nEnd\nAttribute VB_Name = \"" +
           name + "\"\n";
}

}  // namespace wfc::detail
