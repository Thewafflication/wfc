// Interpreter: forms and intrinsic controls (REQ-0289). A form is a class
// module with a predeclared instance whose controls are fields; controls are
// native objects whose properties come from the generated type-library
// tables. Windows live in a UiHost (headless by default). Internal to the WFC
// evaluator; not part of the public API.

#include "forms.hpp"
#include "../event_names.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <thread>

#include <set>
#include <wfc/comdlg32/dialogs.hpp>
#include <wfc/comdlg32/fonts.hpp>
#include <wfc/mscomctl/images.hpp>
#include <wfc/mscomctl/items.hpp>
#include <wfc/mscomctl/labeledit.hpp>
#include <wfc/mscomctl/layout.hpp>
#include <wfc/mscomctl/list.hpp>
#include <wfc/mscomctl/range.hpp>
#include <wfc/mscomctl/toolbar.hpp>
#include <wfc/mscomctl/tree.hpp>
#include <wfc/mscomctl2/calendar.hpp>
#include <wfc/mscomctl2/dtpicker.hpp>
#include <wfc/mscomctl2/monthview.hpp>
#include <wfc/mscomctl2/scrollbar.hpp>
#include <wfc/mscomctl2/updown.hpp>
#include <wfc/mswinsck/engine.hpp>
#ifndef _WIN32
#include "../drawn/window_host.hpp"
#endif
#include "../ui/control_tables.hpp"
#include "../ui/printer_device.hpp"
#include "host_path.hpp"
#include "member_call.hpp"
#include "pictures.hpp"
#include "program_context.hpp"
#include "vb_local_date.hpp"
#ifdef _WIN32
#include "../ui/win32_host.hpp"
#endif

namespace wfc::detail {

struct ComctlState;
struct ComctlSupport;
// The lower-case names of the MSComctlLib classes and item types (comctl.inc).
[[nodiscard]] std::vector<std::string> comctl_type_names();
// The merged table (type library members and container extender) of the
// MSComctlLib class named `leaf`, or nullptr (comctl.inc).
[[nodiscard]] const ui::ControlClass* comctl_class(std::string_view leaf);
// Defaults of the MSComctlLib control properties (comctl.inc).
[[nodiscard]] std::optional<Value> comctl_default(const std::string& class_name,
                                                  const std::string& property);
// Polls the Winsock controls for connections and data (ocx.inc).
[[nodiscard]] bool ocx_poll_sockets(Interpreter& in);
[[nodiscard]] bool ocx_has_sockets();
// The control class of `library`.`leaf` among the MSComctlLib, MSComDlg and
// MSWinsockLib controls, or nullptr (comctl.inc).
[[nodiscard]] const ui::ControlClass* library_control_class(
    std::string_view library, std::string_view leaf);

namespace {

[[nodiscard]] std::string lower_text(const std::string_view text) {
    std::string result;
    for (const char c : text) {
        result.push_back(ascii_lower(c));
    }
    return result;
}

// The class that stands for the original control with the lower-case ProgID
// `progid` (`MSComctlLib.TreeCtrl.2`), or nullptr.
[[nodiscard]] const ui::ControlClass* common_control_class(
    std::string_view progid) {
    static const std::map<std::string_view, std::string_view> classes = {
        {"mscomctllib.tabstrip", "tabstrip"},
        {"mscomctllib.toolbar", "toolbar"},
        {"mscomctllib.sbarctrl", "statusbar"},
        {"mscomctllib.progctrl", "progressbar"},
        {"mscomctllib.treectrl", "treeview"},
        {"mscomctllib.listviewctrl", "listview"},
        {"mscomctllib.imagelistctrl", "imagelist"},
        {"mscomctllib.slider", "slider"},
        {"mscomctllib.imagecomboctl", "imagecombo"},
        {"mscomctl2.animation", "animation"},
        {"mscomctl2.updown", "updown"},
        {"mscomctl2.monthview", "monthview"},
        {"mscomctl2.dtpicker", "dtpicker"},
        {"mscomctl2.flatscrollbar", "flatscrollbar"},
        {"mscomdlg.commondialog", "commondialog"},
        {"mswinsock.winsock", "winsock"}};
    const auto dot = progid.rfind('.');
    if (dot != std::string_view::npos && dot + 2U == progid.size() &&
        (progid.back() == '1' || progid.back() == '2')) {
        progid.remove_suffix(2U);
    }
    const auto found = classes.find(progid);
    return found == classes.end() ? nullptr : comctl_class(found->second);
}

// The zero value of a type-library type name.
[[nodiscard]] Value default_for_type(const std::string& type) {
    if (type == "String") {
        return Value{std::string{}};
    }
    if (type == "Integer") {
        return Value{Int16{0}};
    }
    if (type == "Long" || type == "ULong" ||
        (type.size() > 9 && type.ends_with("Constants"))) {
        return Value{Integer{0}};  // an enumeration or a colour is a Long
    }
    if (type == "Single") {
        return Value{0.0F};
    }
    if (type == "Double") {
        return Value{0.0};
    }
    if (type == "Boolean") {
        return Value{false};
    }
    if (type == "Variant") {
        return Value{Empty{}};
    }
    return Value{Nothing{}};
}

// Design-time defaults that differ from the zero value of the type; a
// property a .frm omits keeps its default.
// A directory path as VB shows it: backslashes, no trailing separator
// except on a root.
[[nodiscard]] std::string directory_text(const std::filesystem::path& path) {
    std::error_code ignored;
    auto text = std::filesystem::absolute(path, ignored)
                    .lexically_normal()
                    .make_preferred()
                    .string();
    while (text.size() > 3U && (text.back() == '\\' || text.back() == '/')) {
        text.pop_back();
    }
    return text;
}

[[nodiscard]] std::string current_drive_text() {
    std::error_code ignored;
    const auto root = std::filesystem::current_path(ignored).root_name();
    std::string text = root.string();
    for (char& c : text) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return text.empty() ? std::string{"c:"} : text;
}

[[nodiscard]] bool wildcard_match(const std::string& pattern,
                                  const std::string& name) {
    const auto lower = [](const char c) {
        return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    };
    std::size_t p = 0;
    std::size_t n = 0;
    std::size_t star = std::string::npos;
    std::size_t mark = 0;
    while (n < name.size()) {
        if (p < pattern.size() &&
            (pattern[p] == '?' || lower(pattern[p]) == lower(name[n]))) {
            ++p;
            ++n;
        } else if (p < pattern.size() && pattern[p] == '*') {
            star = p++;
            mark = n;
        } else if (star != std::string::npos) {
            p = star + 1U;
            n = ++mark;
        } else {
            return false;
        }
    }
    while (p < pattern.size() && pattern[p] == '*') {
        ++p;
    }
    return p == pattern.size();
}

[[nodiscard]] std::optional<Value> property_default(
    const std::string& class_name, const std::string& property) {
    if (const auto common_control = comctl_default(class_name, property)) {
        return common_control;
    }
    if ((class_name == "filelistbox" || class_name == "dirlistbox") &&
        property == "path") {
        return Value{directory_text(std::filesystem::current_path())};
    }
    if (class_name == "filelistbox" && property == "pattern") {
        return Value{std::string{"*.*"}};
    }
    if (class_name == "drivelistbox" && property == "drive") {
        return Value{current_drive_text()};
    }
    static const std::map<std::string, Value> common = {
        {"visible", Value{true}},
        {"enabled", Value{true}},
        {"tabstop", Value{true}},
        {"causesvalidation", Value{true}},
        {"forecolor", Value{Integer{-2147483630}}},
        {"backcolor", Value{Integer{-2147483633}}},
        {"drawwidth", Value{Int16{1}}},
        {"scalemode", Value{Int16{1}}},
        {"fontsize", Value{8.25F}},
        {"fontname", Value{std::string{"MS Sans Serif"}}},
        {"appearance", Value{Int16{1}}},
        {"fillstyle", Value{Int16{1}}},  // transparent
        // Measured with VB6 (evidence/reference/control-probe-5): the
        // values a form or control has when its .frm does not set them.
        {"drawmode", Value{Int16{13}}},  // vbCopyPen
        {"fonttransparent", Value{true}},
        {"hasdc", Value{true}},
        {"clipcontrols", Value{true}},
        {"linktimeout", Value{Int16{50}}},
        {"maskcolor", Value{Integer{12632256}}},  // &HC0C0C0
        {"borderwidth", Value{Int16{1}}},
        {"usemnemonic", Value{true}},
        {"hideselection", Value{true}},
        {"integralheight", Value{true}},
        {"autoshowchildren", Value{true}},
        {"maxbutton", Value{true}},
        {"minbutton", Value{true}},
        {"controlbox", Value{true}},
        {"showintaskbar", Value{true}},
        {"moveable", Value{true}},
        {"normal", Value{true}},
        {"readonly", Value{true}},
        {"archive", Value{true}},
    };
    // The edit and list controls use the window colours, and Line and
    // Shape draw with the window text colour.
    if ((class_name == "textbox" || class_name == "combobox" ||
         class_name == "listbox" || class_name == "drivelistbox" ||
         class_name == "dirlistbox" || class_name == "filelistbox" ||
         class_name == "shape") &&
        property == "backcolor") {
        return Value{Integer{-2147483643}};  // vbWindowBackground
    }
    if ((class_name == "textbox" || class_name == "combobox" ||
         class_name == "listbox" || class_name == "drivelistbox" ||
         class_name == "dirlistbox" || class_name == "filelistbox") &&
        property == "forecolor") {
        return Value{Integer{-2147483640}};  // vbWindowText
    }
    if ((class_name == "line" || class_name == "shape") &&
        property == "bordercolor") {
        return Value{Integer{-2147483640}};
    }
    if ((class_name == "textbox" || class_name == "picturebox" ||
         class_name == "frame" || class_name == "line" ||
         class_name == "shape" || class_name == "ole") &&
        property == "borderstyle") {
        return Value{Int16{1}};
    }
    if (class_name == "label" && property == "backstyle") {
        return Value{Int16{1}};  // opaque
    }
    if (class_name == "form" && property == "borderstyle") {
        return Value{Int16{2}};
    }
    if ((class_name == "hscrollbar" || class_name == "vscrollbar") &&
        property == "max") {
        return Value{Int16{32767}};
    }
    if ((class_name == "hscrollbar" || class_name == "vscrollbar") &&
        (property == "smallchange" || property == "largechange")) {
        return Value{Int16{1}};
    }
    if (class_name == "form" && property == "visible") {
        return Value{false};
    }
    if (class_name == "form" || class_name == "mdiform") {
        if (property == "width") {
            return Value{4920.0F};
        }
        if (property == "height") {
            return Value{3780.0F};
        }
        if (property == "clientwidth") {
            return Value{4680.0F};
        }
        if (property == "clientheight") {
            return Value{3195.0F};
        }
    }
    const auto found = common.find(property);
    if (found != common.end()) {
        return found->second;
    }
    return std::nullopt;
}

// The values a property of a form or an intrinsic control accepts at run
// time; any other value raises 380 (measured with VB6 in
// evidence/reference/control-probe-5). `MousePointer` also takes 99.
[[nodiscard]] std::optional<std::pair<long, long>> intrinsic_range(
    const std::string& class_name, const std::string& property) {
    constexpr long kNoLimit = 2147483647L;
    const auto is = [&class_name](const char* name) {
        return class_name == name;
    };
    if (property == "borderstyle") {
        if (is("form") || is("mdiform")) {
            return std::pair{0L, 5L};
        }
        if (is("line") || is("shape")) {
            return std::pair{0L, 6L};
        }
        return std::pair{0L, 1L};
    }
    if (property == "alignment") {
        return is("checkbox") || is("optionbutton") ? std::pair{0L, 1L}
                                                    : std::pair{0L, 2L};
    }
    if (property == "oledropmode") {
        return is("picturebox") || is("textbox") || is("image")
                   ? std::pair{0L, 2L}
                   : std::pair{0L, 1L};
    }
    if (property == "value" && is("checkbox")) {
        return std::pair{0L, 2L};
    }
    static const std::map<std::string, std::pair<long, long>> ranges = {
        {"windowstate", {0L, 2L}},     {"mousepointer", {0L, 15L}},
        {"drawstyle", {0L, 6L}},       {"drawwidth", {1L, 32767L}},
        {"fillstyle", {0L, 7L}},       {"drawmode", {1L, 16L}},
        {"appearance", {0L, 1L}},      {"palettemode", {0L, 2L}},
        {"tabindex", {0L, 32767L}},    {"dragmode", {0L, 1L}},
        {"align", {0L, 4L}},           {"oledragmode", {0L, 1L}},
        {"backstyle", {0L, 1L}},       {"selstart", {0L, kNoLimit}},
        {"sellength", {0L, kNoLimit}}, {"maxlength", {0L, kNoLimit}},
        {"smallchange", {1L, 32767L}}, {"largechange", {1L, 32767L}},
        {"interval", {0L, 65535L}},    {"shape", {0L, 5L}},
        {"borderwidth", {1L, 8192L}},
    };
    if (const auto found = ranges.find(property); found != ranges.end()) {
        return found->second;
    }
    return std::nullopt;
}

// The property a bare reference to the object stands for.
[[nodiscard]] std::string default_property_of(const std::string& class_name) {
    if (class_name == "textbox" || class_name == "combobox" ||
        class_name == "listbox") {
        return "text";
    }
    if (class_name == "label" || class_name == "frame") {
        return "caption";
    }
    if (class_name == "commandbutton" || class_name == "checkbox" ||
        class_name == "optionbutton" || class_name == "hscrollbar" ||
        class_name == "vscrollbar" || class_name == "progressbar" ||
        class_name == "slider" || class_name == "updown" ||
        class_name == "flatscrollbar" || class_name == "monthview" ||
        class_name == "dtpicker") {
        return "value";
    }
    if (class_name == "imagecombo") {
        return "text";
    }
    if (class_name == "picturebox" || class_name == "image") {
        return "picture";
    }
    if (class_name == "timer") {
        return "enabled";
    }
    if (class_name == "line") {
        return "visible";
    }
    if (class_name == "shape") {
        return "shape";
    }
    if (class_name == "drivelistbox") {
        return "drive";
    }
    if (class_name == "dirlistbox") {
        return "path";
    }
    if (class_name == "filelistbox") {
        return "filename";
    }
    return {};
}

constexpr Integer kErrorAlreadyReported = -1;

// ----- ActiveX controls (the extender the container adds) -------------------

const ui::MemberRow kExtenderMembers[] = {
    {"Left", 'g', "Single", 1, ""},
    {"Left", 'l', "Single", 1, ""},
    {"Top", 'g', "Single", 2, ""},
    {"Top", 'l', "Single", 2, ""},
    {"Width", 'g', "Single", 3, ""},
    {"Width", 'l', "Single", 3, ""},
    {"Height", 'g', "Single", 4, ""},
    {"Height", 'l', "Single", 4, ""},
    {"Visible", 'g', "Boolean", 5, ""},
    {"Visible", 'l', "Boolean", 5, ""},
    {"TabIndex", 'g', "Integer", 6, ""},
    {"TabIndex", 'l', "Integer", 6, ""},
    {"TabStop", 'g', "Boolean", 7, ""},
    {"TabStop", 'l', "Boolean", 7, ""},
    {"Tag", 'g', "String", 8, ""},
    {"Tag", 'l', "String", 8, ""},
    {"ToolTipText", 'g', "String", 9, ""},
    {"ToolTipText", 'l', "String", 9, ""},
    {"HelpContextID", 'g', "Long", 10, ""},
    {"HelpContextID", 'l', "Long", 10, ""},
    {"CausesValidation", 'g', "Boolean", 11, ""},
    {"CausesValidation", 'l', "Boolean", 11, ""},
    {"DragMode", 'g', "Integer", 12, ""},
    {"DragMode", 'l', "Integer", 12, ""},
    {"Name", 'g', "String", 13, ""},
    {"Parent", 'g', "Object", 14, ""},
    {"Container", 'g', "Object", 15, ""},
    {"Default", 'g', "Boolean", 21, ""},
    {"Default", 'l', "Boolean", 21, ""},
    {"Cancel", 'g', "Boolean", 22, ""},
    {"Cancel", 'l', "Boolean", 22, ""},
    {"Object", 'g', "Object", 16, ""},
    {"SetFocus", 'm', "Void", 17, ""},
    {"ZOrder", 'm', "Void", 18, "Position:Variant:o"},
    {"Move", 'm', "Void", 19,
     "Left:Single;Top:Variant:o;Width:Variant:o;Height:Variant:o"},
    {"Drag", 'm', "Void", 20, "Action:Variant:o"},
};
const ui::MemberRow kExtenderEvents[] = {
    {"GotFocus", 'm', "HRESULT", 1, ""},
    {"LostFocus", 'm', "HRESULT", 2, ""},
    {"DragDrop", 'm', "HRESULT", 3, "Source:Control;X:Single;Y:Single"},
    {"DragOver", 'm', "HRESULT", 4,
     "Source:Control;X:Single;Y:Single;State:Integer"},
    {"Validate", 'm', "HRESULT", 5, "Cancel:Boolean"},
};
const ui::ControlClass kExtenderClass = {
    "ActiveXControl", kExtenderMembers,
    sizeof(kExtenderMembers) / sizeof(kExtenderMembers[0]), kExtenderEvents,
    sizeof(kExtenderEvents) / sizeof(kExtenderEvents[0])};

// A form or an intrinsic control.
class ControlObject final : public NativeObject {
public:
    [[nodiscard]] bool default_is_indexed() const override { return is_form; }
    ControlObject(const ui::ControlClass* control_class,
                  std::string object_name, const long array_index,
                  const bool form_object)
        : cls(control_class),
          name(lower_text(object_name)),
          display_name(object_name),
          index(array_index),
          is_form(form_object),
          class_key(lower_text(control_class->name)) {}

    [[nodiscard]] std::string type_name() const override {
        if (!type_label.empty()) {
            return type_label;
        }
        return is_form ? "Form" : std::string(cls->name);
    }

    [[nodiscard]] bool has_member(const std::string& member) const override {
        if (is_form && current_program().hooks != nullptr) {
            if (const auto owner = self.lock();
                owner != nullptr &&
                current_program().hooks->has(*owner, member)) {
                return true;
            }
        }
        return member == "name" || member == "index" ||
               member == "linkexecute" || member == "linkpoke" ||
               member == "linkrequest" || member == "linksend" ||
               member == "linkopen" ||
               ui::find_member(*cls, member, '*') != nullptr;
    }

    [[nodiscard]] bool get(Interpreter& in, const std::string& member,
                           std::vector<CallArgument>& arguments, Value& result,
                           NativeFailure& failure) override;
    [[nodiscard]] bool put(Interpreter& in, const std::string& member,
                           std::vector<CallArgument>& arguments,
                           const Value& value, NativeFailure& failure) override;
    [[nodiscard]] bool put_intrinsic_geometry(const std::string& wanted,
                                              Value& converted,
                                              NativeFailure& failure);
    [[nodiscard]] bool put_intrinsic_text(const std::string& wanted,
                                          Value& converted,
                                          NativeFailure& failure);

    const ui::ControlClass* cls;
    std::string name;  // lower-cased: the key of the form's field
    std::string display_name;
    long index;
    bool is_form;
    std::string class_key;
    std::weak_ptr<InstanceData> form;  // the owning form (itself for a form)
    std::weak_ptr<InstanceData> self;  // the instance this object belongs to
    std::string container;             // enclosing frame/picture box, or empty
    long container_index{-1};          // its element of a control array
    ui::WindowId window{ui::kNoWindow};
    std::map<std::string, Value> values;
    std::map<std::string, Value> design;  // values at load time
    // Form state. `activated`: the form has been displayed (its first Show
    // raised Resize); `focus_name`/`focus_index`: the control that had the
    // focus when the form was last deactivated.
    std::string focus_name;
    long focus_index{-1};
    bool loaded{false};
    bool shown{false};
    bool unloading{false};
    // A form: the size to go back to from a maximized or minimized state
    // (a host without windows), whether its aligned controls are being laid
    // out, and the client area its MDI children have (twips).
    std::optional<std::pair<double, double>> normal_size;
    bool aligning{false};
    bool shown_minimized{false};  // its first Show did not activate it
    double mdi_width{0.0};
    double mdi_height{0.0};
    bool activated{false};
    // Control arrays: the element objects by index.
    std::map<long, Value> elements;
    // ListBox and ComboBox items (REQ-0289).
    std::vector<std::string> items;
    // What a directory list box shows (indented names); empty: `items`.
    std::vector<std::string> display;
    std::vector<long> item_data;
    std::vector<bool> chosen;  // MultiSelect selection flags
    long list_index{-1};
    // A DirListBox holds the folders above its path, the path itself and its
    // subfolders; VB counts from the first subfolder, so the path is -1.
    long list_base{0};
    long top_index{0};  // TopIndex, when the host has no window to ask
    long new_index{-1};
    long order{0};  // creation order (the default TabIndex)
    // The place ZOrder gave a control drawn on its surface (smaller is in
    // front); without one, `order`: the first in the form file is in front.
    std::optional<long> z_order;
    bool dynamic{false};    // loaded at run time (Load Control(i))
    bool bind_busy{false};  // a bound control is being refreshed
    // An ActiveX control: its class id and the COM object the site created.
    std::string activex_clsid;
    // An MSComctlLib control: its collections and items (comctl.inc).
    std::shared_ptr<ComctlState> comctl;
    // Gives the control the list or items of its design again: a form that is
    // loaded after an Unload has new controls. (Not at the Unload, which can
    // come from an event of the control.)
    std::function<void(ControlObject&)> as_designed;
    bool was_unloaded{false};
    // An in-project UserControl hosted by a form: its class name; and, on the
    // UserControl itself, the hosting form's extender object.
    std::string usercontrol_class;
    std::string type_label;  // TypeName of a hosted control (its own class)
    Value extender{Nothing{}};
    Value inner{Nothing{}};
    Value ambient{Nothing{}};   // a UserControl's Ambient object, once used
    bool control_shown{false};  // a host: its UserControl has had Show
    bool events_live{false};    // ... and its events reach the form
    bool default_shown{false};  // ... and its Ambient.DisplayAsDefault
    bool resizing{false};       // ... and a Resize of it is running
    unsigned long paints{0};    // the Paint events it has had
    bool sized{false};          // a UserControl: it has had a Resize
    bool user_mode{true};       // a host: what Ambient.UserMode says
    // A UserControl: the AsyncReads that run, by property name in lower
    // case, and whether CancelAsyncRead stopped them.
    std::map<std::string, bool> async_reads;
    ui::WindowId embedded{ui::kNoWindow};  // the window of an OLE object
    // A Printer object (REQ-0321): the device it prints on, and whether
    // drawing on it failed since the document started.
    std::shared_ptr<ui::PrinterDevice> printer;
    bool printer_failed{false};
    [[nodiscard]] bool is_activex() const {
        return class_key == "activexcontrol";
    }
    [[nodiscard]] bool is_user_control_host() const {
        return is_activex() && !usercontrol_class.empty();
    }
    [[nodiscard]] bool is_list() const {
        return class_key == "listbox" || class_key == "combobox" ||
               is_file_list();
    }
    [[nodiscard]] bool is_file_list() const {
        return class_key == "filelistbox" || class_key == "dirlistbox" ||
               class_key == "drivelistbox";
    }
    // Whether the control can hold the keyboard focus.
    [[nodiscard]] bool focusable() const {
        return class_key != "label" && class_key != "timer" &&
               class_key != "frame" && class_key != "shape" &&
               class_key != "line" && class_key != "image" &&
               class_key != "menu";
    }
    [[nodiscard]] bool is_scroll() const {
        return class_key == "hscrollbar" || class_key == "vscrollbar" ||
               class_key == "flatscrollbar";
    }
};

// A control array: `Command1(0)`, `Command1.Count`.
// A subscript of a control array or list, or a list's ListIndex: an integer, or
// any number or numeric text, rounded as VB6 does (`Img(Index - (a - b) / 2)`
// has a Double subscript, and `List1.ListIndex = Val(text)` a Double value).
[[nodiscard]] std::optional<long> subscript_of(const Value& value) {
    if (const auto whole = whole_value(value)) {
        return static_cast<long>(*whole);
    }
    if (is_number(value)) {
        const double number = as_double(value);
        if (std::isfinite(number) && std::fabs(number) < 2147483648.0) {
            return static_cast<long>(std::nearbyint(number));
        }
    }
    if (const auto* text = std::get_if<std::string>(&value)) {
        const auto number = parse_numeric_string(*text);
        if (number.status == NumericStringStatus::valid &&
            std::fabs(number.value) < 2147483648.0) {
            return static_cast<long>(std::nearbyint(number.value));
        }
    }
    return std::nullopt;
}

class ControlArray final : public NativeObject {
public:
    [[nodiscard]] bool default_is_indexed() const override { return true; }
    [[nodiscard]] std::string type_name() const override { return "Object"; }
    [[nodiscard]] bool has_member(const std::string& member) const override {
        return member == "count" || member == "lbound" || member == "ubound" ||
               member == "item" || member == "_default";
    }
    [[nodiscard]] bool get(Interpreter&, const std::string& member,
                           std::vector<CallArgument>& arguments, Value& result,
                           NativeFailure& failure) override {
        if (member == "count") {
            result = Value{static_cast<Integer>(elements.size())};
            return true;
        }
        if (member == "lbound" || member == "ubound") {
            long value = 0;
            if (!elements.empty()) {
                value = member == "lbound" ? elements.begin()->first
                                           : elements.rbegin()->first;
            }
            result = Value{static_cast<Integer>(value)};
            return true;
        }
        if (member == "item" || member == "_default") {
            if (arguments.size() != 1U) {
                failure = NativeFailure{450, "Wrong number of arguments"};
                return true;
            }
            const auto wanted = subscript_of(arguments[0].value);
            if (!wanted.has_value()) {
                failure = NativeFailure{13, "Type mismatch"};
                return true;
            }
            const auto found = elements.find(*wanted);
            if (found == elements.end()) {
                failure = NativeFailure{340, "Control array element '" +
                                                 std::to_string(*wanted) +
                                                 "' doesn't exist"};
                return true;
            }
            result = found->second;
            return true;
        }
        return false;
    }
    [[nodiscard]] bool put(Interpreter& in, const std::string& member,
                           std::vector<CallArgument>& arguments,
                           const Value& value,
                           NativeFailure& failure) override {
        if ((member != "item" && member != "_default") ||
            arguments.size() != 1U) {
            return false;
        }
        // `Text1(i) = x`: the default property of the element.
        const auto wanted = subscript_of(arguments[0].value);
        const auto found =
            wanted.has_value() ? elements.find(*wanted) : elements.end();
        if (found == elements.end()) {
            failure = NativeFailure{340, "Control array element doesn't exist"};
            return true;
        }
        const auto* holder = std::get_if<ObjectInstance>(&found->second);
        if (holder == nullptr || holder->data == nullptr ||
            holder->data->native == nullptr) {
            return false;
        }
        std::vector<CallArgument> none;
        return holder->data->native->put(in, "_default", none, value, failure);
    }
    std::map<long, Value> elements;
};

[[nodiscard]] ControlObject* control_of(InstanceData& instance) {
    return dynamic_cast<ControlObject*>(instance.native.get());
}

[[nodiscard]] ControlObject* control_of(const Value& value) {
    const auto* holder = std::get_if<ObjectInstance>(&value);
    if (holder == nullptr || holder->data == nullptr) {
        return nullptr;
    }
    return control_of(*holder->data);
}

// The values that an enumeration of MSCOMCTL.OCX accepts, from the probe.
[[nodiscard]] std::optional<std::pair<Integer, Integer>> comctl_enum_range(
    const std::string& type) {
    static const std::map<std::string, std::pair<Integer, Integer>> ranges = {
        {"AlignmentConstants", {0, 1}},
        {"AppearanceConstants", {0, 1}},
        {"ArrowsConstants", {0, 2}},
        {"BorderStyleConstants", {0, 1}},
        {"DayConstants", {1, 7}},
        {"FlatScrollBarAppearanceConstants", {0, 2}},
        {"FormatConstants", {0, 3}},
        {"MonthConstants", {1, 12}},
        {"LabelEditConstants", {0, 1}},
        {"ListArrangeConstants", {0, 2}},
        {"ListLabelEditConstants", {0, 1}},
        {"ListPictureAlignmentConstants", {0, 5}},
        {"ListSortOrderConstants", {0, 1}},
        {"ListTextBackgroundConstants", {0, 1}},
        {"ListViewConstants", {0, 3}},
        {"MousePointerConstants", {0, 15}},
        {"OLEDragConstants", {0, 1}},
        {"OLEDropConstants", {0, 1}},
        {"OrientationConstants", {0, 1}},
        {"PrinterOrientationConstants", {1, 2}},
        {"ProtocolConstants", {0, 1}},
        {"PlacementConstants", {0, 3}},
        {"SbarStyleConstants", {0, 1}},
        {"ScrollingConstants", {0, 1}},
        {"TabSelStyleConstants", {0, 1}},
        {"TabStyleConstants", {0, 2}},
        {"TabWidthStyleConstants", {0, 2}},
        {"TextPositionConstants", {0, 1}},
        {"TickStyleConstants", {0, 3}},
        {"ToolbarStyleConstants", {0, 1}},
        {"ToolbarTextAlignConstants", {0, 1}},
        {"TreeLineStyleConstants", {0, 1}},
        {"TreeStyleConstants", {0, 7}},
    };
    const auto found = ranges.find(type);
    if (found == ranges.end()) {
        return std::nullopt;
    }
    return found->second;
}

// Converts `value` to the type-library type of a property.
[[nodiscard]] bool coerce_property(Interpreter& in, Value& value,
                                   const std::string& type,
                                   NativeFailure& failure,
                                   bool comctl_enums = false);

}  // namespace

// Sets a property the control libraries handle by themselves; false when it is
// none of theirs (ocx_dispatch.inc).
[[nodiscard]] bool ocx_put(Interpreter& in, ControlObject& self,
                           const std::string& member,
                           std::vector<CallArgument>& arguments,
                           const Value& value, NativeFailure& failure);

// Drops what a control holds outside its values when its form is unloaded.
void ocx_unloaded(ControlObject& control);

struct ComctlSupport {
    static void init(ControlObject& control);
    // One tab and one panel for a control the form file left empty.
    static void add_defaults(ControlObject& control);
    // Marks changes made while handling host input (not echoed back).
    static void from_host(ControlObject& control, bool on);
    [[nodiscard]] static bool get(Interpreter& in, ControlObject& self,
                                  const std::string& member,
                                  std::vector<CallArgument>& arguments,
                                  Value& result, NativeFailure& failure);
    [[nodiscard]] static bool put(Interpreter& in, ControlObject& self,
                                  const std::string& member,
                                  std::vector<CallArgument>& arguments,
                                  const Value& value, NativeFailure& failure);
    // A scripted user action (`ui <target> <action> ...`).
    [[nodiscard]] static bool user_input(Interpreter& in, InstanceData& form,
                                         ControlObject& self,
                                         const std::string& action,
                                         const std::string& rest);
};

// Pushes the state of a common control to the host (comctl.inc).
void comctl_push(Interpreter& in, ControlObject& control);

// HKEY_CURRENT_USER string values (com_automation.cpp).
bool wfc_registry_write(const std::string& key, const std::string& subkey,
                        const std::string& name, const std::string& data);
std::optional<std::string> wfc_registry_read(const std::string& key,
                                             const std::string& subkey,
                                             const std::string& name);

// The diagnostic of a persisted control state that is not read.
constexpr const char* kUnreadableStateCode = "WFC0293";

// Reads the BeginProperty groups a form file holds for a common control
// (comctl.inc).
// The common controls that need the whole form once it has loaded (an UpDown
// writes its Value to its buddy), before Form_Load runs.
void comctl_form_loaded(Interpreter& in, InstanceData& form);
void comctl_load_persisted(Interpreter& in, ControlObject& control,
                           const ui::FrmObject& source,
                           const std::string& frx_directory);

// Everything that needs Interpreter internals; a friend of Interpreter.
struct FormSupport {
    [[nodiscard]] static std::string text_of(const Value& value) {
        return Interpreter::render(value);
    }
    [[nodiscard]] static std::size_t offset_of(Interpreter& in) {
        return in.offset_;
    }
    // The next scripted answer for a dialog of `kind` (open, save, color...).
    [[nodiscard]] static std::optional<std::string> dialog_answer(
        Interpreter& in, const std::string& kind) {
        return in.form_dialog_answer(kind);
    }
    // A load-time warning goes to the Immediate output.
    static void warn(Interpreter& in, const std::string& text) {
        in.debug_output_ += text + "\n";
    }

    static FormRuntime& runtime(Interpreter& in) {
        if (!in.forms_) {
            make_runtime(in);
            in.forms_->host->set_menu_events([&in](const ui::UiEvent& event) {
                return menu_event(in, event);
            });
        }
        return *in.forms_;
    }

    static void make_runtime(Interpreter& in) {
        in.forms_ = std::make_shared<FormRuntime>();
        if (in.ui_mode_ == "text") {
            in.forms_->host = std::make_unique<ui::TextHost>();
            return;
        }
#ifdef _WIN32
        if (in.ui_mode_ == "win32") {
            auto native = std::make_unique<ui::Win32Host>();
            if (native->usable()) {
                if (in.fit_screen_ && in.fit_width_ > 0.0 &&
                    in.fit_height_ > 0.0) {
                    native->set_fit(in.fit_width_, in.fit_height_,
                                    in.fit_screen_size_);
                }
                in.forms_->host = std::move(native);
                return;
            }
        }
#else
        if (in.ui_mode_ == "win32") {
            in.forms_->host = ui::make_window_host();
            if (in.forms_->host != nullptr) {
                return;
            }
            // A dialog of a program without forms, or the display is gone.
            std::cerr << "wfc: error: a window cannot be shown: there is no "
                         "connection to an X server\n";
            std::exit(3);
        }
#endif
        auto host = std::make_unique<ui::HeadlessHost>();
        in.forms_->headless = host.get();
        in.forms_->host = std::move(host);
    }

    // The host calls the program about OLE drags from the first control that
    // takes part in them.
    static FormRuntime& ole_runtime(Interpreter& in) {
        auto& state = runtime(in);
        if (state.ole_site == nullptr) {
            state.ole_site = make_ole_site(in);
            state.host->set_ole_site(state.ole_site.get());
        }
        return state;
    }
    [[nodiscard]] static std::unique_ptr<ui::OleDragSite> make_ole_site(
        Interpreter& in);

    // OLEDropMode and OLEDragMode reach the host.
    static void push_ole_modes(Interpreter& in, const ControlObject& object) {
        if (object.window == ui::kNoWindow) {
            return;
        }
        if (number_of(object, "oledropmode") != 0.0) {
            ole_runtime(in).host->accept_ole_drops(object.window);
        }
        runtime(in).host->set_ole_source(
            object.window, number_of(object, "oledragmode") == 1.0);
    }

    [[nodiscard]] static Value control_value(InstanceData& form,
                                             const ControlObject& object);
    // Whether `member` of an ActiveX control belongs to the control itself
    // rather than to the container's extender.
    [[nodiscard]] static bool activex_forwards(const ControlObject& self,
                                               const std::string& member) {
        if (member == "name" || member == "index" || member == "object") {
            return false;
        }
        if (member == "_default") {
            return true;
        }
        if (member == "default" || member == "cancel") {
            return !acts_as_button(self);  // else the container's
        }
        return ui::find_member(*self.cls, member, 'g') == nullptr &&
               ui::find_member(*self.cls, member, 'l') == nullptr &&
               ui::find_member(*self.cls, member, 's') == nullptr &&
               ui::find_member(*self.cls, member, 'm') == nullptr;
    }

    [[nodiscard]] static bool activex_get(Interpreter& in, ControlObject& self,
                                          const std::string& member,
                                          std::vector<CallArgument>& arguments,
                                          Value& result,
                                          NativeFailure& failure) {
        const auto* held = std::get_if<ObjectInstance>(&self.inner);
        if (held == nullptr || held->data == nullptr) {
            failure = NativeFailure{
                91, "Object variable or With block variable not set"};
            return true;
        }
        const auto keep = held->data;
        if (keep->com == nullptr) {
            if (current_program().hooks != nullptr &&
                current_program().hooks->has(
                    *keep, member == "_default" ? std::string{} : member)) {
                // A UserControl of a compiled program: its code answers.
                return current_program().hooks->get(*keep, member, arguments,
                                                    result, failure);
            }
            // An in-project UserControl: its public members by name.
            auto value = in.late_member(
                self.inner, member == "_default" ? std::string{} : member,
                kCallRead, arguments, nullptr, in.offset_);
            if (!value.has_value()) {
                failure = reported();
                return true;
            }
            result = std::move(*value);
            return true;
        }
        auto value = in.com_get_member_with(
            *keep, member == "_default" ? std::string{} : member, arguments,
            in.offset_);
        if (!value.has_value()) {
            failure = reported();
            return true;
        }
        result = std::move(*value);
        return true;
    }

    [[nodiscard]] static bool activex_put(Interpreter& in, ControlObject& self,
                                          const std::string& member,
                                          std::vector<CallArgument>& arguments,
                                          const Value& value,
                                          NativeFailure& failure) {
        const auto* held = std::get_if<ObjectInstance>(&self.inner);
        if (held == nullptr || held->data == nullptr) {
            failure = NativeFailure{
                91, "Object variable or With block variable not set"};
            return true;
        }
        const auto keep = held->data;
        if (keep->com == nullptr) {
            if (current_program().hooks != nullptr &&
                current_program().hooks->has(*keep, member)) {
                return current_program().hooks->put(*keep, member, arguments,
                                                    value, failure);
            }
            const std::string name =
                member == "_default" ? std::string{} : member;
            if (!in.late_member(self.inner, name,
                                in.late_put_kind(*keep, name, value), arguments,
                                &value, in.offset_)
                     .has_value()) {
                failure = reported();
            }
            return true;
        }
        if (!in.com_put_member(*keep,
                               member == "_default" ? std::string{} : member,
                               arguments, value, in.offset_)) {
            failure = reported();
        }
        return true;
    }

    // The members of the OLE container control: an embedded object is created
    // from its class (a ProgID or CLSID) and reached through `Object`.
    [[nodiscard]] static bool ole_member(Interpreter& in, ControlObject& self,
                                         const std::string& member,
                                         std::vector<CallArgument>& arguments,
                                         Value& result,
                                         NativeFailure& failure) {
        const bool present = std::holds_alternative<ObjectInstance>(self.inner);
        if (member == "object") {
            result = self.inner;
            return true;
        }
        if (member == "appisrunning") {
            result = Value{present};
            return true;
        }
        if (member == "oletype") {
            result = Value{Int16{static_cast<std::int16_t>(present ? 1 : 3)}};
            return true;
        }
        if (member == "createembed") {
            std::string text;
            if (arguments.size() >= 2U &&
                std::holds_alternative<std::string>(arguments[1].value)) {
                text = std::get<std::string>(arguments[1].value);
            } else {
                const auto known = self.values.find("class");
                if (known != self.values.end() &&
                    std::holds_alternative<std::string>(known->second)) {
                    text = std::get<std::string>(known->second);
                }
            }
            const std::string clsid = in.com_progid_to_clsid(text);
            if (clsid.empty()) {
                failure = NativeFailure{
                    31018, "Class is not set"};  // the OLE container's error
                return true;
            }
            auto& host = *runtime(in).host;
            if (self.embedded != ui::kNoWindow) {
                host.destroy_window(self.embedded);
            }
            self.embedded = host.create_window("ActiveX:" + clsid, self.window);
            void* unknown = host.activex_object(self.embedded);
            if (unknown == nullptr) {
                host.destroy_window(self.embedded);
                self.embedded = ui::kNoWindow;
                failure =
                    NativeFailure{429, "ActiveX component can't create object"};
                return true;
            }
            self.inner = in.com_wrap_unknown(unknown);
            self.values["class"] = Value{text};
            result = Value{Empty{}};
            return true;
        }
        if (member == "close" || member == "delete") {
            if (self.embedded != ui::kNoWindow) {
                runtime(in).host->destroy_window(self.embedded);
                self.embedded = ui::kNoWindow;
            }
            self.inner = Value{Nothing{}};
            result = Value{Empty{}};
            return true;
        }
        if (member == "doverb" || member == "update" || member == "copy" ||
            member == "paste" || member == "fetchverbs") {
            result = Value{Empty{}};  // there is no server UI to drive
            return true;
        }
        return false;
    }

    // The UserControl a host holds; null for any other control.
    [[nodiscard]] static std::shared_ptr<InstanceData> hosted_instance(
        const ControlObject& host) {
        if (!host.is_user_control_host()) {
            return nullptr;
        }
        const auto* held = std::get_if<ObjectInstance>(&host.inner);
        return held != nullptr ? held->data : nullptr;
    }

    // A built-in class goes by `name` unless the project has a class of that
    // name: then by `reserved`.
    [[nodiscard]] static std::string built_in_class(const Interpreter& in,
                                                    const char* reserved,
                                                    const char* name) {
        return in.class_definitions_.contains(reserved) ? reserved : name;
    }

    // The hosts of UserControls on a form, in creation order.
    [[nodiscard]] static std::vector<std::shared_ptr<InstanceData>>
    user_control_hosts(InstanceData& form) {
        std::vector<ControlObject*> found;
        for_each_control(form, [&](ControlObject& item) {
            if (hosted_instance(item) != nullptr) {
                found.push_back(&item);
            }
        });
        std::sort(found.begin(), found.end(),
                  [](const ControlObject* a, const ControlObject* b) {
                      return a->order != b->order ? a->order < b->order
                                                  : a->index < b->index;
                  });
        std::vector<std::shared_ptr<InstanceData>> hosts;
        for (const ControlObject* item : found) {
            if (auto self = item->self.lock()) {
                hosts.push_back(std::move(self));
            }
        }
        return hosts;
    }

    // Raises an event of the UserControl a host holds.
    [[nodiscard]] static bool raise_hosted(Interpreter& in,
                                           const ControlObject& host,
                                           const std::string& event) {
        const auto uc = hosted_instance(host);
        std::vector<Value> none;
        return uc == nullptr || raise(in, *uc, "", -1, event, none, in.offset_);
    }

    // Fills the Ambient object of a UserControl from its container.
    static void fill_ambient(const ControlObject& control);

    // A container value changed: AmbientChanged of every hosted UserControl
    // (measured from VB6: corpus 266).
    [[nodiscard]] static bool notify_ambient(Interpreter& in,
                                             InstanceData& form,
                                             const std::string& property) {
        for (const auto& entry : user_control_hosts(form)) {
            const ControlObject* host = control_of(*entry);
            if (host != nullptr && !notify_host(in, *host, property)) {
                return false;
            }
        }
        return true;
    }

    // The same for one UserControl.
    [[nodiscard]] static bool notify_host(Interpreter& in,
                                          const ControlObject& host,
                                          const std::string& property) {
        const auto uc = hosted_instance(host);
        if (uc == nullptr) {
            return true;  // an earlier handler removed it
        }
        fill_ambient(*control_of(*uc));
        std::vector<Value> arguments{Value{property}};
        return raise(in, *uc, "", -1, "ambientchanged", arguments, in.offset_);
    }

    // The same for a container value of `surface`, when that is a displayed
    // form or UserControl.
    [[nodiscard]] static bool notify_ambient_of(Interpreter& in,
                                                const ControlObject& surface,
                                                const std::string& property) {
        const auto form = surface.is_form ? surface.form.lock() : nullptr;
        return form == nullptr || surface.window == ui::kNoWindow ||
               notify_ambient(in, *form, property);
    }

    // Why a UserControl comes to be: from the form file (ReadProperties), by
    // Controls.Add (InitProperties), or as a new element of a control array
    // (ReadProperties of what the first element's WriteProperties kept).
    enum class UserControlOrigin { kFormFile, kAdded, kElement };

    // The UserControl of a host, and what ties the two together; null (with an
    // error raised) when it cannot be made.
    [[nodiscard]] static std::shared_ptr<InstanceData> make_hosted(
        Interpreter& in, InstanceData& form, ControlObject& host) {
        auto made = in.instantiate_class(host.usercontrol_class, in.offset_);
        if (!made.has_value()) {
            return nullptr;
        }
        const auto* held = std::get_if<ObjectInstance>(&*made);
        ControlObject* control = held != nullptr && held->data != nullptr
                                     ? control_of(*held->data)
                                     : nullptr;
        if (control == nullptr || control->class_key != "usercontrol") {
            static_cast<void>(in.raise_runtime(
                429, "ActiveX component can't create object: " + host.name,
                in.offset_));
            return nullptr;
        }
        host.inner = *made;
        control->extender = control_value(form, host);
        control->loaded = true;
        for (const char* key : {"width", "height"}) {
            if (!host.values.contains(key) && control->values.contains(key)) {
                // Added without a size: the one it was designed with, or
                // that its Initialize gave it.
                host.values[key] = control->values[key];
            }
        }
        return held->data;
    }

    // Creates the UserControl a form hosts: its own constituent controls in a
    // child window, the events of its creation in VB6's order, and the event
    // link to the form.
    [[nodiscard]] static bool attach_user_control(
        Interpreter& in, InstanceData& form, ControlObject& form_object,
        ControlObject& host,
        const UserControlOrigin origin = UserControlOrigin::kFormFile,
        const ControlObject* first = nullptr) {
        Value bag{Nothing{}};
        const std::string bag_class =
            built_in_class(in, "wfcpropertybag", "propertybag");
        if (in.class_definitions_.contains(bag_class)) {
            auto made = in.instantiate_class(bag_class, in.offset_);
            if (!made.has_value()) {
                return false;
            }
            bag = std::move(*made);
        }
        const bool has_bag = std::holds_alternative<ObjectInstance>(bag);
        if (has_bag && first != nullptr) {
            const auto source = hosted_instance(*first);
            std::vector<Value> arguments{bag};
            if (source != nullptr &&
                !raise(in, *source, "", -1, "writeproperties", arguments,
                       in.offset_)) {
                return false;
            }
        }
        const auto uc = make_hosted(in, form, host);
        if (uc == nullptr) {
            return false;
        }
        ControlObject* control = control_of(*uc);
        if (!create_windows(in, *uc, *control,
                            parent_window(form, form_object, host))) {
            return false;
        }
        host.window = control->window;
        mirror_all(in, host);
        if (origin == UserControlOrigin::kAdded) {
            const bool ready = raise_hosted(in, host, "initproperties") &&
                               first_resize(in, host);
            host.events_live = true;
            return ready;
        }
        if (has_bag && origin == UserControlOrigin::kFormFile) {
            // The properties the form file holds for the control.
            for (const auto& [key, value] : host.design) {
                if (key.empty() || key.front() == '_' ||
                    !activex_forwards(host, key)) {
                    continue;
                }
                std::vector<Value> call{bag,
                                        Value{std::string{"WriteProperty"}},
                                        Value{Integer{1}}, Value{key}, value};
                if (!in.evaluate_misc_function("callbyname", call, in.offset_)
                         .has_value()) {
                    return false;
                }
            }
        }
        if (origin == UserControlOrigin::kFormFile && !control->sized) {
            // Without a size until it is in place.
            static_cast<void>(take_size(*control, 0.0, 0.0));
        }
        std::vector<Value> arguments{bag};
        const bool ready = (!has_bag || raise(in, *uc, "", -1, "readproperties",
                                              arguments, in.offset_)) &&
                           first_resize(in, host);
        host.events_live = true;
        return ready;
    }

    // `RaiseEvent` in a UserControl: the handler of the form that holds it.
    // VB6 drops what a control raises while it is loaded or unloaded.
    [[nodiscard]] static bool raise_from_user_control(
        Interpreter& in, InstanceData& uc, const std::string& event,
        const std::vector<CallArgument>& arguments, const std::size_t offset) {
        const ControlObject* control = control_of(uc);
        const ControlObject* host =
            control != nullptr && control->class_key == "usercontrol"
                ? control_of(control->extender)
                : nullptr;
        if (host == nullptr || !host->events_live) {
            return true;
        }
        std::vector<std::string> names;
        const auto definition = in.class_definitions_.find(uc.class_name);
        if (definition != in.class_definitions_.end() && has_listener(*host)) {
            for (auto& declared : declared_events(definition->second.source)) {
                if (lower_text(declared.front()) == event) {
                    names = std::move(declared);
                }
            }
        }
        return raise_from_host(in, *host, event, names, arguments, offset);
    }

    // Whether a `WithEvents` variable holds an extender.
    [[nodiscard]] static bool has_listener(const ControlObject& host) {
        const auto self = host.self.lock();
        return self != nullptr &&
               (!self->event_sinks.empty() || self->external_sink);
    }

    // An event of the control inside an extender: the handler of the form,
    // then ObjectEvent of the variables that hold the extender. `names`: the
    // event and its parameters as they were declared.
    [[nodiscard]] static bool raise_from_host(
        Interpreter& in, const ControlObject& host, const std::string& event,
        const std::vector<std::string>& names,
        const std::vector<CallArgument>& arguments, const std::size_t offset) {
        const auto form = host.form.lock();
        const auto self = host.self.lock();
        if (form == nullptr || self == nullptr) {
            return true;
        }
        std::vector<Value> values;
        for (const auto& argument : arguments) {
            values.push_back(argument.value);
        }
        // `raise` tells the ObjectEvent of the controls WFC provides.
        if (!raise(in, *form, host.name, host.index, event, values, offset) ||
            (host.comctl == nullptr &&
             !object_event(in, *self, event, names, values, offset))) {
            return false;
        }
        for (std::size_t i = 0; i < arguments.size(); ++i) {
            if (arguments[i].byref_target != nullptr) {
                *arguments[i].byref_target = values[i];
            }
        }
        return true;
    }

    // ObjectEvent(Info As EventInfo) of VBControlExtender (REQ-0293). What
    // the handler stores in the parameters goes back to `values`.
    [[nodiscard]] static bool object_event(
        Interpreter& in, InstanceData& extender, const std::string& event,
        const std::vector<std::string>& names, std::vector<Value>& values,
        const std::size_t offset) {
        const ControlObject* host = control_of(extender);
        if (host == nullptr || !has_listener(*host) ||
            !in.class_definitions_.contains("eventinfo")) {
            return true;
        }
        // A compiled handler takes an object of its own class.
        std::optional<Value> info{Value{Nothing{}}};
        auto* const hooks = current_program().hooks;
        if (hooks == nullptr || !hooks->make("eventinfo", *info)) {
            info = in.instantiate_class("eventinfo", offset);
        }
        if (!info.has_value()) {
            return false;
        }
        const auto call = [&](const Value& object, const char* member,
                              const Integer kind, std::vector<Value> rest) {
            std::vector<Value> list{object, Value{std::string{member}},
                                    Value{kind}};
            list.insert(list.end(), rest.begin(), rest.end());
            return in.evaluate_misc_function("callbyname", list, offset);
        };
        const auto items = call(*info, "EventParameters", 2, {});
        if (!items.has_value() ||
            !call(*info, "WfcSet", 1,
                  {Value{names.empty() ? event : names.front()}})
                 .has_value()) {
            return false;
        }
        for (std::size_t i = 0; i < values.size(); ++i) {
            const std::string name =
                i + 1U < names.size() ? names[i + 1U] : std::string{};
            if (!call(*items, "WfcAdd", 1, {Value{name}, values[i]})
                     .has_value()) {
                return false;
            }
        }
        std::vector<CallArgument> argument{
            CallArgument{*info, nullptr, false, {}}};
        if (!in.dispatch_event_to_sinks(extender, "objectevent", argument,
                                        offset)) {
            return false;
        }
        for (std::size_t i = 0; i < values.size(); ++i) {
            const auto item =
                call(*items, "Item", 2, {Value{static_cast<Integer>(i)}});
            auto now =
                item.has_value() ? call(*item, "Value", 2, {}) : std::nullopt;
            if (!now.has_value()) {
                return false;
            }
            values[i] = std::move(*now);
        }
        return true;
    }

    // AsyncRead of a UserControl. A local file is there at once: VB6 raises
    // the events inside the call (measured: corpus 271).
    static void async_read(Interpreter& in, ControlObject& control,
                           InstanceData& uc, const std::string& target,
                           const Integer kind, const std::string& property,
                           NativeFailure& failure) {
        const std::string key = lower_text(property);
        std::string path = target;
        const std::string scheme = lower_text(target.substr(0, 8));
        if (scheme.rfind("file:", 0) == 0) {
#ifdef _WIN32
            path = target.substr(scheme == "file:///" ? 8U : 7U);
#else
            path = target.substr(7U);
#endif
            for (auto at = path.find("%20"); at != std::string::npos;
                 at = path.find("%20")) {
                path.replace(at, 3U, " ");
            }
#ifdef _WIN32
            std::replace(path.begin(), path.end(), '/', '\\');
#endif
        }
        Value object{Nothing{}};
        if (in.class_definitions_.contains("asyncproperty")) {
            auto made = in.instantiate_class("asyncproperty", in.offset_);
            if (!made.has_value()) {
                failure = reported();
                return;
            }
            object = std::move(*made);
        }
        const auto* held = std::get_if<ObjectInstance>(&object);
        const auto set = [&](const char* field, Value value) {
            if (held != nullptr) {
                held->data->fields.variables[field] = std::move(value);
            }
        };
        set("mpropertyname", Value{property});
        set("mtarget", Value{target});
        set("masynctype", Value{kind});
        set("mfile", Value{path});
        control.async_reads[key] = false;
        // False: a handler failed or cancelled the read.
        const auto report = [&](const char* event, const Integer code,
                                const Integer read, const Integer size,
                                const std::string& status) {
            set("mstatuscode", Value{code});
            set("mbytesread", Value{read});
            set("mbytesmax", Value{size});
            set("mstatus", Value{status});
            std::vector<Value> arguments{object};
            if (!raise(in, uc, "", -1, event, arguments, in.offset_)) {
                failure = reported();
                return false;
            }
            const auto still = control.async_reads.find(key);
            return still != control.async_reads.end() && !still->second;
        };
        const auto run = [&]() {
            if (!report("asyncreadprogress", 11, 0, 0, "")) {
                return;
            }
            std::error_code missing;
            const auto bytes =
                std::filesystem::file_size(host_path(path), missing);
            if (missing) {
                failure = NativeFailure{53, "File not found"};
                return;
            }
            const auto size = static_cast<Integer>(bytes);
            if (!report("asyncreadprogress", 13, 0, 0, mime_type(path)) ||
                !report("asyncreadprogress", 14, 0, size, path)) {
                return;
            }
            if (kind == 1) {
                // The program gets a copy of its own.
                static int copies = 0;
                const auto copy =
                    std::filesystem::temp_directory_path(missing) /
                    ("wfc" +
                     std::to_string(std::chrono::steady_clock::now()
                                        .time_since_epoch()
                                        .count()) +
                     std::to_string(++copies) +
                     std::filesystem::path(path).extension().string());
                std::filesystem::copy_file(host_path(path), copy, missing);
                if (missing) {
                    failure = NativeFailure{75, "Path/File access error"};
                    return;
                }
                set("mfile", Value{copy.string()});
            } else if (held != nullptr) {
                set("mbytesmax", Value{size});
                std::vector<Value> load{object, Value{std::string{"WfcLoad"}},
                                        Value{Integer{1}}};
                if (!in.evaluate_misc_function("callbyname", load, in.offset_)
                         .has_value()) {
                    failure = reported();
                    return;
                }
            }
            if (report("asyncreadprogress", 6, size, size, "file://" + path)) {
                static_cast<void>(report("asyncreadcomplete", 6, size, size,
                                         "file://" + path));
            }
        };
        run();
        control.async_reads.erase(key);
    }

    // The type of a file's data, by its extension.
    [[nodiscard]] static std::string mime_type(const std::string& path) {
        static const std::map<std::string, std::string> types = {
            {".txt", "text/plain"}, {".htm", "text/html"},
            {".html", "text/html"}, {".xml", "text/xml"},
            {".bmp", "image/bmp"},  {".gif", "image/gif"},
            {".jpg", "image/jpeg"}, {".jpeg", "image/jpeg"},
            {".png", "image/png"},  {".ico", "image/x-icon"}};
        const auto found = types.find(
            lower_text(std::filesystem::path(path).extension().string()));
        return found != types.end() ? found->second
                                    : "application/octet-stream";
    }

    // Creates the UserControl of a control added to a loaded form, with its
    // window; false (with an error raised) when its code failed.
    [[nodiscard]] static bool add_user_control(Interpreter& in,
                                               InstanceData& form,
                                               ControlObject& host,
                                               const UserControlOrigin origin,
                                               const ControlObject* first) {
        ControlObject* form_object = control_of(form);
        return form_object == nullptr ||
               attach_user_control(in, form, *form_object, host, origin, first);
    }

    // Show of a visible UserControl that has not had it yet.
    [[nodiscard]] static bool show_user_control(Interpreter& in,
                                                ControlObject& host) {
        if (host.control_shown || host.window == ui::kNoWindow ||
            !flag_of(host, "visible")) {
            return true;
        }
        host.control_shown = true;
        return raise_hosted(in, host, "show");
    }

    // The first display of a form shows its UserControls, after Resize.
    [[nodiscard]] static bool show_user_controls(Interpreter& in,
                                                 InstanceData& form) {
        for (const auto& entry : user_control_hosts(form)) {
            ControlObject* host = control_of(*entry);
            if (host != nullptr && !show_user_control(in, *host)) {
                return false;
            }
        }
        return true;
    }

    // Visible changed on a form that is displayed: Hide at once, Show when
    // the program returns to the event loop.
    [[nodiscard]] static bool user_control_visible(Interpreter& in,
                                                   ControlObject& host) {
        if (!flag_of(host, "visible")) {
            if (!host.control_shown) {
                return true;
            }
            host.control_shown = false;
            return raise_hosted(in, host, "hide");
        }
        const auto form = host.form.lock();
        const ControlObject* owner =
            form != nullptr ? control_of(*form) : nullptr;
        if (!host.control_shown && owner != nullptr && owner->activated) {
            runtime(in).pending_shows.push_back(host.self);
        }
        return true;
    }

    // Raises the Shows user_control_visible queued.
    [[nodiscard]] static bool flush_shows(Interpreter& in) {
        auto& pending = runtime(in).pending_shows;
        while (!pending.empty()) {
            const auto entry = pending.front().lock();
            pending.erase(pending.begin());
            ControlObject* host =
                entry != nullptr ? control_of(*entry) : nullptr;
            if (host != nullptr && !show_user_control(in, *host)) {
                return false;
            }
        }
        return true;
    }

    // A hosted UserControl goes away: Hide when it was shown, Terminate
    // (without its site), and the windows and bindings of its own controls.
    static void release_user_control(Interpreter& in, ControlObject& host) {
        const auto uc = hosted_instance(host);
        if (uc == nullptr) {
            return;
        }
        if (host.control_shown) {
            host.control_shown = false;
            static_cast<void>(raise_hosted(in, host, "hide"));
        }
        host.inner = Value{Nothing{}};
        for (const auto& entry : user_control_hosts(*uc)) {
            if (ControlObject* nested = control_of(*entry)) {
                release_user_control(in, *nested);
            }
        }
        ControlObject* control = control_of(*uc);
        if (control != nullptr) {
            control->extender = Value{Nothing{}};
        }
        std::vector<Value> none;
        static_cast<void>(
            raise(in, *uc, "", -1, "terminate", none, in.offset_));
        std::erase_if(runtime(in).bindings, [&](const auto& entry) {
            return entry.second.form.lock() == uc;
        });
        if (control != nullptr) {
            control->loaded = false;
            control->window = ui::kNoWindow;
        }
    }

    // Unloads the UserControls a form hosts.
    static void terminate_user_controls(Interpreter& in, InstanceData& form) {
        for (const auto& entry : user_control_hosts(form)) {
            if (ControlObject* host = control_of(*entry)) {
                host->events_live = false;
                release_user_control(in, *host);
            }
        }
    }

    // Whole twips to whole pixels, as a UserControl keeps its size.
    [[nodiscard]] static double whole_pixels(const double twips) {
        return std::floor(std::nearbyint(twips) / 15.0 + 0.5) * 15.0;
    }

    // Gives a UserControl a size of whole pixels; true when it is a new one.
    [[nodiscard]] static bool take_size(ControlObject& control,
                                        const double width,
                                        const double height) {
        const bool changed = number_of(control, "width") != width ||
                             number_of(control, "height") != height;
        control.values["width"] = Value{static_cast<float>(width)};
        control.values["height"] = Value{static_cast<float>(height)};
        return changed;
    }

    // Raises the Resize of a UserControl; its host is null when it is not on
    // a container.
    [[nodiscard]] static bool user_control_resized(Interpreter& in,
                                                   ControlObject& control,
                                                   ControlObject* host) {
        const auto uc = control.form.lock();
        if (uc == nullptr) {
            return true;
        }
        control.sized = true;
        const auto keep = host != nullptr ? host->self.lock()
                                          : std::shared_ptr<InstanceData>{};
        const bool outer =
            host != nullptr && std::exchange(host->resizing, true);
        std::vector<Value> none;
        const bool done = raise(in, *uc, "", -1, "resize", none, in.offset_);
        if (host != nullptr) {
            host->resizing = outer;
        }
        return done;
    }

    // A hosting extender changed size: the UserControl follows.
    [[nodiscard]] static bool resize_user_control(Interpreter& in,
                                                  ControlObject& host) {
        const auto uc = hosted_instance(host);
        ControlObject* control = uc != nullptr ? control_of(*uc) : nullptr;
        return control == nullptr ||
               !take_size(*control, whole_pixels(number_of(host, "width")),
                          whole_pixels(number_of(host, "height"))) ||
               user_control_resized(in, *control, &host);
    }

    // The UserControl is on its container and gets the size it has there. It
    // has a Resize then, unless one in Initialize told it that size.
    [[nodiscard]] static bool first_resize(Interpreter& in,
                                           ControlObject& host) {
        const auto uc = hosted_instance(host);
        ControlObject* control = uc != nullptr ? control_of(*uc) : nullptr;
        if (control == nullptr) {
            return true;
        }
        const bool changed =
            take_size(*control, whole_pixels(number_of(host, "width")),
                      whole_pixels(number_of(host, "height")));
        return (!changed && control->sized) ||
               user_control_resized(in, *control, &host);
    }

    // `Size`, `Width = x` and `Height = x` in a UserControl: its extender gets
    // the size too, before the Resize; one set by a Resize handler reaches
    // the extender after the Resize it raises itself.
    [[nodiscard]] static bool size_user_control(Interpreter& in,
                                                ControlObject& control,
                                                const double width,
                                                const double height) {
        const double wide = whole_pixels(width);
        const double high = whole_pixels(height);
        if (!take_size(control, wide, high)) {
            return true;
        }
        ControlObject* host = control_of(control.extender);
        const auto keep = host != nullptr ? host->self.lock()
                                          : std::shared_ptr<InstanceData>{};
        const auto follow = [&] {
            if (host != nullptr && hosted_instance(*host) != nullptr) {
                host->values["width"] = control.values["width"];
                host->values["height"] = control.values["height"];
                if (host->window != ui::kNoWindow) {
                    mirror_all(in, *host);
                }
                auto& state = runtime(in);
                if (const auto uc = control.form.lock();
                    state.sites.contains(uc.get())) {
                    state.control_events->resized(*uc, wide, high);
                }
            }
        };
        const bool nested = host != nullptr && host->resizing;
        if (!nested) {
            follow();
        }
        const bool done = user_control_resized(in, control, host);
        if (nested) {
            follow();
        }
        return done;
    }

    // Creates the control a site hosts and wires its events and design-time
    // properties; false (with an error raised) when it cannot be created.
    [[nodiscard]] static bool attach_activex(Interpreter& in,
                                             ControlObject& control) {
        void* unknown = runtime(in).host->activex_object(control.window);
        if (unknown == nullptr) {
            static_cast<void>(in.raise_runtime(
                429, "ActiveX component can't create object: " + control.name,
                in.offset_));
            return false;
        }
        control.inner = in.com_wrap_unknown(unknown);  // takes the reference
        const auto* held = std::get_if<ObjectInstance>(&control.inner);
        if (held == nullptr || held->data == nullptr) {
            static_cast<void>(in.raise_runtime(
                429, "ActiveX component can't create object: " + control.name,
                in.offset_));
            return false;
        }
        // Events reach `Name_Event` handlers of the form.
        held->data->event_site = control.self;
        static_cast<void>(in.com_connect_events(*held->data));
        // Design-time properties the extender does not own go to the control.
        for (const auto& [key, value] : control.design) {
            if (key.empty() || key.front() == '_' ||
                !activex_forwards(control, key)) {
                continue;
            }
            std::vector<CallArgument> none;
            if (!in.com_put_member(*held->data, key, none, value, in.offset_)) {
                in.clear_error_for_retry();  // an unsupported property
            }
        }
        return true;
    }

    // The control goes with its window, even when the program still has the
    // extender.
    static void release_activex(ControlObject& control) {
        if (control.is_activex()) {
            control.inner = Value{Nothing{}};
        }
    }

    [[nodiscard]] static std::string render_value(const Value& value) {
        return Interpreter::render(value);
    }
    [[nodiscard]] static bool notify_sinks(
        Interpreter& in, InstanceData& source, const std::string& event,
        const std::vector<CallArgument>& arguments) {
        return in.dispatch_event_to_sinks(source, event, arguments, in.offset_);
    }
    [[nodiscard]] static bool controls_edit(
        Interpreter& in, const std::shared_ptr<InstanceData>& form,
        const std::string& member, std::vector<CallArgument>& arguments,
        Value& result, NativeFailure& failure);
    [[nodiscard]] static bool array_element(Interpreter& in,
                                            ControlArray& array, long index,
                                            bool unload, std::size_t offset);
    [[nodiscard]] static bool form_member(Interpreter& in, ControlObject& self,
                                          const std::string& member,
                                          Value& result);

    [[nodiscard]] static bool resolve(Interpreter& in, Value& value) {
        return in.resolve_default_value(value, in.offset_);
    }

    static NativeFailure reported() {
        return NativeFailure{kErrorAlreadyReported, {}};
    }

    // Calls `visit` for every control object of the form (arrays expanded).
    template <typename Visit>
    static void for_each_control(InstanceData& form, Visit&& visit) {
        for (auto& [name, value] : form.fields.variables) {
            if (auto* object = control_of(value)) {
                if (!object->is_form) {
                    visit(*object);
                }
            } else if (const auto* holder = std::get_if<ObjectInstance>(&value);
                       holder != nullptr && holder->data != nullptr) {
                if (auto* array = dynamic_cast<ControlArray*>(
                        holder->data->native.get())) {
                    for (auto& [position, element] : array->elements) {
                        if (auto* member = control_of(element)) {
                            visit(*member);
                        }
                    }
                }
            }
        }
    }

    // Pushes the list items and selection to the host.
    // A ListBox with check boxes (Style = 1): its checks are Selected,
    // apart from ListIndex, as with MultiSelect.
    [[nodiscard]] static bool checked_list(const ControlObject& list) {
        return list.class_key == "listbox" && number_of(list, "style") == 1.0;
    }

    // Checks or clears item `at` of a check-box list, as VB6 does (measured,
    // REQ-0122): the item becomes current, then ItemCheck, then (from code)
    // Click. Nothing happens when the check does not change.
    [[nodiscard]] static bool set_check(Interpreter& in, ControlObject& list,
                                        const std::size_t at, const bool value,
                                        const bool from_code) {
        if (at >= list.chosen.size() || list.chosen[at] == value) {
            return true;
        }
        list.chosen[at] = value;
        list.list_index = static_cast<long>(at);
        sync_list(in, list);
        if (!raise_table_event(in, list, "ItemCheck",
                               {ui::EventArgument{static_cast<long>(at)}},
                               in.offset_)) {
            return false;
        }
        return !from_code ||
               raise_table_event(in, list, "Click", {}, in.offset_);
    }

    static void sync_list(Interpreter& in, ControlObject& list) {
        if (list.window == ui::kNoWindow) {
            return;
        }
        auto& host = *runtime(in).host;
        host.set_items(list.window,
                       list.display.empty() ? list.items : list.display);
        host.set_selection(list.window, list.list_index);
        if (checked_list(list)) {
            host.set_list_checks(list.window, list.chosen);
        }
        if (list.class_key == "combobox") {
            // Resetting the items clears a combo box's edit text.
            const auto text = list.values.find("text");
            if (text != list.values.end() &&
                std::holds_alternative<std::string>(text->second)) {
                host.set_text(list.window, std::get<std::string>(text->second));
            }
        }
    }

    [[nodiscard]] static std::string item_text(const ControlObject& list) {
        if (list.list_index >= 0 &&
            static_cast<std::size_t>(list.list_index) < list.items.size()) {
            return list.items[static_cast<std::size_t>(list.list_index)];
        }
        return {};
    }

    // The text of a combo box is that of its current item, without Change.
    static void show_item_text(Interpreter& in, ControlObject& combo) {
        combo.values["text"] = Value{item_text(combo)};
        combo.values["selstart"] = Value{Integer{0}};
        combo.values["sellength"] = Value{Integer{0}};
        sync_list(in, combo);
    }

    // Moves the selection (from code or from the user), mirroring the text
    // of a combo box and raising Click.
    [[nodiscard]] static bool select_item(Interpreter& in, ControlObject& list,
                                          const long index,
                                          const bool raise_events) {
        const long previous = list.list_index;
        list.list_index = index;
        if (index >= 0 && static_cast<std::size_t>(index) < list.items.size()) {
            if (list.class_key == "filelistbox") {
                list.values["filename"] =
                    Value{list.items[static_cast<std::size_t>(index)]};
            } else if (list.class_key == "drivelistbox" && index != previous) {
                list.values["drive"] =
                    Value{list.items[static_cast<std::size_t>(index)]};
                sync_list(in, list);
                if (raise_events) {
                    return raise_table_event(in, list, "Change", {},
                                             in.offset_);
                }
            }
        }
        if (list.class_key == "combobox") {
            show_item_text(in, list);
        } else {
            sync_list(in, list);
        }
        return !raise_events || index == previous ||
               raise_table_event(in, list, "Click", {}, in.offset_);
    }

    // List members of get(); false when `member` is not a list member.
    [[nodiscard]] static bool list_get(Interpreter& in, ControlObject& self,
                                       const std::string& member,
                                       std::vector<CallArgument>& arguments,
                                       Value& result, NativeFailure& failure) {
        const auto indexed = [&](const auto& fetch) {
            const auto position = arguments.size() == 1U
                                      ? subscript_of(arguments[0].value)
                                      : std::nullopt;
            if (!position.has_value() || *position < 0 ||
                static_cast<std::size_t>(*position) >= self.items.size()) {
                failure = NativeFailure{381, "Invalid property array index"};
                return true;
            }
            result = fetch(static_cast<std::size_t>(*position));
            return true;
        };
        if (member == "listcount") {
            result = Value{static_cast<Int16>(
                static_cast<long>(self.items.size()) - self.list_base)};
            return true;
        }
        if (member == "listindex") {
            result =
                Value{static_cast<Int16>(self.list_index - self.list_base)};
            return true;
        }
        if (member == "newindex") {
            result = Value{static_cast<Int16>(self.new_index)};
            return true;
        }
        if (member == "list") {
            // Outside the list there is no text, and no error.
            const auto at = arguments.size() == 1U
                                ? subscript_of(arguments[0].value)
                                : std::nullopt;
            if (!at.has_value()) {
                failure = NativeFailure{381, "Invalid property array index"};
                return true;
            }
            const long index = static_cast<long>(*at) + self.list_base;
            result = index >= 0 &&
                             static_cast<std::size_t>(index) < self.items.size()
                         ? Value{self.items[static_cast<std::size_t>(index)]}
                         : Value{std::string{}};
            return true;
        }
        if (member == "itemdata") {
            return indexed([&](const std::size_t at) {
                return Value{static_cast<Integer>(self.item_data[at])};
            });
        }
        if (member == "selected") {
            return indexed([&](const std::size_t at) {
                const bool picked =
                    flag_of(self, "multiselect") || checked_list(self)
                        ? self.chosen[at] != false
                        : static_cast<long>(at) == self.list_index;
                return Value{picked};
            });
        }
        if (member == "selcount") {
            long count = 0;
            for (std::size_t i = 0; i < self.items.size(); ++i) {
                count += self.chosen[i] ? 1 : 0;
            }
            result = Value{static_cast<Int16>(
                flag_of(self, "multiselect") || checked_list(self)
                    ? count
                    : (self.list_index >= 0 ? 1 : 0))};
            return true;
        }
        if (member == "text" && self.class_key == "listbox") {
            result = Value{item_text(self)};
            return true;
        }
        if (member == "topindex") {
            const auto shown = self.window == ui::kNoWindow
                                   ? std::nullopt
                                   : runtime(in).host->top_index(self.window);
            result = Value{static_cast<Int16>(shown.value_or(self.top_index))};
            return true;
        }
        return false;
    }

    // List members of put(); false when `member` is not a list member.
    [[nodiscard]] static bool list_put(Interpreter& in, ControlObject& self,
                                       const std::string& member,
                                       std::vector<CallArgument>& arguments,
                                       const Value& value,
                                       NativeFailure& failure) {
        const auto position = [&]() -> std::optional<std::size_t> {
            const auto at = arguments.size() == 1U
                                ? subscript_of(arguments[0].value)
                                : std::nullopt;
            if (!at.has_value() || *at < 0 ||
                static_cast<std::size_t>(*at) >= self.items.size()) {
                failure = NativeFailure{381, "Invalid property array index"};
                return std::nullopt;
            }
            return static_cast<std::size_t>(*at);
        };
        if (member == "listindex") {
            const auto wanted = subscript_of(value);
            if (!wanted.has_value()) {
                failure = NativeFailure{13, "Type mismatch"};
                return true;
            }
            const long index = static_cast<long>(*wanted) + self.list_base;
            if (index < (self.list_base > 0 ? 0 : -1) ||
                index >= static_cast<long>(self.items.size())) {
                failure =
                    self.class_key == "listbox" || self.class_key == "combobox"
                        ? NativeFailure{380, "Invalid property value"}
                        : NativeFailure{381, "Invalid property array index"};
                return true;
            }
            if (!select_item(in, self, index, true)) {
                failure = reported();
            }
            return true;
        }
        if (member == "topindex") {
            // The first visible item; the window stops at a full page.
            const auto wanted = subscript_of(value);
            if (!wanted.has_value()) {
                failure = NativeFailure{13, "Type mismatch"};
                return true;
            }
            if (self.class_key == "drivelistbox" && *wanted >= 0) {
                return true;  // accepted, and the list does not move
            }
            const bool nothing = self.items.empty() && *wanted == 0 &&
                                 self.class_key != "combobox";
            if (!nothing && (*wanted < 0 || static_cast<std::size_t>(*wanted) >=
                                                self.items.size())) {
                failure = NativeFailure{380, "Invalid property value"};
                return true;
            }
            self.top_index = static_cast<long>(*wanted);
            if (self.window != ui::kNoWindow) {
                runtime(in).host->set_top_index(self.window, self.top_index);
            }
            return true;
        }
        if (member == "list") {
            if (arguments.size() == 1U &&
                subscript_of(arguments[0].value) == -1L) {
                return true;  // ignored, as in VB6
            }
            if (const auto at = position()) {
                self.items[*at] = text_of(value);
                if (self.class_key == "combobox" &&
                    self.list_index == static_cast<long>(*at)) {
                    show_item_text(in, self);
                }
                sync_list(in, self);
            }
            return true;
        }
        if (member == "itemdata") {
            if (const auto at = position()) {
                self.item_data[*at] = subscript_of(value).value_or(0);
            }
            return true;
        }
        if (member == "selected" && checked_list(self)) {
            if (const auto at = position()) {
                const bool wanted = std::get_if<bool>(&value) != nullptr
                                        ? std::get<bool>(value)
                                        : as_double(value) != 0.0;
                if (!set_check(in, self, *at, wanted, true)) {
                    failure = reported();
                }
            }
            return true;
        }
        if (member == "selected") {
            if (const auto at = position()) {
                self.chosen[*at] = std::get_if<bool>(&value) != nullptr
                                       ? std::get<bool>(value)
                                       : as_double(value) != 0.0;
                if (!flag_of(self, "multiselect") && self.chosen[*at]) {
                    if (!select_item(in, self, static_cast<long>(*at), true)) {
                        failure = reported();
                    }
                }
            }
            return true;
        }
        if (member == "text" && self.class_key == "combobox" &&
            number_of(self, "style") == 2.0) {
            // A list without an edit box takes only the text of an item.
            const std::string wanted = lower_text(Interpreter::render(value));
            for (std::size_t i = 0; i < self.items.size(); ++i) {
                if (lower_text(self.items[i]) == wanted) {
                    self.list_index = -1;  // Click comes for the same item too
                    if (!select_item(in, self, static_cast<long>(i), true)) {
                        failure = reported();
                    }
                    return true;
                }
            }
            failure = NativeFailure{383, "'Text' property is read-only"};
            return true;
        }
        if (member == "text" && self.class_key == "listbox") {
            // Setting the text selects the item that has it; with none,
            // nothing changes.
            const std::string wanted = Interpreter::render(value);
            for (std::size_t i = 0; i < self.items.size(); ++i) {
                if (lower_text(self.items[i]) == lower_text(wanted)) {
                    if (!select_item(in, self, static_cast<long>(i), true)) {
                        failure = reported();
                    }
                    break;
                }
            }
            return true;
        }
        if (member == "newindex" || member == "listcount" ||
            member == "selcount") {
            failure = NativeFailure{383, "Property is read-only"};
            return true;
        }
        return false;
    }

    // AddItem, RemoveItem and Clear.
    [[nodiscard]] static bool list_method(Interpreter& in, ControlObject& self,
                                          const std::string& member,
                                          std::vector<CallArgument>& arguments,
                                          NativeFailure& failure) {
        if (member == "additem") {
            if (arguments.empty() || arguments.size() > 2U) {
                failure = NativeFailure{450,
                                        "Wrong number of arguments or "
                                        "invalid property assignment"};
                return true;
            }
            std::size_t at = self.items.size();
            const std::string text = text_of(arguments[0].value);
            if (arguments.size() == 2U && !arguments[1].omitted) {
                const auto wanted = whole_value(arguments[1].value);
                if (!wanted.has_value() || *wanted < 0 ||
                    static_cast<std::size_t>(*wanted) > self.items.size()) {
                    failure = NativeFailure{381,
                                            "Invalid property array "
                                            "index"};
                    return true;
                }
                at = static_cast<std::size_t>(*wanted);
            } else if (flag_of(self, "sorted")) {
                at = 0;
                while (at < self.items.size() &&
                       lower_text(self.items[at]) <= lower_text(text)) {
                    ++at;
                }
            }
            self.items.insert(self.items.begin() + static_cast<long>(at), text);
            self.item_data.insert(
                self.item_data.begin() + static_cast<long>(at), 0L);
            self.chosen.insert(self.chosen.begin() + static_cast<long>(at),
                               false);
            if (self.list_index >= static_cast<long>(at)) {
                ++self.list_index;
            }
            if (self.list_index < 0 && checked_list(self)) {
                self.list_index = 0;  // a check-box list has a current item
            }
            self.new_index = static_cast<long>(at);
            sync_list(in, self);
            return true;
        }
        if (member == "removeitem") {
            const auto wanted = arguments.size() == 1U
                                    ? whole_value(arguments[0].value)
                                    : std::nullopt;
            if (!wanted.has_value() || *wanted < 0 ||
                static_cast<std::size_t>(*wanted) >= self.items.size()) {
                failure = NativeFailure{381, "Invalid property array index"};
                return true;
            }
            const auto at = static_cast<std::size_t>(*wanted);
            self.items.erase(self.items.begin() + static_cast<long>(at));
            self.item_data.erase(self.item_data.begin() +
                                 static_cast<long>(at));
            self.chosen.erase(self.chosen.begin() + static_cast<long>(at));
            if (self.list_index == static_cast<long>(at)) {
                self.list_index = -1;
                if (self.class_key == "combobox") {
                    show_item_text(in, self);
                }
            } else if (self.list_index > static_cast<long>(at)) {
                --self.list_index;
            }
            sync_list(in, self);
            return true;
        }
        if (member == "clear") {
            self.items.clear();
            self.item_data.clear();
            self.chosen.clear();
            self.list_index = -1;
            self.new_index = -1;
            if (self.class_key == "combobox") {
                show_item_text(in, self);
            }
            sync_list(in, self);
            return true;
        }
        return false;
    }

    // A numeric property's value, falling back to its design-time default.
    [[nodiscard]] static double number_of(const ControlObject& object,
                                          const std::string& key) {
        const auto found = object.values.find(key);
        if (found != object.values.end() && is_number(found->second)) {
            return as_double(found->second);
        }
        if (const auto fallback = property_default(object.class_key, key)) {
            if (is_number(*fallback)) {
                return as_double(*fallback);
            }
        }
        return 0.0;
    }

    // The properties of a scroll bar as the library's model of its behaviour
    // (wfc/mscomctl2/scrollbar.hpp).
    [[nodiscard]] static wfc::mscomctl2::ScrollBarModel scroll_model(
        const ControlObject& bar) {
        return wfc::mscomctl2::ScrollBarModel{
            static_cast<long>(number_of(bar, "min")),
            static_cast<long>(number_of(bar, "max")),
            static_cast<long>(number_of(bar, "value")),
            static_cast<long>(number_of(bar, "smallchange")),
            static_cast<long>(number_of(bar, "largechange"))};
    }

    // Moves a scroll bar to `target` (clamped), raising Scroll when
    // `dragging` and Change when the value changed.
    [[nodiscard]] static bool scroll_to(Interpreter& in, ControlObject& bar,
                                        const double target,
                                        const bool dragging) {
        wfc::mscomctl2::ScrollBarModel model = scroll_model(bar);
        const auto outcome = model.move_to(static_cast<long>(target));
        bar.values["value"] = Value{static_cast<Int16>(model.value())};
        // A host that draws the bar itself (the text host) shows the value.
        push_state(in, bar);
        if (dragging && outcome.changed &&
            !raise_table_event(in, bar, "Scroll", {}, in.offset_)) {
            return false;
        }
        return !outcome.changed ||
               raise_table_event(in, bar, "Change", {}, in.offset_);
    }

    // ----- SendKeys -----------------------------------------------------

    struct Keystroke {
        long code{0};   // virtual-key code
        long shift{0};  // 1 shift, 2 ctrl, 4 alt
        long ascii{0};  // the character, or 0 for a non-character key
    };

    // Parses a SendKeys string: plain characters, {NAME} keys with an optional
    // repeat count ({LEFT 3}), ~ (Enter), and the + ^ % modifiers (applied to
    // the next key or to a parenthesized group).
    [[nodiscard]] static bool parse_sendkeys(const std::string& text,
                                             std::vector<Keystroke>& out) {
        static const std::map<std::string, long> named = {
            {"enter", 13},    {"tab", 9},          {"esc", 27},
            {"escape", 27},   {"backspace", 8},    {"bs", 8},
            {"bksp", 8},      {"delete", 46},      {"del", 46},
            {"insert", 45},   {"ins", 45},         {"home", 36},
            {"end", 35},      {"pgup", 33},        {"pgdn", 34},
            {"left", 37},     {"up", 38},          {"right", 39},
            {"down", 40},     {"break", 3},        {"capslock", 20},
            {"numlock", 144}, {"scrolllock", 145}, {"help", 47},
            {"prtsc", 44},
        };
        long pending = 0;
        std::vector<long> group_shift;  // shift to apply inside a group
        const auto push = [&](Keystroke key) {
            long inherited = pending;
            for (const long extra : group_shift) {
                inherited |= extra;
            }
            key.shift |= inherited;
            pending = 0;
            out.push_back(key);
        };
        std::size_t i = 0;
        while (i < text.size()) {
            const char c = text[i];
            if (c == '+' || c == '^' || c == '%') {
                pending |= c == '+' ? 1 : c == '^' ? 2 : 4;
                ++i;
            } else if (c == '(' && pending != 0) {
                group_shift.push_back(pending);
                pending = 0;
                ++i;
            } else if (c == ')' && !group_shift.empty()) {
                group_shift.pop_back();
                ++i;
            } else if (c == '~') {
                push(Keystroke{13, 0, 13});
                ++i;
            } else if (c == '{') {
                const auto close = text.find('}', i + 2U);
                if (close == std::string::npos) {
                    return false;
                }
                std::string body = text.substr(i + 1U, close - i - 1U);
                i = close + 1U;
                long repeat = 1;
                const auto space = body.find(' ');
                if (space != std::string::npos) {
                    repeat = std::max(1L, std::atol(body.c_str() + space + 1U));
                    body.resize(space);
                }
                const std::string key = lower_text(body);
                Keystroke stroke;
                if (body.size() == 1U) {
                    stroke.ascii = static_cast<unsigned char>(body[0]);
                    stroke.code =
                        std::toupper(static_cast<unsigned char>(body[0]));
                } else if (const auto found = named.find(key);
                           found != named.end()) {
                    stroke.code = found->second;
                    stroke.ascii = found->second == 13 || found->second == 27 ||
                                           found->second == 8
                                       ? found->second
                                       : 0;
                } else if (key.size() >= 2U && key[0] == 'f' &&
                           std::isdigit(static_cast<unsigned char>(key[1]))) {
                    const long number = std::atol(key.c_str() + 1);
                    if (number < 1 || number > 16) {
                        return false;
                    }
                    stroke.code = 111 + number;
                } else {
                    return false;
                }
                for (long n = 0; n < repeat; ++n) {
                    push(stroke);
                }
            } else {
                Keystroke stroke;
                stroke.ascii = static_cast<unsigned char>(c);
                stroke.code = std::toupper(static_cast<unsigned char>(c));
                if (std::isupper(static_cast<unsigned char>(c)) != 0) {
                    stroke.shift |= 1;
                }
                push(stroke);
                ++i;
            }
        }
        return true;
    }

    // Edits a headless text box the way typing would.
    [[nodiscard]] static bool default_typing(Interpreter& in,
                                             ControlObject& source,
                                             const long ascii) {
        if (ascii < 8 || (ascii > 8 && ascii < 32)) {
            return true;
        }
        const auto previous = source.values.find("text");
        std::string text =
            previous != source.values.end() &&
                    std::holds_alternative<std::string>(previous->second)
                ? std::get<std::string>(previous->second)
                : std::string{};
        if (ascii == 8) {
            if (text.empty()) {
                return true;
            }
            // Remove one UTF-8 character.
            std::size_t cut = text.size() - 1U;
            while (cut > 0 &&
                   (static_cast<unsigned char>(text[cut]) & 0xC0U) == 0x80U) {
                --cut;
            }
            text.erase(cut);
        } else {
            text.push_back(static_cast<char>(ascii));
        }
        source.values["text"] = Value{text};
        if (has_edit(source)) {
            source.list_index = -1;
        }
        runtime(in).host->set_text(source.window, text);
        return raise_table_event(in, source, "Change", {}, in.offset_);
    }

    // A key the host's own control handles (UiHost::control_key): a locked
    // text box, or one at its MaxLength, takes no typing; a changed text is
    // the model's, with its Change event.
    // `handled` is set when the control used the key, so the form gives it
    // no default action.
    [[nodiscard]] static bool host_typing(Interpreter& in,
                                          ControlObject& source,
                                          const long code, const long shift,
                                          const long ascii, bool& handled) {
        auto& state = runtime(in);
        handled = false;
        if (source.window == ui::kNoWindow) {
            return true;
        }
        if (source.class_key == "textbox") {
            if (flag_of(source, "locked") && ascii != 0) {
                return true;
            }
            const double limit = number_of(source, "maxlength");
            const auto selected = state.host->edit_selection(source.window);
            if (ascii >= 32 && limit > 0.0 &&
                (!selected || selected->second == 0) &&
                static_cast<double>(utf16_length(text_value(source, "text"))) >=
                    limit) {
                return true;
            }
        }
        const auto result =
            state.host->control_key(source.window, code, shift, ascii);
        handled = result != ui::UiHost::KeyResult::ignored;
        if (result != ui::UiHost::KeyResult::text_changed) {
            return true;
        }
        source.values["text"] = Value{state.host->text(source.window)};
        if (source.class_key == "combobox") {
            source.list_index = -1;  // typed, not chosen
        }
        if (is_bindable(source) && !text_value(source, "datafield").empty()) {
            source.values["datachanged"] = Value{true};
        }
        return raise_table_event(in, source, "Change", {}, in.offset_);
    }

    // Delivers SendKeys keystrokes to the focused control.
    [[nodiscard]] static bool send_keys(Interpreter& in,
                                        const std::vector<Keystroke>& keys) {
        auto& state = runtime(in);
        for (const Keystroke& key : keys) {
            if (state.host->send_key(key.code, key.shift, key.ascii)) {
                continue;  // the host injected real input
            }
            // Delivered one at a time to whatever has the focus then.
            state.keys.push_back(PendingKey{key.code, key.shift, key.ascii});
        }
        return true;
    }

    // Posts the next pending keystroke to the focused control (or the first
    // form); false when none is waiting.
    [[nodiscard]] static bool deliver_pending_key(Interpreter& in) {
        auto& state = runtime(in);
        if (state.keys.empty()) {
            return false;
        }
        const PendingKey key = state.keys.front();
        state.keys.pop_front();
        ui::WindowId window = state.host->focus();
        if (window == ui::kNoWindow && !state.loaded.empty()) {
            if (const auto first = state.loaded.front().lock()) {
                window = control_of(*first)->window;
            }
        }
        if (window == ui::kNoWindow) {
            return true;
        }
        state.host->post_event(
            ui::UiEvent{window, "KeyDown", {key.code, key.shift}});
        if (key.ascii != 0 && (key.shift & 6) == 0) {
            state.host->post_event(
                ui::UiEvent{window, "KeyPress", {key.ascii}});
        }
        state.host->post_event(
            ui::UiEvent{window, "KeyUp", {key.code, key.shift}});
        return true;
    }

    // ----- Focus order, default keys, accelerators, validation ----------

    // Tabbable controls in tab order (TabIndex, else creation order).
    [[nodiscard]] static std::vector<ControlObject*> tab_sequence(
        InstanceData& form) {
        std::vector<ControlObject*> sequence;
        for_each_control(form, [&](ControlObject& object) {
            if (can_focus(object) && flag_of(object, "tabstop") &&
                flag_of(object, "enabled") && flag_of(object, "visible")) {
                sequence.push_back(&object);
            }
        });
        std::stable_sort(
            sequence.begin(), sequence.end(),
            [](const ControlObject* left, const ControlObject* right) {
                const double a = left->values.contains("tabindex")
                                     ? as_double(left->values.at("tabindex"))
                                     : static_cast<double>(left->order);
                const double b = right->values.contains("tabindex")
                                     ? as_double(right->values.at("tabindex"))
                                     : static_cast<double>(right->order);
                return a != b ? a < b : left->order < right->order;
            });
        return sequence;
    }

    // Whether a control takes the focus: not a UserControl with CanGetFocus
    // False.
    [[nodiscard]] static bool can_focus(const ControlObject& object) {
        const auto uc = hosted_instance(object);
        const ControlObject* control =
            uc != nullptr ? control_of(*uc) : nullptr;
        return object.focusable() &&
               (control == nullptr || flag_or(*control, "cangetfocus", true));
    }

    [[nodiscard]] static bool flag_or(const ControlObject& object,
                                      const std::string& key,
                                      const bool missing) {
        const auto found = object.values.find(key);
        if (found == object.values.end()) {
            return missing;
        }
        // The form file writes True as -1.
        return is_number(found->second) ? as_double(found->second) != 0.0
                                        : flag_of(object, key);
    }

    // The extender that holds a UserControl; null for a form.
    [[nodiscard]] static ControlObject* host_of(const ControlObject& owner) {
        return owner.class_key == "usercontrol" ? control_of(owner.extender)
                                                : nullptr;
    }

    // Where the focus is: the extenders of the UserControls around the
    // control, the outermost first, and the control itself (a UserControl
    // without a focusable control of its own has the focus itself).
    struct FocusPath {
        std::vector<ControlObject*> hosts;
        ControlObject* leaf{};
        // The events of a path can unload its form: the path keeps the
        // controls alive until the last of them has run.
        std::vector<std::shared_ptr<InstanceData>> kept;

        [[nodiscard]] ControlObject* at(const std::size_t level) const {
            return level < hosts.size() ? hosts[level] : leaf;
        }
        // The outermost form.
        [[nodiscard]] std::shared_ptr<InstanceData> root() const {
            return at(0) != nullptr ? at(0)->form.lock() : nullptr;
        }
        // The control of `form` that has the focus, if any.
        [[nodiscard]] ControlObject* on(const InstanceData& form) const {
            for (std::size_t i = 0; i <= hosts.size(); ++i) {
                if (at(i) != nullptr && !at(i)->is_form &&
                    at(i)->form.lock().get() == &form) {
                    return at(i);
                }
            }
            return nullptr;
        }
    };

    [[nodiscard]] static FocusPath path_to(ControlObject* leaf) {
        FocusPath path;
        path.leaf = leaf;
        for (const ControlObject* item = leaf; item != nullptr;) {
            const auto form = item->form.lock();
            path.kept.push_back(item->self.lock());
            path.kept.push_back(form);
            const ControlObject* owner =
                form != nullptr ? control_of(*form) : nullptr;
            ControlObject* host = owner != nullptr ? host_of(*owner) : nullptr;
            if (host != nullptr) {
                path.hosts.insert(path.hosts.begin(), host);
            }
            item = host;
        }
        return path;
    }

    // The path of the window that has the focus; no leaf: none of ours.
    [[nodiscard]] static FocusPath focus_path(const FormRuntime& state) {
        const auto found = state.bindings.find(state.host->focus());
        const auto form =
            found != state.bindings.end() ? found->second.form.lock() : nullptr;
        return form == nullptr
                   ? FocusPath{}
                   : path_to(control_named(*form, found->second.control,
                                           found->second.index));
    }

    // What gets the focus when a control does: a UserControl gives it to the
    // first of its own controls.
    [[nodiscard]] static ControlObject* focus_leaf(ControlObject* target) {
        while (const auto uc = hosted_instance(*target)) {
            const auto stops = tab_sequence(*uc);
            if (stops.empty()) {
                return control_of(*uc);
            }
            target = stops.front();
        }
        return target;
    }

    // Moves focus to the next (or previous) tab stop after `from`, out of a
    // UserControl past its last (first) one.
    [[nodiscard]] static bool move_focus(Interpreter& in, InstanceData& form,
                                         const ControlObject* from,
                                         const bool forward) {
        auto sequence = tab_sequence(form);
        const ControlObject* owner = control_of(form);
        ControlObject* host = owner != nullptr ? host_of(*owner) : nullptr;
        const auto outside = host != nullptr ? host->form.lock() : nullptr;
        if (outside != nullptr &&
            (sequence.empty() || from == nullptr ||
             from == (forward ? sequence.back() : sequence.front()))) {
            return move_focus(in, *outside, host, forward);
        }
        if (sequence.empty()) {
            return true;
        }
        std::size_t at = sequence.size();
        for (std::size_t i = 0; i < sequence.size(); ++i) {
            if (sequence[i] == from) {
                at = i;
            }
        }
        std::size_t next = 0;
        if (at == sequence.size()) {
            next = forward ? 0 : sequence.size() - 1U;
            if (forward && from != nullptr &&
                from->values.contains("tabindex")) {
                // A label, or a control that takes no focus: what follows it.
                const double place = as_double(from->values.at("tabindex"));
                for (std::size_t i = sequence.size(); i-- > 0U;) {
                    const auto found = sequence[i]->values.find("tabindex");
                    if (found != sequence[i]->values.end() &&
                        as_double(found->second) > place) {
                        next = i;
                    }
                }
            }
        } else if (forward) {
            next = (at + 1U) % sequence.size();
        } else {
            next = (at + sequence.size() - 1U) % sequence.size();
        }
        return focus_control(in, form, sequence[next]->name,
                             sequence[next]->index, in.offset_);
    }

    // Whether a control is a UserControl with DefaultCancel: it acts as a
    // command button for Enter and Esc.
    [[nodiscard]] static bool acts_as_button(const ControlObject& object) {
        const auto uc = hosted_instance(object);
        const ControlObject* control =
            uc != nullptr ? control_of(*uc) : nullptr;
        return control != nullptr && flag_or(*control, "defaultcancel", false);
    }

    // The button with the given flag (`default` or `cancel`).
    [[nodiscard]] static ControlObject* special_button(InstanceData& form,
                                                       const char* flag) {
        ControlObject* found = nullptr;
        for_each_control(form, [&](ControlObject& object) {
            if ((object.class_key == "commandbutton" ||
                 acts_as_button(object)) &&
                flag_or(object, flag, false) &&
                flag_or(object, "enabled", true) &&
                flag_of(object, "visible") && found == nullptr) {
                found = &object;
            }
        });
        return found;
    }

    // Enter or Esc for the button special_button found.
    [[nodiscard]] static bool press_button(Interpreter& in,
                                           ControlObject& button,
                                           const long code) {
        if (hosted_instance(button) != nullptr) {
            return access_key(in, button, code);
        }
        click_later(in, button);
        return true;
    }

    // AccessKeyPress of the UserControl a host holds.
    [[nodiscard]] static bool access_key(Interpreter& in,
                                         const ControlObject& host,
                                         const long code) {
        const auto uc = hosted_instance(host);
        std::vector<Value> arguments{Value{static_cast<Int16>(code)}};
        return uc == nullptr ||
               raise(in, *uc, "", -1, "accesskeypress", arguments, in.offset_);
    }

    static void click_later(Interpreter& in, const ControlObject& object) {
        if (object.window != ui::kNoWindow) {
            runtime(in).host->post_event(
                ui::UiEvent{object.window, "Click", {}});
        }
    }

    // The accelerator letter of a caption ("&Open" -> 'o'), or 0.
    // A Label with UseMnemonic False shows its ampersands and has none.
    [[nodiscard]] static char accelerator_of(const ControlObject& object) {
        if (object.class_key == "label" && !flag_of(object, "usemnemonic")) {
            return 0;
        }
        const auto caption = object.values.find("caption");
        if (caption == object.values.end() ||
            !std::holds_alternative<std::string>(caption->second)) {
            return 0;
        }
        const auto& text = std::get<std::string>(caption->second);
        for (std::size_t i = 0; i + 1U < text.size(); ++i) {
            if (text[i] == '&') {
                if (text[i + 1U] == '&') {
                    ++i;
                    continue;
                }
                return ascii_lower(text[i + 1U]);
            }
        }
        return 0;
    }

    // The controls an accelerator letter stands for: by their captions, or by
    // the AccessKeys of a UserControl; those inside UserControls as well.
    static void accelerated(InstanceData& form, const char letter,
                            std::vector<ControlObject*>& found) {
        for_each_control(form, [&](ControlObject& object) {
            if (!flag_or(object, "enabled", true) ||
                !flag_of(object, "visible")) {
                return;
            }
            const auto uc = hosted_instance(object);
            if (accelerator_of(object) == letter ||
                (uc != nullptr &&
                 lower_text(text_value(*control_of(*uc), "accesskeys"))
                         .find(letter) != std::string::npos)) {
                found.push_back(&object);
            } else if (uc != nullptr) {
                accelerated(*uc, letter, found);
            }
        });
    }

    // Alt+letter: activates the control with that accelerator, the next one
    // when the focus is on one of them.
    [[nodiscard]] static bool accelerator(Interpreter& in, InstanceData& form,
                                          const char letter) {
        const FocusPath now = focus_path(runtime(in));
        const auto root = now.root();
        std::vector<ControlObject*> found;
        accelerated(root != nullptr ? *root : form, letter, found);
        if (found.empty()) {
            return true;
        }
        ControlObject* match = found.front();
        for (std::size_t i = 0; i + 1U < found.size(); ++i) {
            if (found[i] == now.leaf ||
                std::find(now.hosts.begin(), now.hosts.end(), found[i]) !=
                    now.hosts.end()) {
                match = found[i + 1U];
            }
        }
        const auto holder = match->form.lock();
        if (holder == nullptr) {
            return true;
        }
        if (match->class_key == "label" || match->class_key == "frame" ||
            !(can_focus(*match) || match->class_key == "menu")) {
            return move_focus(in, *holder, match, true);
        }
        if (!focus_control(in, *holder, match->name, match->index, in.offset_,
                           true, letter)) {
            return false;
        }
        if (match->class_key == "commandbutton" ||
            match->class_key == "checkbox" ||
            match->class_key == "optionbutton" || match->class_key == "menu") {
            click_later(in, *match);
        }
        return true;
    }

    // Whether a menu's Shortcut (^S, +{F1}, %{BKSP}, as the .frm writes it)
    // is the key `code` with the modifiers `shift`.
    [[nodiscard]] static bool is_shortcut(const ControlObject& menu,
                                          const long code, const long shift) {
        long wanted = 0;
        long wanted_shift = 0;
        return shortcut_key(menu, wanted, wanted_shift) && wanted == code &&
               wanted_shift == shift;
    }

    // A menu's Shortcut as a key code and its Shift/Ctrl/Alt bits.
    [[nodiscard]] static bool shortcut_key(const ControlObject& menu,
                                           long& wanted, long& wanted_shift) {
        wanted = 0;
        wanted_shift = 0;
        const auto found = menu.values.find("shortcut");
        if (found == menu.values.end() ||
            !std::holds_alternative<std::string>(found->second)) {
            return false;
        }
        std::string spec = lower_text(std::get<std::string>(found->second));
        std::size_t at = 0;
        for (; at < spec.size(); ++at) {
            if (spec[at] == '^') {
                wanted_shift |= 2;
            } else if (spec[at] == '+') {
                wanted_shift |= 1;
            } else if (spec[at] == '%') {
                wanted_shift |= 4;
            } else {
                break;
            }
        }
        spec.erase(0, at);
        if (spec.size() == 1U) {
            wanted = std::toupper(static_cast<unsigned char>(spec[0]));
        } else if (spec.size() > 2U && spec.front() == '{' &&
                   spec.back() == '}') {
            const std::string name = spec.substr(1, spec.size() - 2U);
            if (name.size() >= 2U && name[0] == 'f' &&
                std::isdigit(static_cast<unsigned char>(name[1])) != 0) {
                wanted = 111 + std::atol(name.c_str() + 1);
            } else if (name == "del" || name == "delete") {
                wanted = 46;
            } else if (name == "insert" || name == "ins") {
                wanted = 45;
            } else if (name == "bksp" || name == "backspace") {
                wanted = 8;
            }
        }
        return wanted != 0;
    }

    // What a key does when the program does not swallow it.
    [[nodiscard]] static bool key_default(Interpreter& in, InstanceData& form,
                                          ControlObject& source,
                                          const long code, const long shift) {
        // A menu item's shortcut chooses it.
        const FocusPath path =
            path_to(source.is_form ? control_of(form) : &source);
        const auto root = path.root();
        ControlObject* shortcut = nullptr;
        for_each_control(
            root != nullptr ? *root : form, [&](ControlObject& object) {
                if (shortcut == nullptr && object.class_key == "menu" &&
                    flag_of(object, "enabled") && flag_of(object, "visible") &&
                    is_shortcut(object, code, shift)) {
                    shortcut = &object;
                }
            });
        if (shortcut != nullptr) {
            click_later(in, *shortcut);
            return true;
        }
        if ((shift & 4) != 0 && code >= 'A' && code <= 'Z') {
            return accelerator(
                in, form,
                static_cast<char>(ascii_lower(static_cast<char>(code))));
        }
        if (code == 9) {
            return move_focus(in, form, source.is_form ? nullptr : &source,
                              (shift & 1) == 0);
        }
        if (code == 13) {
            if (source.class_key == "commandbutton") {
                click_later(in, source);
                return true;
            }
            for (std::size_t i = path.hosts.size(); i-- > 0U;) {
                if (acts_as_button(*path.hosts[i])) {
                    return access_key(in, *path.hosts[i], code);
                }
            }
        }
        if (code == 13 || code == 27) {
            // The button of the innermost form or UserControl that has one.
            const char* flag = code == 13 ? "default" : "cancel";
            for (std::size_t i = path.hosts.size() + 1U; i-- > 0U;) {
                const auto holder =
                    path.at(i) != nullptr ? path.at(i)->form.lock() : nullptr;
                ControlObject* button =
                    holder != nullptr ? special_button(*holder, flag) : nullptr;
                if (button != nullptr) {
                    return press_button(in, *button, code);
                }
            }
            return true;
        }
        if (code == 32 && (source.class_key == "commandbutton" ||
                           source.class_key == "checkbox" ||
                           source.class_key == "optionbutton")) {
            click_later(in, source);
        }
        return true;
    }

    // Key names of the input script's `press` command.
    [[nodiscard]] static bool parse_key(const std::string& spec, long& code,
                                        long& shift, long& ascii) {
        shift = 0;
        ascii = 0;
        std::string name = lower_text(spec);
        for (;;) {
            if (name.rfind("shift+", 0) == 0) {
                shift |= 1;
                name.erase(0, 6);
            } else if (name.rfind("ctrl+", 0) == 0) {
                shift |= 2;
                name.erase(0, 5);
            } else if (name.rfind("alt+", 0) == 0) {
                shift |= 4;
                name.erase(0, 4);
            } else {
                break;
            }
        }
        if (name == "tab") {
            code = 9;
        } else if (name == "enter" || name == "return") {
            code = 13;
            ascii = 13;
        } else if (name == "esc" || name == "escape") {
            code = 27;
            ascii = 27;
        } else if (name == "space") {
            code = 32;
            ascii = 32;
        } else if (name == "backspace") {
            code = 8;
            ascii = 8;
        } else if (name == "delete") {
            code = 46;
        } else if (name == "left" || name == "up" || name == "right" ||
                   name == "down") {
            code = name == "left"    ? 37
                   : name == "up"    ? 38
                   : name == "right" ? 39
                                     : 40;
        } else if (name.size() >= 2U && name.front() == 'f' &&
                   std::isdigit(static_cast<unsigned char>(name[1])) != 0) {
            code = 111 + std::atol(name.c_str() + 1);
        } else if (name.size() == 1U &&
                   std::isalnum(static_cast<unsigned char>(name[0])) != 0) {
            code = std::toupper(static_cast<unsigned char>(name[0]));
            if ((shift & 6) == 0) {
                ascii = (shift & 1) != 0
                            ? std::toupper(static_cast<unsigned char>(name[0]))
                            : name[0];
            }
        } else {
            return false;
        }
        return true;
    }

    // ----- Pictures -----------------------------------------------------

    [[nodiscard]] static bool is_picture_property(const std::string& key) {
        return key == "picture" || key == "icon" || key == "mouseicon" ||
               key == "dragicon" || key == "downpicture" ||
               key == "disabledpicture";
    }

    // HIMETRIC (0.01 mm) to twips.
    [[nodiscard]] static double himetric_to_twips(const long himetric) {
        return static_cast<double>(himetric) * 1440.0 / 2540.0;
    }

    // The host's id for a picture, decoding it on first use.
    [[nodiscard]] static long host_picture(Interpreter& in,
                                           PictureObject& picture) {
        if (picture.host_id == 0 && !picture.bytes.empty()) {
            picture.host_id = runtime(in).host->load_picture(picture.bytes);
            if (picture.host_id != 0) {
                std::weak_ptr<FormRuntime> owner = in.forms_;
                picture.release_host = [owner, id = picture.host_id] {
                    if (const auto forms = owner.lock(); forms && forms->host) {
                        forms->host->release_picture(id);
                    }
                };
            }
        }
        return picture.host_id;
    }

    // Shows a form's Icon in its title bar.
    static void push_form_icon(Interpreter& in, ControlObject& form) {
        if (form.window == ui::kNoWindow) {
            return;
        }
        long icon = 0;
        if (const auto found = form.values.find("icon");
            found != form.values.end()) {
            if (PictureObject* picture = picture_of(found->second)) {
                icon = host_picture(in, *picture);
            }
        }
        runtime(in).host->set_form_icon(form.window, icon);
    }

    // Pushes ToolTipText, MousePointer with MouseIcon, RightToLeft and a
    // Label's UseMnemonic to the host (REQ-0112, REQ-0117).
    static void push_pointer_and_tip(Interpreter& in, ControlObject& object) {
        if (object.window == ui::kNoWindow) {
            return;
        }
        push_ole_modes(in, object);
        auto& host = *runtime(in).host;
        host.set_tooltip(object.window, text_value(object, "tooltiptext"));
        long icon = 0;
        if (const auto found = object.values.find("mouseicon");
            found != object.values.end()) {
            if (PictureObject* picture = picture_of(found->second)) {
                icon = host_picture(in, *picture);
            }
        }
        host.set_mouse_pointer(
            object.window, static_cast<long>(number_of(object, "mousepointer")),
            icon);
        if (object.class_key == "label") {
            host.set_mnemonic(object.window, flag_of(object, "usemnemonic"));
        }
        host.set_right_to_left(object.window, flag_of(object, "righttoleft"));
    }

    // Gives a graphical button (Style = 1) the picture of its state: its
    // DisabledPicture when disabled, a checked CheckBox or OptionButton its
    // DownPicture, otherwise its Picture; a CommandButton shows DownPicture
    // while it is held (REQ-0120, REQ-0121).
    static void apply_button_picture(Interpreter& in, ControlObject& button) {
        if (button.window == ui::kNoWindow ||
            (button.class_key != "commandbutton" &&
             button.class_key != "checkbox" &&
             button.class_key != "optionbutton") ||
            number_of(button, "style") != 1.0) {
            return;
        }
        const auto id_of = [&](const char* key) {
            const auto found = button.values.find(key);
            if (found == button.values.end()) {
                return 0L;
            }
            PictureObject* picture = picture_of(found->second);
            return picture != nullptr ? host_picture(in, *picture) : 0L;
        };
        const long normal = id_of("picture");
        const long down = id_of("downpicture");
        long shown = normal;
        if (!flag_of(button, "enabled")) {
            if (const long disabled = id_of("disabledpicture"); disabled != 0) {
                shown = disabled;
            }
        } else if (button.class_key != "commandbutton" && down != 0 &&
                   number_of(button, "value") != 0.0) {
            shown = down;
        }
        if (shown == 0) {
            return;
        }
        runtime(in).host->set_button_image(button.window, shown, down,
                                           flag_of(button, "usemaskcolor")
                                               ? color_of(button, "maskcolor")
                                               : -1L);
    }

    // Draws `picture` into (x, y, width, height) twips of `surface`.
    static void paint_picture(Interpreter& in, ControlObject& surface,
                              PictureObject& picture, const double x,
                              const double y, const double width,
                              const double height) {
        if (picture.bytes.empty() || surface.window == ui::kNoWindow) {
            return;
        }
        ui::DrawOp operation;
        operation.kind = "picture";
        operation.picture = host_picture(in, picture);
        operation.x1 = x;
        operation.y1 = y;
        operation.x2 = width;
        operation.y2 = height;
        draw_op(in, surface, operation);
    }

    // The surface's own Picture drawn at its natural size at the origin.
    static void paint_surface_picture(Interpreter& in, ControlObject& surface) {
        const auto found = surface.values.find("picture");
        if (found == surface.values.end()) {
            return;
        }
        if (PictureObject* picture = picture_of(found->second)) {
            paint_picture(in, surface, *picture, 0.0, 0.0,
                          himetric_to_twips(picture->info.width),
                          himetric_to_twips(picture->info.height));
        }
    }

    // ----- MDI ----------------------------------------------------------

    [[nodiscard]] static bool is_mdi_child(const ControlObject& form) {
        return form.is_form && form.class_key == "form" &&
               flag_of(form, "mdichild");
    }

    // The loaded-or-loadable MDI form of the program, or nullptr.
    [[nodiscard]] static std::shared_ptr<InstanceData> mdi_parent(
        Interpreter& in) {
        for (const auto& [key, definition] : in.class_definitions_) {
            if (definition.form != nullptr &&
                definition.form->root.type == "VB.MDIForm") {
                const auto variable = in.find_variable(key);
                if (variable.value != nullptr) {
                    if (const auto* holder =
                            std::get_if<ObjectInstance>(variable.value)) {
                        return holder->data;
                    }
                }
            }
        }
        return nullptr;
    }

    // Child forms (loaded, MDIChild = True), in load order.
    [[nodiscard]] static std::vector<std::shared_ptr<InstanceData>>
    mdi_children(Interpreter& in) {
        std::vector<std::shared_ptr<InstanceData>> children;
        if (!in.forms_) {
            return children;
        }
        for (const auto& weak : in.forms_->loaded) {
            const auto form = weak.lock();
            const ControlObject* object = form ? control_of(*form) : nullptr;
            if (object != nullptr && is_mdi_child(*object)) {
                children.push_back(form);
            }
        }
        return children;
    }

    // ----- Lightweight controls (Image, Shape, Line) --------------------

    [[nodiscard]] static bool is_lightweight(const ControlObject& object) {
        return object.class_key == "image" || object.class_key == "shape" ||
               object.class_key == "line";
    }

    // A Label without text directly on the form or a picture box. In VB6 a
    // Label is lightweight: its background takes part in the z-order of the
    // Shapes and Images (a Shape listed before an opaque Label is drawn over
    // it). Such a Label is a colored box here: its background is painted on
    // the surface in that order and its window is transparent. (A Label with
    // text stays an opaque window: a transparent one loses its text under
    // the surface's painting.)
    [[nodiscard]] static bool label_fills_surface(const InstanceData& form,
                                                  const ControlObject& object) {
        if (object.is_form || object.class_key != "label" ||
            !text_value(object, "caption").empty()) {
            return false;
        }
        if (object.container.empty()) {
            return true;
        }
        const ControlObject* holder =
            control_named(const_cast<InstanceData&>(form), object.container,
                          object.container_index);
        return holder != nullptr && holder->class_key == "picturebox";
    }

    [[nodiscard]] static bool paints_on_surface(const InstanceData& form,
                                                const ControlObject& object) {
        return is_lightweight(object) || label_fills_surface(form, object);
    }

    // The surface a lightweight control is drawn on: the enclosing picture
    // box, else the form (with the offset of enclosing frames).
    [[nodiscard]] static ControlObject* surface_for(InstanceData& form,
                                                    const ControlObject& object,
                                                    double& dx, double& dy) {
        dx = 0.0;
        dy = 0.0;
        std::string container = object.container;
        long index = object.container_index;
        for (int depth = 0; depth < 8 && !container.empty(); ++depth) {
            ControlObject* holder = control_named(form, container, index);
            if (holder == nullptr) {
                break;
            }
            if (holder->class_key == "picturebox") {
                return holder;
            }
            dx += number_of(*holder, "left");
            dy += number_of(*holder, "top");
            container = holder->container;
            index = holder->container_index;
        }
        return control_of(form);
    }

    // Left, Top, Width and Height of a control; X1, Y1, X2 and Y2 of a Line.
    [[nodiscard]] static bool is_geometry_member(const ControlObject& object,
                                                 const std::string& member) {
        if (member == "left" || member == "top" || member == "width" ||
            member == "height") {
            return true;
        }
        return object.class_key == "line" &&
               (member == "x1" || member == "y1" || member == "x2" ||
                member == "y2");
    }

    // Right in a Frame, which has no scale: there it is twips (measured from
    // VB6, REQ-0289).
    [[nodiscard]] static bool in_frame(InstanceData& form,
                                       const ControlObject& object) {
        const ControlObject* holder =
            object.container.empty()
                ? nullptr
                : control_named(form, object.container, object.container_index);
        return holder != nullptr && holder->class_key == "frame";
    }

    // The units per twip (and the origin) of the scale a control's Left, Top,
    // Width and Height are read and written in: its container's ScaleMode.
    // False when that is twips, as it is by default.
    [[nodiscard]] static bool geometry_scale(const ControlObject& object,
                                             double& sx, double& sy, double& ox,
                                             double& oy) {
        if (object.is_form || object.class_key == "menu" ||
            object.class_key == "timer") {
            return false;
        }
        const auto owner = object.form.lock();
        if (!owner || in_frame(*owner, object)) {
            return false;
        }
        double dx = 0.0;
        double dy = 0.0;
        ControlObject* surface = surface_for(*owner, object, dx, dy);
        if (surface == nullptr || !surface->values.contains("scalemode") ||
            static_cast<long>(number_of(*surface, "scalemode")) == 1) {
            return false;
        }
        const Scale scale = scale_of(*surface);
        const double width = client_width(*surface);
        const double height = client_height(*surface);
        if (width == 0.0 || height == 0.0 || scale.width == 0.0 ||
            scale.height == 0.0) {
            return false;
        }
        sx = scale.width / width;
        sy = scale.height / height;
        ox = scale.left;
        oy = scale.top;
        return true;
    }

    // Appearance 0.
    [[nodiscard]] static bool is_flat(const ControlObject& object) {
        const auto look = object.values.find("appearance");
        return look != object.values.end() && is_number(look->second) &&
               as_double(look->second) == 0.0;
    }
    // The twips the edge of BorderStyle takes on each side: two pixels, or
    // one when flat.
    [[nodiscard]] static double edge_width(const ControlObject& object) {
        return number_of(object, "borderstyle") == 0.0 ? 0.0
               : is_flat(object)                       ? 15.0
                                                       : 30.0;
    }

    static void paint_lightweight(Interpreter& in, ControlObject& surface,
                                  const ControlObject& object, const double dx,
                                  const double dy) {
        if (!flag_of(object, "visible")) {
            return;
        }
        if (object.class_key == "image") {
            const auto found = object.values.find("picture");
            PictureObject* picture = found != object.values.end()
                                         ? picture_of(found->second)
                                         : nullptr;
            const double left = dx + number_of(object, "left");
            const double top = dy + number_of(object, "top");
            // The picture lies inside the edge, which shows without one too.
            const double edge = edge_width(object);
            if (picture != nullptr && !picture->bytes.empty()) {
                const bool stretch = flag_of(object, "stretch");
                const double width =
                    stretch ? number_of(object, "width") - 2.0 * edge
                            : himetric_to_twips(picture->info.width);
                const double height =
                    stretch ? number_of(object, "height") - 2.0 * edge
                            : himetric_to_twips(picture->info.height);
                paint_picture(in, surface, *picture, left + edge, top + edge,
                              width, height);
            }
            if (edge != 0.0) {
                ui::DrawOp frame = base_op(surface, "edge");
                frame.x1 = left;
                frame.y1 = top;
                frame.x2 = number_of(object, "width");
                frame.y2 = number_of(object, "height");
                frame.flat = is_flat(object);
                draw_op(in, surface, frame);
            }
        } else if (object.class_key == "shape") {
            ui::DrawOp operation = base_op(surface, "shape");
            operation.x1 = dx + number_of(object, "left");
            operation.y1 = dy + number_of(object, "top");
            operation.x2 = number_of(object, "width");
            operation.y2 = number_of(object, "height");
            operation.radius = number_of(object, "shape");
            if (number_of(object, "backstyle") == 1.0) {
                // BackStyle Opaque: the inside is BackColor, under the
                // FillStyle pattern and the border.
                ui::DrawOp back = operation;
                back.color = color_of(object, "backcolor");
                back.fill_color = back.color;
                back.fill_style = 0;
                back.draw_width = 1;
                back.draw_style = 5;
                draw_op(in, surface, back);
            }
            operation.color = color_of(object, "bordercolor");
            operation.fill_color = color_of(object, "fillcolor");
            operation.fill_style =
                object.values.contains("fillstyle")
                    ? static_cast<int>(number_of(object, "fillstyle"))
                    : 1;
            operation.draw_width =
                std::max(1, static_cast<int>(number_of(object, "borderwidth")));
            // Shape.BorderStyle 0 is Transparent: the host's "invisible" (5).
            operation.draw_style =
                object.values.contains("borderstyle")
                    ? (static_cast<int>(number_of(object, "borderstyle")) == 0
                           ? 5
                           : static_cast<int>(number_of(object, "borderstyle")))
                    : 1;
            draw_op(in, surface, operation);
        } else if (object.class_key == "label") {
            const auto style = object.values.find("backstyle");
            if (style != object.values.end() &&
                as_double(style->second) == 0.0) {
                return;  // transparent: only its text shows
            }
            ui::DrawOp operation = base_op(surface, "shape");
            operation.x1 = dx + number_of(object, "left");
            operation.y1 = dy + number_of(object, "top");
            operation.x2 = number_of(object, "width");
            operation.y2 = number_of(object, "height");
            operation.radius = 0.0;
            operation.color = color_of(object, "backcolor");
            operation.fill_color = color_of(object, "backcolor");
            operation.fill_style = 0;  // solid
            operation.draw_width = 1;
            operation.draw_style = 5;  // no border
            draw_op(in, surface, operation);
        } else if (object.class_key == "line") {
            ui::DrawOp operation = base_op(surface, "line");
            operation.x1 = dx + number_of(object, "x1");
            operation.y1 = dy + number_of(object, "y1");
            operation.x2 = dx + number_of(object, "x2");
            operation.y2 = dy + number_of(object, "y2");
            operation.color = color_of(object, "bordercolor");
            operation.draw_width =
                std::max(1, static_cast<int>(number_of(object, "borderwidth")));
            draw_op(in, surface, operation);
        }
    }

    // Clears `surface`, restores its picture and redraws the lightweight
    // controls it holds (drawings made by the program are lost, as when an
    // AutoRedraw = False form repaints).
    // ZOrder (REQ-0111), as a VB6-compiled probe showed: 0 brings the
    // control to the front of its layer, 1 sends it to the back. A control
    // drawn on its surface (Image, Shape, Line, Label) moves among those, a
    // window among its sibling windows, a form among the forms. WFC's Label
    // is also a window, which stays above the drawn controls.
    static void z_order(Interpreter& in, InstanceData& form,
                        ControlObject& self, const bool front) {
        if (!self.is_form && paints_on_surface(form, self)) {
            long front_most = self.z_order.value_or(self.order);
            long back_most = front_most;
            for_each_control(form, [&](ControlObject& other) {
                const long z = other.z_order.value_or(other.order);
                front_most = std::min(front_most, z);
                back_most = std::max(back_most, z);
            });
            self.z_order = front ? front_most - 1 : back_most + 1;
            double dx = 0.0;
            double dy = 0.0;
            if (ControlObject* surface = surface_for(form, self, dx, dy)) {
                repaint_surface(in, form, *surface);
            }
            return;
        }
        if (self.window != ui::kNoWindow) {
            runtime(in).host->set_z_order(self.window, front);
        }
    }

    static void repaint_surface(Interpreter& in, InstanceData& form,
                                ControlObject& surface) {
        if (surface.window == ui::kNoWindow) {
            return;
        }
        ui::DrawOp clear = base_op(surface, "cls");
        clear.color = color_of(surface, "backcolor");
        draw_op(in, surface, clear);
        paint_surface_picture(in, surface);
        paint_lightweights(in, form, surface);
    }

    // The controls without a window that `surface` holds, over what is there.
    static void paint_lightweights(Interpreter& in, InstanceData& form,
                                   ControlObject& surface) {
        std::vector<ControlObject*> lightweights;
        for_each_control(form, [&](ControlObject& object) {
            if (paints_on_surface(form, object)) {
                lightweights.push_back(&object);
            }
        });
        std::sort(lightweights.begin(), lightweights.end(),
                  [](const ControlObject* a, const ControlObject* b) {
                      // As in VB6, the control listed first in the form
                      // file is the top one: paint it last.
                      const long za = a->z_order.value_or(a->order);
                      const long zb = b->z_order.value_or(b->order);
                      return za != zb ? za > zb : a->index > b->index;
                  });
        for (ControlObject* object : lightweights) {
            double dx = 0.0;
            double dy = 0.0;
            if (surface_for(form, *object, dx, dy) == &surface) {
                paint_lightweight(in, surface, *object, dx, dy);
            }
        }
        // A Label is a window above the surface: its text shows over what
        // was just painted.
        for (ControlObject* object : lightweights) {
            double dx = 0.0;
            double dy = 0.0;
            if (object->class_key == "label" &&
                object->window != ui::kNoWindow &&
                surface_for(form, *object, dx, dy) == &surface) {
                runtime(in).host->refresh_window(object->window);
            }
        }
    }

    // ----- The Paint event (REQ-0290, measured from VB6) -----------------

    // Whether the program paints the surface itself: AutoRedraw is False and
    // there is a handler for its Paint.
    [[nodiscard]] static bool wants_paint(Interpreter& in,
                                          const ControlObject& surface) {
        if (surface.window == ui::kNoWindow || surface.printer != nullptr ||
            !(surface.is_form ? surface.class_key != "mdiform"
                              : surface.class_key == "picturebox") ||
            flag_of(surface, "autoredraw")) {
            return false;
        }
        const auto form = surface.form.lock();
        if (form == nullptr) {
            return false;
        }
        const std::string handler =
            (!surface.is_form                     ? surface.name
             : surface.class_key == "usercontrol" ? std::string{"usercontrol"}
                                                  : std::string{"form"}) +
            "_paint";
        if (current_program().hooks != nullptr &&
            current_program().hooks->has(*form, handler)) {
            return true;
        }
        const auto found = in.class_definitions_.find(form->class_name);
        if (found != in.class_definitions_.end() &&
            found->second.methods.contains(handler)) {
            return true;
        }
        const auto self =
            surface.is_form ? nullptr : surface.self.lock();  // WithEvents
        return self != nullptr && !self->event_sinks.empty();
    }

    // Tells the host whether it is so now.
    static bool update_paints(Interpreter& in, const ControlObject& surface) {
        if (surface.is_user_control_host()) {
            return false;  // the window belongs to the UserControl inside
        }
        const bool wants = wants_paint(in, surface);
        runtime(in).host->set_paints(surface.window, wants);
        return wants;
    }

    // Raises the Paint events that wait for the surface, as Refresh does.
    [[nodiscard]] static bool paint_waiting(Interpreter& in,
                                            const ui::WindowId window) {
        auto& state = runtime(in);
        for (;;) {
            const ui::WindowId taken = state.host->take_paint(window);
            if (taken == ui::kNoWindow) {
                return true;
            }
            if (!dispatch(in, ui::UiEvent{taken, "Paint", {}})) {
                return false;
            }
        }
    }

    // A change that VB6 paints before the statement ends.
    [[nodiscard]] static bool paint_at_once(Interpreter& in,
                                            const ControlObject& surface) {
        const ui::WindowId window = surface.window;
        // Nothing more is exposed: only what waits already.
        runtime(in).host->expose(window, ui::Rect{}, true);
        return paint_waiting(in, window);
    }

    // One Paint: the part that needs it gets the background and the picture,
    // then the program draws, and the controls without a window come over
    // that. `whole`: the surface is painted anyhow.
    [[nodiscard]] static bool paint_now(Interpreter& in, InstanceData& form,
                                        ControlObject& surface,
                                        const bool whole = false) {
        auto& host = *runtime(in).host;
        if (!wants_paint(in, surface)) {
            return true;
        }
        const auto keep = form.shared_from_this();
        const ui::WindowId window = surface.window;
        const auto part =
            host.begin_paint(window, color_of(surface, "backcolor"), whole);
        if (!part.has_value()) {
            return true;
        }
        paint_surface_picture(in, surface);
        // With ClipControls the program may draw anywhere.
        const bool anywhere = flag_of(surface, "clipcontrols");
        if (anywhere) {
            host.unlimit_paint(window);
        }
        const std::string name = surface.is_form ? std::string{} : surface.name;
        const long index = surface.index;
        const unsigned long turn = ++surface.paints;
        std::vector<Value> none;
        const bool good =
            raise_unflushed(in, form, name, index, "paint", none, in.offset_);
        ControlObject* after = control_named(form, name, index);
        if (after == nullptr || after->window != window) {
            return good;  // the handler unloaded it
        }
        paint_lightweights(in, form, *after);
        host.end_paint(window);
        if (!good) {
            return false;
        }
        if (after->paints != turn) {
            return true;  // the handler painted it again, with all of it
        }
        // The UserControls right on the surface are painted with it.
        for (const auto& entry : user_control_hosts(form)) {
            const ControlObject* hosted = control_of(*entry);
            const auto uc =
                hosted != nullptr ? hosted_instance(*hosted) : nullptr;
            ControlObject* inner = uc != nullptr ? control_of(*uc) : nullptr;
            const ControlObject* owner = control_of(form);
            if (inner == nullptr || owner == nullptr ||
                parent_window(form, *owner, *hosted) != window ||
                !flag_of(*hosted, "visible") ||
                (!anywhere && !overlaps(*part, *hosted))) {
                continue;
            }
            // What its window was about to ask for is done with this one.
            host.expose(inner->window, ui::Rect{}, true);
            static_cast<void>(host.take_paint(inner->window));
            if (!paint_now(in, *uc, *inner, true)) {
                return false;
            }
        }
        return true;
    }

    [[nodiscard]] static bool overlaps(const ui::Rect& part,
                                       const ControlObject& control) {
        const double left = number_of(control, "left");
        const double top = number_of(control, "top");
        return left < part.left + part.width &&
               part.left < left + number_of(control, "width") &&
               top < part.top + part.height &&
               part.top < top + number_of(control, "height");
    }

    // The place of a control on its surface, in twips.
    [[nodiscard]] static ui::Rect drawn_place(const ControlObject& object,
                                              const double dx,
                                              const double dy) {
        if (object.class_key == "line") {
            const auto [left, right] =
                std::minmax({number_of(object, "x1"), number_of(object, "x2")});
            const auto [top, bottom] =
                std::minmax({number_of(object, "y1"), number_of(object, "y2")});
            const double edge =
                std::max(1.0, number_of(object, "borderwidth")) * 15.0;
            return ui::Rect{left + dx - edge, top + dy - edge,
                            right - left + 2.0 * edge,
                            bottom - top + 2.0 * edge};
        }
        return ui::Rect{
            number_of(object, "left") + dx, number_of(object, "top") + dy,
            number_of(object, "width"), number_of(object, "height")};
    }

    // `member` of a control drawn on `surface` (or a Label) changed: where it
    // was and is has to be painted again.
    static void expose_control(Interpreter& in, ControlObject& self,
                               const std::string& member,
                               const Value& old_value,
                               const ControlObject& surface, const double dx,
                               const double dy) {
        const Value now = self.values[member];
        if (now == old_value) {
            return;
        }
        auto& host = *runtime(in).host;
        if (self.class_key == "image" && !is_geometry_member(self, member)) {
            // Its size may have changed with its picture.
            host.expose(surface.window, std::nullopt, false);
            return;
        }
        host.expose(surface.window, drawn_place(self, dx, dy), false);
        if (is_geometry_member(self, member) && is_number(old_value)) {
            self.values[member] = old_value;
            host.expose(surface.window, drawn_place(self, dx, dy), false);
            self.values[member] = now;
        }
    }

    // The surface of a control that VB6 draws on it, when the program paints
    // that surface.
    [[nodiscard]] static ControlObject* painted_surface(
        Interpreter& in, const ControlObject& self, double& dx, double& dy) {
        if (!is_lightweight(self) && self.class_key != "label") {
            return nullptr;
        }
        const auto owner = self.form.lock();
        ControlObject* surface =
            owner != nullptr ? surface_for(*owner, self, dx, dy) : nullptr;
        return surface != nullptr && wants_paint(in, *surface) ? surface
                                                               : nullptr;
    }

    // Queues `surface` for one repaint at the next flush_repaints.
    static void mark_dirty(Interpreter& in,
                           const std::shared_ptr<InstanceData>& form,
                           const ControlObject& surface) {
        auto& dirty = runtime(in).dirty;
        for (const auto& entry : dirty) {
            if (entry.second == surface.window && entry.first.lock() == form) {
                return;
            }
        }
        dirty.emplace_back(form, surface.window);
        // (A control in another program runs when its host is told so.)
        runtime(in).host->something_waits();
    }

    // Performs the repaints queued by mark_dirty.
    static void flush_repaints(Interpreter& in) {
        auto& state = runtime(in);
        while (!state.dirty.empty()) {
            auto pending = std::move(state.dirty);
            state.dirty.clear();
            for (const auto& entry : pending) {
                const auto form = entry.first.lock();
                if (!form) {
                    continue;
                }
                ControlObject* found = control_of(*form);
                if (found != nullptr && found->window != entry.second) {
                    found = nullptr;
                }
                for_each_control(*form, [&](ControlObject& object) {
                    if (object.window == entry.second) {
                        found = &object;
                    }
                });
                if (found != nullptr && wants_paint(in, *found)) {
                    state.host->expose(found->window, std::nullopt, false);
                } else if (found != nullptr) {
                    repaint_surface(in, *form, *found);
                }
            }
        }
    }

    // Repaints every surface that holds a lightweight control.
    static void repaint_lightweight_surfaces(Interpreter& in,
                                             InstanceData& form) {
        std::vector<ControlObject*> surfaces;
        for_each_control(form, [&](ControlObject& object) {
            if (!paints_on_surface(form, object)) {
                return;
            }
            double dx = 0.0;
            double dy = 0.0;
            ControlObject* surface = surface_for(form, object, dx, dy);
            if (surface != nullptr &&
                std::find(surfaces.begin(), surfaces.end(), surface) ==
                    surfaces.end()) {
                surfaces.push_back(surface);
            }
        });
        for (ControlObject* surface : surfaces) {
            repaint_surface(in, form, *surface);
        }
    }

    // ----- Drawing surfaces (forms and picture boxes) -------------------

    [[nodiscard]] static bool is_surface(const ControlObject& object) {
        return object.is_form || object.class_key == "picturebox" ||
               object.printer != nullptr;
    }

    // The drawable area in twips.
    // The twips a picture box's border takes from its Width and Height (a 3D
    // fixed single border, the default, is 60; flat is 30; none is 0).
    [[nodiscard]] static double border_inset(const ControlObject& object) {
        if (object.is_form || object.class_key != "picturebox") {
            return 0.0;
        }
        return 2.0 * edge_width(object);
    }
    // Forms and MDI forms have a frame around their client area; a user
    // control, property page or document has none.
    [[nodiscard]] static bool has_frame(const ControlObject& object) {
        return object.is_form &&
               (object.class_key == "form" || object.class_key == "mdiform");
    }
    [[nodiscard]] static double form_client(const ControlObject& object,
                                            const std::string& client,
                                            const std::string& whole) {
        return has_frame(object) || !object.values.contains(whole)
                   ? number_of(object, client)
                   : number_of(object, whole);
    }
    [[nodiscard]] static double client_width(const ControlObject& object) {
        if (object.printer != nullptr) {
            return std::max(object.printer->page_width(), 1.0);
        }
        if (!object.is_form) {
            return std::max(number_of(object, "width") - border_inset(object),
                            1.0);
        }
        return std::max(form_client(object, "clientwidth", "width"), 1.0);
    }
    [[nodiscard]] static double client_height(const ControlObject& object) {
        if (object.printer != nullptr) {
            return std::max(object.printer->page_height(), 1.0);
        }
        if (!object.is_form) {
            return std::max(number_of(object, "height") - border_inset(object),
                            1.0);
        }
        return std::max(form_client(object, "clientheight", "height"), 1.0);
    }

    // Twips in one unit of a ScaleMode (x and y differ for characters).
    [[nodiscard]] static double unit_x(const long mode) {
        switch (mode) {
            case 2:
                return 20.0;
            case 3:
                return 15.0;
            case 4:
                return 120.0;
            case 5:
                return 1440.0;
            case 6:
                return 56.6929;
            case 7:
                return 566.929;
            default:
                return 1.0;
        }
    }
    [[nodiscard]] static double unit_y(const long mode) {
        return mode == 4 ? 240.0 : unit_x(mode);
    }

    struct Scale {
        double left{0};
        double top{0};
        double width{1};
        double height{1};
    };

    [[nodiscard]] static Scale scale_of(const ControlObject& object) {
        const long mode = static_cast<long>(number_of(object, "scalemode"));
        Scale scale;
        if (mode == 0) {
            scale.left = number_of(object, "scaleleft");
            scale.top = number_of(object, "scaletop");
            scale.width = number_of(object, "scalewidth");
            scale.height = number_of(object, "scaleheight");
            if (scale.width == 0.0) {
                scale.width = client_width(object);
            }
            if (scale.height == 0.0) {
                scale.height = client_height(object);
            }
            return scale;
        }
        scale.width = client_width(object) / unit_x(mode);
        scale.height = client_height(object) / unit_y(mode);
        return scale;
    }

    [[nodiscard]] static double to_twips_x(const ControlObject& object,
                                           const double x) {
        const Scale scale = scale_of(object);
        return (x - scale.left) * client_width(object) / scale.width;
    }
    [[nodiscard]] static double to_twips_y(const ControlObject& object,
                                           const double y) {
        const Scale scale = scale_of(object);
        return (y - scale.top) * client_height(object) / scale.height;
    }
    // A distance in the units of the control's container, in twips.
    static void container_twips(const ControlObject& control, double& x,
                                double& y) {
        const auto form = control.form.lock();
        const ControlObject* owner =
            form != nullptr ? control_of(*form) : nullptr;
        if (owner == nullptr) {
            return;
        }
        const Scale scale = scale_of(*owner);
        if (scale.width != 0.0 && scale.height != 0.0) {
            x *= client_width(*owner) / scale.width;
            y *= client_height(*owner) / scale.height;
        }
    }
    [[nodiscard]] static double from_twips_x(const ControlObject& object,
                                             const double twips) {
        const Scale scale = scale_of(object);
        const double width = client_width(object);
        return width == 0.0 ? 0.0 : scale.left + twips * scale.width / width;
    }
    [[nodiscard]] static double from_twips_y(const ControlObject& object,
                                             const double twips) {
        const Scale scale = scale_of(object);
        const double height = client_height(object);
        return height == 0.0 ? 0.0 : scale.top + twips * scale.height / height;
    }

    [[nodiscard]] static ui::FontSpec font_of(const ControlObject& object) {
        ui::FontSpec font;
        const auto name = object.values.find("fontname");
        if (name != object.values.end() &&
            std::holds_alternative<std::string>(name->second)) {
            font.name = std::get<std::string>(name->second);
        }
        const double size = number_of(object, "fontsize");
        if (size > 0.0) {
            font.size = size;
        }
        font.bold = flag_of(object, "fontbold");
        font.italic = flag_of(object, "fontitalic");
        font.underline = flag_of(object, "fontunderline");
        font.strikethrough = flag_of(object, "fontstrikethru");
        return font;
    }

    // A VB color value as 0x00BBGGRR; system colors map to stock values.
    [[nodiscard]] static long resolve_color(const long color) {
        if ((color & 0x80000000L) == 0 || color >= 0) {
            return color & 0xFFFFFFL;
        }
        // The index of the Windows system color (VB's vbScrollBars to
        // vbInfoBackground), as the classic Windows palette has it: caption
        // text is white (Windows 11 reports black, which turns Capture King's
        // checkerboard, built from &H80000009 and &H80000007, all black).
        const auto rgb = [](const long r, const long g, const long b) {
            return r | (g << 8) | (b << 16);
        };
        const long palette[] = {
            rgb(200, 200, 200), rgb(0, 0, 0),       rgb(153, 180, 209),
            rgb(191, 205, 219), rgb(240, 240, 240), rgb(255, 255, 255),
            rgb(100, 100, 100), rgb(0, 0, 0),       rgb(0, 0, 0),
            rgb(255, 255, 255), rgb(180, 180, 180), rgb(244, 247, 252),
            rgb(171, 171, 171), rgb(51, 153, 255),  rgb(255, 255, 255),
            rgb(240, 240, 240), rgb(160, 160, 160), rgb(109, 109, 109),
            rgb(0, 0, 0),       rgb(67, 78, 84),    rgb(255, 255, 255),
            rgb(105, 105, 105), rgb(227, 227, 227), rgb(0, 0, 0),
            rgb(255, 255, 225)};
        const auto index = static_cast<std::size_t>(
            static_cast<unsigned long>(color) & 0xFFUL);
        return index < std::size(palette) ? palette[index] : 0xC0C0C0;
    }
    [[nodiscard]] static long color_of(const ControlObject& object,
                                       const std::string& key) {
        return resolve_color(static_cast<long>(number_of(object, key)));
    }

    static void draw_op(Interpreter& in, ControlObject& surface,
                        const ui::DrawOp& operation) {
        if (surface.printer != nullptr) {
            if (!surface.printer->draw(operation)) {
                surface.printer_failed = true;
            }
            return;
        }
        if (surface.window != ui::kNoWindow) {
            runtime(in).host->draw(surface.window, operation);
        }
    }

    // A drawing method of the program (PSet, Line, Circle, Print,
    // PaintPicture): with AutoRedraw False it shows at once, as in VB6.
    static void program_draw(Interpreter& in, ControlObject& surface,
                             ui::DrawOp operation) {
        operation.immediate = !flag_of(surface, "autoredraw");
        draw_op(in, surface, operation);
    }

    [[nodiscard]] static ui::DrawOp base_op(const ControlObject& surface,
                                            const char* kind) {
        ui::DrawOp operation;
        operation.kind = kind;
        operation.color = color_of(surface, "forecolor");
        operation.fill_color = color_of(surface, "fillcolor");
        operation.fill_style =
            static_cast<int>(number_of(surface, "fillstyle"));
        operation.draw_width =
            std::max(1, static_cast<int>(number_of(surface, "drawwidth")));
        operation.draw_style =
            static_cast<int>(number_of(surface, "drawstyle"));
        operation.font = font_of(surface);
        return operation;
    }

    // The size of `text` in twips on the surface.
    [[nodiscard]] static ui::TextMetrics measure(Interpreter& in,
                                                 const ControlObject& surface,
                                                 const std::string& text,
                                                 const ui::FontSpec& font) {
        if (surface.printer != nullptr) {
            return surface.printer->measure_text(text, font);
        }
        return runtime(in).host->measure_text(surface.window, text, font);
    }

    // Text at CurrentX/CurrentY; advances the current position.
    [[nodiscard]] static bool surface_print(Interpreter& in,
                                            ControlObject& surface,
                                            const std::string& text,
                                            const bool newline) {
        if (!touch_ok(in, surface)) {
            return false;
        }
        auto& state = runtime(in);
        const ui::FontSpec font = font_of(surface);
        const Scale scale = scale_of(surface);
        double current_x = number_of(surface, "currentx");
        double current_y = number_of(surface, "currenty");
        std::size_t start = 0;
        while (start <= text.size()) {
            auto end = text.find('\n', start);
            const bool last = end == std::string::npos;
            if (last) {
                end = text.size();
            }
            const std::string line = text.substr(start, end - start);
            const bool terminated = !last || newline;
            if (!line.empty() || terminated) {
                ui::DrawOp operation = base_op(surface, "text");
                operation.x1 = to_twips_x(surface, current_x);
                operation.y1 = to_twips_y(surface, current_y);
                operation.text = line;
                operation.back_color = color_of(surface, "backcolor");
                const auto metrics = measure(in, surface, line, font);
                if (!line.empty()) {
                    program_draw(in, surface, operation);
                }
                if (terminated) {
                    current_x = scale.left;
                    current_y =
                        from_twips_y(surface, operation.y1 + metrics.height);
                } else {
                    current_x =
                        from_twips_x(surface, operation.x1 + metrics.width);
                }
            }
            if (last) {
                break;
            }
            start = end + 1U;
        }
        surface.values["currentx"] = Value{static_cast<float>(current_x)};
        surface.values["currenty"] = Value{static_cast<float>(current_y)};
        if (surface.printer != nullptr) {
            surface.printer->print_text(text, newline);
            return true;
        }
        // The headless host also echoes printed text to the console, so
        // scripted runs can be checked from their output.
        if (state.headless != nullptr) {
            if (in.has_output_line_ && !in.output_line_open_) {
                in.output_.push_back('\n');
            }
            in.output_ += text;
            in.has_output_line_ = true;
            in.output_line_open_ = !newline;
        }
        return true;
    }

    [[nodiscard]] static bool touch_ok(Interpreter& in,
                                       ControlObject& surface) {
        NativeFailure failure;
        return touch(in, surface, failure);
    }

    // Whether a form has no client area left (it is minimized), or a
    // UserControl no size.
    [[nodiscard]] static bool is_flat(const ControlObject& form,
                                      const std::string& side) {
        if (form.class_key == "usercontrol") {
            const char* whole = side == "clientwidth" ? "width" : "height";
            return form.values.contains(whole) && number_of(form, whole) <= 0.0;
        }
        return has_frame(form) && number_of(form, side) <= 0.0;
    }

    // Computed surface properties (ScaleLeft, ...); false for other members.
    [[nodiscard]] static bool surface_get(const ControlObject& self,
                                          const std::string& member,
                                          Value& result) {
        const Scale scale = scale_of(self);
        if (member == "scaleleft") {
            result = Value{static_cast<float>(scale.left)};
        } else if (member == "scaletop") {
            result = Value{static_cast<float>(scale.top)};
        } else if (member == "scalewidth") {
            result = Value{static_cast<float>(
                self.class_key == "mdiform"    ? self.mdi_width
                : is_flat(self, "clientwidth") ? 0.0
                                               : scale.width)};
        } else if (member == "scaleheight") {
            result = Value{static_cast<float>(
                self.class_key == "mdiform"     ? self.mdi_height
                : is_flat(self, "clientheight") ? 0.0
                                                : scale.height)};
        } else {
            return false;
        }
        return true;
    }

    [[nodiscard]] static bool surface_put(ControlObject& self,
                                          const std::string& member,
                                          const Value& value,
                                          NativeFailure& failure) {
        if (member == "scalemode") {
            const auto mode = whole_value(value);
            if (!mode.has_value() || *mode < 0 || *mode > 7) {
                failure = NativeFailure{380, "Invalid property value"};
                return true;
            }
            self.values["scalemode"] = Value{static_cast<Int16>(*mode)};
            self.values["scaleleft"] = Value{0.0F};
            self.values["scaletop"] = Value{0.0F};
            return true;
        }
        if (member == "scaleleft" || member == "scaletop" ||
            member == "scalewidth" || member == "scaleheight") {
            if (!is_number(value)) {
                failure = NativeFailure{13, "Type mismatch"};
                return true;
            }
            if ((member == "scalewidth" || member == "scaleheight") &&
                as_double(value) == 0.0) {
                failure = NativeFailure{380, "Invalid property value"};
                return true;
            }
            const Scale scale = scale_of(self);
            self.values["scaleleft"] = Value{static_cast<float>(scale.left)};
            self.values["scaletop"] = Value{static_cast<float>(scale.top)};
            self.values["scalewidth"] = Value{static_cast<float>(scale.width)};
            self.values["scaleheight"] =
                Value{static_cast<float>(scale.height)};
            self.values[member] = Value{static_cast<float>(as_double(value))};
            self.values["scalemode"] = Value{Int16{0}};
            return true;
        }
        return false;
    }

    // Methods of a drawing surface; false when `member` is not one.
    [[nodiscard]] static bool surface_method(
        Interpreter& in, ControlObject& surface, const std::string& member,
        std::vector<CallArgument>& arguments, Value& result,
        NativeFailure& failure) {
        const auto number_at = [&](const std::size_t index,
                                   const double fallback) {
            if (index < arguments.size() && !arguments[index].omitted &&
                is_number(arguments[index].value)) {
                return as_double(arguments[index].value);
            }
            return fallback;
        };
        if (member == "cls") {
            ui::DrawOp operation = base_op(surface, "cls");
            operation.color = color_of(surface, "backcolor");
            draw_op(in, surface, operation);
            paint_surface_picture(in, surface);
            if (const auto owner = surface.form.lock()) {
                // Lightweight controls are part of the surface, not drawings.
                std::vector<ControlObject*> lightweights;
                for_each_control(*owner, [&](ControlObject& object) {
                    if (paints_on_surface(*owner, object)) {
                        lightweights.push_back(&object);
                    }
                });
                for (ControlObject* object : lightweights) {
                    double dx = 0.0;
                    double dy = 0.0;
                    if (surface_for(*owner, *object, dx, dy) == &surface) {
                        paint_lightweight(in, surface, *object, dx, dy);
                    }
                }
            }
            if (!flag_of(surface, "autoredraw") &&
                surface.window != ui::kNoWindow && !wants_paint(in, surface)) {
                // The screen is cleared at once, as in VB6.
                runtime(in).host->refresh_window(surface.window);
            }
            const Scale scale = scale_of(surface);
            surface.values["currentx"] = Value{static_cast<float>(scale.left)};
            surface.values["currenty"] = Value{static_cast<float>(scale.top)};
            result = Value{Empty{}};
            return true;
        }
        if (member == "textwidth" || member == "textheight") {
            if (arguments.empty()) {
                failure = NativeFailure{450, "Wrong number of arguments"};
                return true;
            }
            const auto metrics = measure(
                in, surface, text_of(arguments[0].value), font_of(surface));
            result = Value{static_cast<float>(
                member == "textwidth" ? from_twips_x(surface, metrics.width) -
                                            from_twips_x(surface, 0.0)
                                      : from_twips_y(surface, metrics.height) -
                                            from_twips_y(surface, 0.0))};
            return true;
        }
        if (member == "point") {
            if (arguments.size() != 2U) {
                failure = NativeFailure{450, "Wrong number of arguments"};
                return true;
            }
            const auto color = runtime(in).host->pixel(
                surface.window, to_twips_x(surface, number_at(0, 0.0)),
                to_twips_y(surface, number_at(1, 0.0)));
            result = Value{static_cast<Integer>(color.value_or(-1))};
            return true;
        }
        if (member == "paintpicture") {
            PictureObject* picture =
                arguments.empty() ? nullptr : picture_of(arguments[0].value);
            if (picture == nullptr || arguments.size() < 3U) {
                failure = NativeFailure{arguments.empty() ? 450 : 13,
                                        arguments.empty() ? "Wrong number of "
                                                            "arguments"
                                                          : "Type mismatch"};
                return true;
            }
            result = Value{Empty{}};
            if (picture->bytes.empty()) {
                return true;
            }
            const double x = to_twips_x(surface, number_at(1, 0.0));
            const double y = to_twips_y(surface, number_at(2, 0.0));
            const double natural_width = himetric_to_twips(picture->info.width);
            const double natural_height =
                himetric_to_twips(picture->info.height);
            const Scale scale = scale_of(surface);
            const auto width_of = [&](const std::size_t index,
                                      const double fallback) {
                return index < arguments.size() && !arguments[index].omitted &&
                               is_number(arguments[index].value)
                           ? as_double(arguments[index].value) *
                                 client_width(surface) / scale.width
                           : fallback;
            };
            const auto height_of = [&](const std::size_t index,
                                       const double fallback) {
                return index < arguments.size() && !arguments[index].omitted &&
                               is_number(arguments[index].value)
                           ? as_double(arguments[index].value) *
                                 client_height(surface) / scale.height
                           : fallback;
            };
            ui::DrawOp operation;
            operation.kind = "picture";
            operation.picture =
                surface.printer != nullptr ? 0 : host_picture(in, *picture);
            operation.x1 = x;
            operation.y1 = y;
            operation.x2 = width_of(3, natural_width);
            operation.y2 = height_of(4, natural_height);
            if (arguments.size() > 5U && !arguments[5].omitted) {
                operation.has_source = true;
                operation.source_x = width_of(5, 0.0);
                operation.source_y = height_of(6, 0.0);
                operation.source_width = width_of(7, natural_width);
                operation.source_height = height_of(8, natural_height);
            }
            if (surface.printer != nullptr) {
                if (!surface.printer->draw_picture(picture->bytes, operation)) {
                    surface.printer_failed = true;
                }
                return true;
            }
            program_draw(in, surface, operation);
            return true;
        }
        if (member == "scalex" || member == "scaley") {
            const double value = number_at(0, 0.0);
            const double from_mode = number_at(1, scale_mode_of(surface));
            const double to_mode = number_at(2, 1.0);
            const bool horizontal = member == "scalex";
            const auto unit = [&](const double mode) {
                if (mode == 0.0) {
                    const Scale scale = scale_of(surface);
                    return horizontal ? client_width(surface) / scale.width
                                      : client_height(surface) / scale.height;
                }
                return horizontal ? unit_x(static_cast<long>(mode))
                                  : unit_y(static_cast<long>(mode));
            };
            result = Value{
                static_cast<float>(value * unit(from_mode) / unit(to_mode))};
            return true;
        }
        return false;
    }

    // ----- The Printer object (REQ-0321) ---------------------------------

    // Whether `Printer` and `Printers` reach the system's printers: a
    // program shown in real windows or on the text screen does; headless and
    // scripted runs (the tests) print on the virtual printer. WFC_PRINTER set
    // to "system" or "virtual" decides instead.
    [[nodiscard]] static bool system_printing(const Interpreter& in) {
        const std::string choice =
            lower_text(Interpreter::environment_variable("WFC_PRINTER"));
        if (choice == "virtual") {
            return false;
        }
        if (choice == "system") {
            return true;
        }
        return (in.ui_mode_ == "win32" || in.ui_mode_ == "text") &&
               in.ui_script_.empty();
    }

    // The file WFC_PRINTER_OUTPUT names, which documents are written to
    // instead of the printer's port (a PDF with "Microsoft Print to PDF").
    [[nodiscard]] static std::string printer_output() {
        return Interpreter::environment_variable("WFC_PRINTER_OUTPUT");
    }

    // The name a print job has in the queue: App.Title, as in VB6.
    [[nodiscard]] static std::string document_name(const Interpreter& in) {
        const auto title = in.app_properties_.find("title");
        return title != in.app_properties_.end() && !title->second.empty()
                   ? title->second
                   : std::string{"WFC"};
    }

    // `PrintForm`: the form's image on the current page of the Printer, which
    // then moves to a new page. The virtual printer notes the form instead.
    [[nodiscard]] static bool print_form(Interpreter& in, ControlObject& form,
                                         NativeFailure& failure) {
        const auto global = in.find_variable("printer");
        ControlObject* printer =
            global.value != nullptr ? control_of(*global.value) : nullptr;
        if (printer == nullptr || printer->printer == nullptr) {
            return true;
        }
        ui::PrinterDevice& device = *printer->printer;
        const double width = client_width(form);
        const double height = client_height(form);
        if (device.hdc() == 0) {
            device.print_text(
                "[form " + form.display_name + " " +
                    std::to_string(static_cast<long>(width)) + "x" +
                    std::to_string(static_cast<long>(height)) + " twips]",
                true);
            return true;
        }
        const std::string bytes =
            form.window != ui::kNoWindow
                ? runtime(in).host->surface_image(form.window)
                : std::string{};
        ui::DrawOp operation;
        operation.kind = "picture";
        operation.x2 = width;
        operation.y2 = height;
        if ((!bytes.empty() && !device.draw_picture(bytes, operation)) ||
            !device.new_page()) {
            failure = NativeFailure{482, "Printer error"};
        }
        printer_home(*printer);
        return true;
    }

    [[nodiscard]] static const ui::PrinterSetting* printer_setting(
        const std::string& member) {
        static const std::map<std::string, ui::PrinterSetting> settings = {
            {"copies", ui::PrinterSetting::copies},
            {"orientation", ui::PrinterSetting::orientation},
            {"papersize", ui::PrinterSetting::paper_size},
            {"paperbin", ui::PrinterSetting::paper_bin},
            {"colormode", ui::PrinterSetting::color_mode},
            {"duplex", ui::PrinterSetting::duplex},
            {"printquality", ui::PrinterSetting::print_quality},
            {"zoom", ui::PrinterSetting::zoom}};
        const auto found = settings.find(member);
        return found == settings.end() ? nullptr : &found->second;
    }

    // A new page or document starts at the top-left corner.
    static void printer_home(ControlObject& self) {
        const Scale scale = scale_of(self);
        self.values["currentx"] = Value{static_cast<float>(scale.left)};
        self.values["currenty"] = Value{static_cast<float>(scale.top)};
    }

    // The members of a Printer that are not those of a drawing surface;
    // false for the others.
    [[nodiscard]] static bool printer_get(Interpreter& in, ControlObject& self,
                                          const std::string& member,
                                          std::vector<CallArgument>& arguments,
                                          Value& result,
                                          NativeFailure& failure) {
        ui::PrinterDevice& device = *self.printer;
        if (member == "devicename") {
            result = Value{device.info().name};
        } else if (member == "drivername") {
            result = Value{device.info().driver};
        } else if (member == "port") {
            result = Value{device.info().port};
        } else if (member == "hdc") {
            result = Value{static_cast<Integer>(device.hdc())};
        } else if (member == "page") {
            result = Value{static_cast<Int16>(device.page())};
        } else if (member == "width" || member == "height") {
            result = Value{static_cast<Integer>(
                std::lround(member == "width" ? device.paper_width()
                                              : device.paper_height()))};
        } else if (member == "twipsperpixelx") {
            result = Value{static_cast<float>(1440.0 / device.dpi_x())};
        } else if (member == "twipsperpixely") {
            result = Value{static_cast<float>(1440.0 / device.dpi_y())};
        } else if (const auto* setting = printer_setting(member)) {
            const long value = device.setting(*setting);
            result = member == "zoom" ? Value{static_cast<Integer>(value)}
                                      : Value{static_cast<Int16>(value)};
        } else if (member == "fontcount") {
            result = Value{static_cast<Int16>(device.fonts().size())};
        } else if (member == "fonts") {
            const auto names = device.fonts();
            const auto index = arguments.size() == 1U
                                   ? whole_value(arguments[0].value)
                                   : std::nullopt;
            if (!index.has_value() || *index < 0 ||
                static_cast<std::size_t>(*index) >= names.size()) {
                failure = NativeFailure{381, "Invalid property array index"};
                return true;
            }
            result = Value{names[static_cast<std::size_t>(*index)]};
        } else if (member == "newpage") {
            result = Value{Empty{}};
            if (!device.new_page() || self.printer_failed) {
                failure = NativeFailure{482, "Printer error"};
            }
            printer_home(self);
        } else if (member == "enddoc") {
            result = Value{Empty{}};
            std::vector<std::string> echo;
            const bool done = device.end_doc(echo);
            // The virtual printer shows what it printed in the debug output.
            for (const auto& line : echo) {
                in.debug_output_ += "[Printer] " + line + "\n";
            }
            if (!done || std::exchange(self.printer_failed, false)) {
                failure = NativeFailure{482, "Printer error"};
            }
            printer_home(self);
        } else if (member == "killdoc") {
            result = Value{Empty{}};
            device.kill_doc();
            self.printer_failed = false;
            printer_home(self);
        } else {
            return false;
        }
        return true;
    }

    [[nodiscard]] static bool printer_put(ControlObject& self,
                                          const std::string& member,
                                          const Value& value,
                                          NativeFailure& failure) {
        ui::PrinterDevice& device = *self.printer;
        if (const auto* setting = printer_setting(member)) {
            const auto whole = whole_value(value);
            if (!whole.has_value()) {
                failure = NativeFailure{13, "Type mismatch"};
            } else if (!device.set_setting(*setting, *whole)) {
                failure = NativeFailure{380, "Invalid property value"};
            }
            return true;
        }
        if (member == "width" || member == "height") {
            if (!is_number(value)) {
                failure = NativeFailure{13, "Type mismatch"};
                return true;
            }
            const double size = as_double(value);
            if (!device.set_paper(
                    member == "width" ? size : device.paper_width(),
                    member == "height" ? size : device.paper_height())) {
                failure = NativeFailure{380, "Invalid property value"};
            }
            return true;
        }
        if (member == "devicename" || member == "drivername" ||
            member == "port" || member == "page" || member == "hdc" ||
            member == "twipsperpixelx" || member == "twipsperpixely" ||
            member == "fontcount") {
            failure = NativeFailure{383, "Property is read-only"};
            return true;
        }
        return false;
    }

    [[nodiscard]] static double scale_mode_of(const ControlObject& object) {
        return number_of(object, "scalemode");
    }

    // A Boolean property's value, falling back to its design-time default.
    [[nodiscard]] static bool flag_of(const ControlObject& object,
                                      const std::string& key) {
        const auto found = object.values.find(key);
        if (found != object.values.end()) {
            if (const auto* value = std::get_if<bool>(&found->second)) {
                return *value;
            }
        }
        if (const auto fallback = property_default(object.class_key, key)) {
            if (const auto* value = std::get_if<bool>(&*fallback)) {
                return *value;
            }
        }
        return false;
    }

    [[nodiscard]] static Value* find_control(InstanceData& form,
                                             const std::string& name) {
        const auto found = form.fields.variables.find(name);
        return found == form.fields.variables.end() ? nullptr : &found->second;
    }

    // The ControlObject for `name` (and `index` of a control array).
    [[nodiscard]] static ControlObject* control_named(InstanceData& form,
                                                      const std::string& name,
                                                      const long index) {
        if (name.empty()) {
            return control_of(form);
        }
        Value* value = find_control(form, name);
        if (value == nullptr) {
            return nullptr;
        }
        if (auto* direct = control_of(*value)) {
            return direct;
        }
        const auto* holder = std::get_if<ObjectInstance>(value);
        if (holder == nullptr) {
            return nullptr;
        }
        auto* array = dynamic_cast<ControlArray*>(holder->data->native.get());
        if (array == nullptr) {
            return nullptr;
        }
        const auto element = array->elements.find(index);
        return element == array->elements.end() ? nullptr
                                                : control_of(element->second);
    }

    [[nodiscard]] static Value event_value(const ui::EventArgument& argument,
                                           const std::string& type) {
        double number = 0.0;
        std::string text;
        bool is_text = false;
        if (const auto* integer = std::get_if<long>(&argument)) {
            number = static_cast<double>(*integer);
        } else if (const auto* real = std::get_if<double>(&argument)) {
            number = *real;
        } else {
            text = std::get<std::string>(argument);
            is_text = true;
        }
        if (type == "String" || is_text) {
            return Value{is_text
                             ? text
                             : std::to_string(static_cast<long long>(number))};
        }
        if (type == "Integer") {
            return Value{static_cast<Int16>(number)};
        }
        if (type == "Long") {
            return Value{static_cast<Integer>(number)};
        }
        if (type == "Single") {
            return Value{static_cast<float>(number)};
        }
        if (type == "Boolean") {
            return Value{number != 0.0};
        }
        return Value{number};
    }

    // Raises `event` of `control` ("" for the form) by running its handler.
    // Raises an event; the surfaces its handler changed are repainted once
    // the handler is done.
    [[nodiscard]] static bool raise(Interpreter& in, InstanceData& form,
                                    const std::string& control,
                                    const long index, const std::string& event,
                                    std::vector<Value>& arguments,
                                    const std::size_t offset) {
        const bool ok =
            raise_unflushed(in, form, control, index, event, arguments, offset);
        flush_repaints(in);
        return ok;
    }

    [[nodiscard]] static bool raise_unflushed(
        Interpreter& in, InstanceData& form, const std::string& control,
        const long index, const std::string& event,
        std::vector<Value>& arguments, const std::size_t offset) {
        const auto class_iterator = in.class_definitions_.find(form.class_name);
        if (class_iterator == in.class_definitions_.end() || !in.execute_) {
            return true;
        }
        const ControlObject* form_object = control_of(form);
        const std::string prefix =
            control.empty()
                ? (form_object != nullptr && form_object->class_key == "mdiform"
                       ? "mdiform"
                   : form_object != nullptr &&
                           form_object->class_key == "usercontrol"
                       ? "usercontrol"
                       : "form")
                : control;
        const std::string handler = prefix + "_" + event;
        const auto method = class_iterator->second.methods.find(handler);
        // Handlers of a `WithEvents` variable that holds this control.
        const auto to_sinks = [&]() {
            if (control.empty()) {
                return true;
            }
            ControlObject* source = control_named(form, control, index);
            const auto self = source != nullptr ? source->self.lock() : nullptr;
            if (self == nullptr ||
                (self->event_sinks.empty() && !self->external_sink)) {
                return true;
            }
            std::vector<CallArgument> sink_call;
            for (auto& argument : arguments) {
                sink_call.push_back(
                    CallArgument{argument, &argument, false, {}});
            }
            if (!in.dispatch_event_to_sinks(*self, event, sink_call, offset)) {
                return false;
            }
            // The events of the control itself, not those of its extender.
            const auto* row = source->comctl != nullptr
                                  ? ui::find_event(*source->cls, event)
                                  : nullptr;
            const bool extender = event == "gotfocus" || event == "lostfocus" ||
                                  event == "dragdrop" || event == "dragover" ||
                                  event == "validate";
            if (row == nullptr || extender) {
                return true;
            }
            std::vector<std::string> names{std::string{row->name}};
            for (const auto& parameter : ui::parameters_of(*row)) {
                names.push_back(parameter.name);
            }
            const bool mouse = event == "mousedown" || event == "mouseup" ||
                               event == "mousemove";
            if (!mouse || arguments.size() != 4U) {
                return object_event(in, *self, event, names, arguments, offset);
            }
            // ObjectEvent gives what the control said: pixels, not the scale
            // units of the form.
            auto said = arguments;
            for (std::size_t axis = 0; axis < 2U; ++axis) {
                std::vector<Value> metric{
                    Value{static_cast<Integer>(2U + axis)}};
                const auto dpi =
                    in.evaluate_misc_function("wfcsys", metric, offset);
                if (!dpi.has_value()) {
                    return false;
                }
                said[2U + axis] = Value{static_cast<Integer>(std::lround(
                    runtime(in).mouse_at[axis] * as_double(*dpi) / 1440.0))};
            }
            return object_event(in, *self, event, names, said, offset);
        };
        // The handler may be compiled code.
        if (current_program().hooks != nullptr &&
            current_program().hooks->has(form, handler)) {
            std::vector<CallArgument> compiled_call;
            if (index >= 0) {
                compiled_call.push_back(CallArgument{
                    Value{static_cast<Int16>(index)}, nullptr, false, {}});
            }
            for (auto& argument : arguments) {
                compiled_call.push_back(
                    CallArgument{argument, &argument, false, {}});
            }
            Value ignored{Empty{}};
            NativeFailure failure;
            static_cast<void>(current_program().hooks->get(
                form, handler, compiled_call, ignored, failure));
            if (failure.number != 0) {
                return in.raise_failure(failure, offset);
            }
            return to_sinks();
        }
        if (method == class_iterator->second.methods.end()) {
            return to_sinks();
        }
        std::vector<CallArgument> call;
        if (index >= 0) {
            call.push_back(CallArgument{
                Value{static_cast<Int16>(index)}, nullptr, false, {}});
        }
        for (auto& argument : arguments) {
            call.push_back(CallArgument{argument, &argument, false, {}});
        }
        const auto keep = form.shared_from_this();
        const auto held = in.held_objects_.size();
        return in.invoke_definition(method->second, handler, std::move(call),
                                    offset, class_iterator->second.source,
                                    keep.get())
                   .has_value() &&
               in.release_held_objects(held) && to_sinks();
    }

    // The event's arguments converted per the event table.
    [[nodiscard]] static std::vector<Value> table_arguments(
        const ControlObject& source, const std::string& event,
        const std::vector<ui::EventArgument>& raw) {
        std::vector<Value> arguments;
        if (const auto* row = ui::find_event(*source.cls, event)) {
            const auto parameters = ui::parameters_of(*row);
            for (std::size_t i = 0; i < parameters.size(); ++i) {
                arguments.push_back(
                    i < raw.size() ? event_value(raw[i], parameters[i].type)
                                   : default_for_type(parameters[i].type));
            }
        }
        return arguments;
    }

    // Raises an event with arguments converted per the event table.
    [[nodiscard]] static bool raise_table_event(
        Interpreter& in, ControlObject& source, const std::string& event,
        const std::vector<ui::EventArgument>& raw, const std::size_t offset) {
        const auto form = source.form.lock();
        if (form == nullptr) {
            return true;
        }
        auto arguments = table_arguments(source, event, raw);
        return raise(in, *form, source.is_form ? std::string{} : source.name,
                     source.index, lower_text(event), arguments, offset);
    }

    static void bind(Interpreter& in, ControlObject& object) {
        if (object.window == ui::kNoWindow) {
            return;
        }
        WindowBinding binding;
        binding.form = object.form;
        binding.control = object.is_form ? std::string{} : object.name;
        binding.index = object.index;
        runtime(in).bindings[object.window] = std::move(binding);
    }

    // The host window a control is a child of: its frame or picture box,
    // else the form.
    [[nodiscard]] static ui::WindowId parent_window(
        InstanceData& form, const ControlObject& form_object,
        const ControlObject& object) {
        if (!object.container.empty()) {
            const ControlObject* holder =
                control_named(form, object.container, object.container_index);
            if (holder != nullptr && holder->window != ui::kNoWindow) {
                return holder->window;
            }
        }
        return form_object.window;
    }

    // `Set control.Container = holder`: the control goes to another frame or
    // picture box of its form, or to the form. It keeps its place and size in
    // twips, as VB6 does.
    static void move_into(Interpreter& in, ControlObject& self,
                          const Value& value, NativeFailure& failure) {
        const auto form = self.form.lock();
        ControlObject* owner = form != nullptr ? control_of(*form) : nullptr;
        ControlObject* holder = control_of(value);
        bool usable = owner != nullptr && holder != nullptr &&
                      (holder == owner || holder->class_key == "frame" ||
                       holder->class_key == "picturebox") &&
                      holder->form.lock() == form;
        // Nor into itself or something inside it.
        const ControlObject* at = holder;
        while (usable && at != nullptr && at != owner) {
            usable = at != &self;
            at = at->container.empty()
                     ? nullptr
                     : control_named(*form, at->container, at->container_index);
        }
        if (!usable) {
            failure = NativeFailure{425, "Invalid object use"};
            return;
        }
        self.container = holder == owner ? std::string{} : holder->name;
        self.container_index = holder == owner ? -1L : holder->index;
        if (self.window == ui::kNoWindow || owner->window == ui::kNoWindow) {
            return;
        }
        auto& host = *runtime(in).host;
        host.set_parent(self.window, parent_window(*form, *owner, self));
        mirror_all(in, self);
        repaint_lightweight_surfaces(in, *form);
    }

    // Whether the host shows the edge of this control's BorderStyle.
    [[nodiscard]] static bool has_host_border(const ControlObject& object) {
        return object.class_key == "textbox" || object.class_key == "label" ||
               object.class_key == "picturebox" ||
               object.class_key == "usercontrol" || object.class_key == "ole" ||
               object.class_key == "frame";
    }
    static void push_border(Interpreter& in, const ControlObject& object) {
        // (How VB6 shows a flat UserControl was not measured.)
        const bool line = is_flat(object) && object.class_key != "usercontrol";
        runtime(in).host->set_border(object.window,
                                     number_of(object, "borderstyle") == 0.0
                                         ? ui::Edge::none
                                     : line ? ui::Edge::line
                                            : ui::Edge::sunken);
    }
    // The end of the host kind of a text box without the sunken edge.
    [[nodiscard]] static std::string text_edge(const ControlObject& object) {
        return number_of(object, "borderstyle") == 0.0
                   ? std::string{ui::kPlainEdge}
               : is_flat(object) ? std::string{ui::kLineEdge}
                                 : std::string{};
    }

    // The host kind of a control: a multi-line text box carries its
    // MultiLine and ScrollBars settings, which fix the window's style.
    [[nodiscard]] static std::string window_kind(const ControlObject& object) {
        if (std::string_view{object.cls->name} == "TextBox" &&
            flag_of(object, "multiline")) {
            return "TextBox:" +
                   std::to_string(
                       static_cast<int>(number_of(object, "scrollbars"))) +
                   text_edge(object);
        }
        if (object.class_key == "textbox") {
            return object.cls->name + text_edge(object);
        }
        if (object.class_key == "listbox") {
            // Check boxes and IntegralHeight are fixed when it is made.
            std::string flags;
            if (checked_list(object)) {
                flags += 'c';
            }
            if (!flag_of(object, "integralheight")) {
                flags += 'n';
            }
            if (!flags.empty()) {
                return "ListBox:" + flags;
            }
        }
        if (object.class_key == "dtpicker") {
            // The check box and the arrows are fixed when the window is made.
            return std::string("DTPicker:") +
                   (flag_of(object, "checkbox") ? "1" : "0") +
                   (flag_of(object, "updown") ? "1" : "0");
        }
        if (object.class_key == "flatscrollbar") {
            // One class for both directions (cc2OrientationVertical is 0); the
            // text host keeps the direction of the creation.
            return number_of(object, "orientation") == 1.0 ? "FlatHScrollBar"
                                                           : "FlatVScrollBar";
        }
        return object.cls->name;
    }
    // Creates the host windows of a form and its controls and applies their
    // property values.
    [[nodiscard]] static bool create_windows(
        Interpreter& in, InstanceData& form, ControlObject& form_object,
        const ui::WindowId container = ui::kNoWindow) {
        auto& host = *runtime(in).host;
        ui::WindowId frame = container;
        if (is_mdi_child(form_object)) {
            // A child form lives inside the MDI form, which loads with it.
            if (const auto parent = mdi_parent(in)) {
                if (ensure_loaded(in, *parent, in.offset_)) {
                    if (const ControlObject* parent_object =
                            control_of(*parent)) {
                        frame = parent_object->window;
                    }
                }
            }
        }
        form_object.window = host.create_window(
            form_object.class_key == "mdiform"       ? "MDIForm"
            : form_object.class_key == "usercontrol" ? "UserControl"
                                                     : "Form",
            frame);
        bind(in, form_object);
        // Creation (z) order, so a container exists before its contents and
        // later controls sit above earlier ones.
        std::vector<ControlObject*> ordered;
        for_each_control(
            form, [&](ControlObject& object) { ordered.push_back(&object); });
        std::sort(ordered.begin(), ordered.end(),
                  [](const ControlObject* a, const ControlObject* b) {
                      return a->order != b->order ? a->order < b->order
                                                  : a->index < b->index;
                  });
        bool created = true;
        for (ControlObject* object : ordered) {
            if (object->is_user_control_host()) {
                created = attach_user_control(in, form, form_object, *object) &&
                          created;
                continue;
            }
            object->window = host.create_window(
                object->is_activex() ? "ActiveX:" + object->activex_clsid
                                     : window_kind(*object),
                parent_window(form, form_object, *object));
            bind(in, *object);
            mirror_all(in, *object);
            if (object->is_activex()) {
                created = attach_activex(in, *object) && created;
            }
        }
        if (has_frame(form_object)) {
            init_form_size(in, form_object);
        }
        mirror_all(in, form_object);
        if (has_frame(form_object)) {
            adopt_place(in, form_object);
            created = align_controls(in, form, nullptr, 0, true) && created;
        }
        return created;
    }

    // Selecting an option button clears the others in the same container;
    // they raise no Click.
    static void clear_option_group(Interpreter& in, InstanceData& form,
                                   const ControlObject& selected) {
        for_each_control(form, [&](ControlObject& other) {
            if (&other != &selected && other.class_key == "optionbutton" &&
                other.container == selected.container &&
                other.container_index == selected.container_index) {
                other.values["value"] = Value{false};
                push_state(in, other);
            }
        });
    }

    // Pushes the check state or scroll range of a control to the host.
    static void push_state(Interpreter& in, ControlObject& object) {
        if (object.window == ui::kNoWindow) {
            return;
        }
        auto& host = *runtime(in).host;
        if (object.class_key == "checkbox" ||
            object.class_key == "optionbutton") {
            const auto found = object.values.find("value");
            long state = 0;
            if (found != object.values.end()) {
                if (const auto* flag = std::get_if<bool>(&found->second)) {
                    state = *flag ? 1 : 0;
                } else if (is_number(found->second)) {
                    state = static_cast<long>(as_double(found->second));
                }
            }
            host.set_value(object.window, state);
        } else if (object.class_key == "menu") {
            host.set_value(object.window, flag_of(object, "checked") ? 1 : 0);
            host.set_menu_window_list(object.window,
                                      flag_of(object, "windowlist"));
            long code = 0;
            long shift = 0;
            static_cast<void>(shortcut_key(object, code, shift));
            host.set_menu_shortcut(object.window, code, shift);
        } else if (object.is_scroll()) {
            host.set_scroll(
                object.window, static_cast<long>(number_of(object, "min")),
                static_cast<long>(number_of(object, "max")),
                static_cast<long>(number_of(object, "value")),
                static_cast<long>(number_of(object, "smallchange")),
                static_cast<long>(number_of(object, "largechange")));
            if (object.class_key == "flatscrollbar") {
                host.set_flat_bar(
                    object.window, number_of(object, "orientation") == 1.0,
                    static_cast<long>(number_of(object, "appearance")),
                    static_cast<long>(number_of(object, "arrows")));
            }
        }
    }

    // Pushes every stored property to the host.
    // Whether the host paints this control's ForeColor and BackColor: labels,
    // text and list controls, and push buttons whose Style is Graphical.
    [[nodiscard]] static bool takes_host_colors(const ControlObject& object) {
        const auto& key = object.class_key;
        if (key == "commandbutton") {
            const auto found = object.values.find("style");
            return found != object.values.end() &&
                   as_double(found->second) == 1.0;
        }
        return key == "label" || key == "textbox" || key == "listbox" ||
               key == "combobox" || key == "checkbox" ||
               key == "optionbutton" || key == "frame" || key == "animation";
    }

    // Whether a control draws its text in a window of its own, whose font
    // the host sets.
    [[nodiscard]] static bool takes_host_font(const ControlObject& object) {
        const auto& key = object.class_key;
        return !object.is_form &&
               (key == "label" || key == "commandbutton" || key == "textbox" ||
                key == "listbox" || key == "combobox" || key == "checkbox" ||
                key == "optionbutton" || key == "frame");
    }

    [[nodiscard]] static bool has_font_values(const ControlObject& object) {
        for (const char* key : {"fontname", "fontsize", "fontbold",
                                "fontitalic", "fontunderline"}) {
            if (object.values.contains(key)) {
                return true;
            }
        }
        return false;
    }

    // An AutoSize label fits its caption (Win32 host only).
    static void autosize_label(Interpreter& in, ControlObject& label) {
        auto& state = runtime(in);
        if (state.headless != nullptr || label.class_key != "label" ||
            !flag_of(label, "autosize") || flag_of(label, "wordwrap") ||
            label.window == ui::kNoWindow) {
            return;
        }
        const auto metrics = state.host->measure_text(
            label.window, text_value(label, "caption"), font_of(label));
        const double edges = 2.0 * edge_width(label);
        label.values["width"] =
            Value{static_cast<float>(metrics.width + edges)};
        label.values["height"] =
            Value{static_cast<float>(metrics.height + edges)};
        state.host->set_bounds(
            label.window,
            ui::Rect{number_of(label, "left"), number_of(label, "top"),
                     number_of(label, "width"), number_of(label, "height")});
    }

    // A control's colors and BackStyle, for the host that paints it.
    static void push_label_style(Interpreter& in, const ControlObject& label) {
        const auto color = [&](const char* key) {
            const auto found = label.values.find(key);
            return found == label.values.end() ? -1L : color_of(label, key);
        };
        const auto style = label.values.find("backstyle");
        bool transparent =
            style != label.values.end() && as_double(style->second) == 0.0;
        if (const auto owner = label.form.lock();
            owner && label_fills_surface(*owner, label)) {
            transparent = true;  // the background is painted on the surface
        }
        runtime(in).host->set_label_style(label.window, color("forecolor"),
                                          color("backcolor"), transparent);
    }

    // The frame a form's properties ask the host for (REQ-0110).
    [[nodiscard]] static ui::FormFrame form_frame(const ControlObject& form) {
        const auto flag = [&form](const char* key) {
            const auto found = form.values.find(key);
            const Value value = found != form.values.end()
                                    ? found->second
                                    : property_default(form.class_key, key)
                                          .value_or(Value{true});
            return std::holds_alternative<bool>(value)
                       ? std::get<bool>(value)
                       : is_number(value) && as_double(value) != 0.0;
        };
        ui::FormFrame frame;
        frame.border_style = static_cast<int>(number_of(form, "borderstyle"));
        if (!form.values.contains("borderstyle")) {
            frame.border_style = 2;
        }
        frame.control_box = flag("controlbox");
        frame.min_button = flag("minbutton");
        frame.max_button = flag("maxbutton");
        frame.moveable = flag("moveable");
        frame.show_in_taskbar = flag("showintaskbar");
        const auto owner = form.form.lock();
        if (owner != nullptr && !is_mdi_child(form)) {
            for_each_control(*owner, [&](const ControlObject& control) {
                frame.menu =
                    frame.menu ||
                    (control.class_key == "menu" && control.container.empty() &&
                     (!control.values.contains("visible") ||
                      flag_of(control, "visible")));
            });
        }
        const bool caption =
            frame.control_box || !text_value(form, "caption").empty();
        if (frame.menu && frame.border_style == 0) {
            frame.border_style = 1;  // a menu bar needs a title bar
        }
        frame.caption = frame.border_style != 0 && caption;
        return frame;
    }

    // ----- The size of a form and its aligned controls (REQ-0110) ---------

    // The twips a form's frame (with its caption and menu bar) adds to its
    // client area, and the least size Windows lets it have, at 96 dots per
    // inch as a VB6-compiled probe measured them; a host with windows
    // reports its own.
    struct FrameSize {
        double width{0.0};
        double height{0.0};
        double least_width{0.0};
        double least_height{0.0};
    };
    [[nodiscard]] static FrameSize frame_size(Interpreter& in,
                                              const ControlObject& object) {
        if (const auto place = runtime(in).host->form_place(object.window)) {
            return {place->frame_width, place->frame_height, 0.0, 0.0};
        }
        const ui::FormFrame frame = form_frame(object);
        if (frame.border_style == 0) {
            return {};
        }
        const bool sizable = frame.border_style == 2 || frame.border_style == 5;
        const double edge = sizable                                    ? 240.0
                            : frame.caption || frame.border_style == 3 ? 90.0
                                                                       : 30.0;
        FrameSize size;
        size.width = edge;
        size.height =
            edge + (frame.caption ? 345.0 : 0.0) + (frame.menu ? 300.0 : 0.0);
        if (frame.caption) {
            size.least_width = edge + (frame.border_style == 3   ? 810.0
                                       : frame.border_style >= 4 ? 390.0
                                                                 : 1800.0);
            size.least_height = 585.0;
        } else if (sizable) {
            size.least_width = edge;
            size.least_height = edge;
        }
        return size;
    }

    // A new client size; a user-defined scale keeps its units, so it spans
    // more or fewer of them.
    static void set_client(ControlObject& form, const double width,
                           const double height) {
        const auto put = [&form](const char* client, const char* scale,
                                 const double now) {
            const double before = number_of(form, client);
            if (form.values.contains(client) && before == now) {
                return;
            }
            if (form.values.contains(scale) &&
                form.values.contains("scalemode") &&
                number_of(form, "scalemode") == 0.0 && before > 0.0 &&
                now > 0.0) {
                form.values[scale] = Value{
                    static_cast<float>(number_of(form, scale) * now / before)};
            }
            form.values[client] = Value{static_cast<float>(now)};
        };
        put("clientwidth", "scalewidth", width);
        put("clientheight", "scaleheight", height);
    }

    // The client size inside the form's Width and Height (whole pixels).
    static void fit_client(Interpreter& in, ControlObject& object) {
        const FrameSize frame = frame_size(in, object);
        const auto inside = [&object](const char* key, const double edge,
                                      const double least) {
            if (number_of(object, key) < least) {
                object.values[key] = Value{static_cast<float>(least)};
            }
            return std::max(
                std::floor(number_of(object, key) / 15.0 + 0.5) * 15.0 - edge,
                0.0);
        };
        const double width = inside("width", frame.width, frame.least_width);
        const double height =
            inside("height", frame.height, frame.least_height);
        set_client(object, width, height);
    }

    // The size of a form whose windows are made: the form file gives the
    // client area.
    static void init_form_size(Interpreter& in, ControlObject& object) {
        const FrameSize frame = frame_size(in, object);
        const auto fill = [&object](const char* whole, const char* client,
                                    const double edge) {
            if (object.values.contains(client) ||
                !object.values.contains(whole)) {
                const double inside = number_of(object, client);
                object.values[client] = Value{static_cast<float>(inside)};
                object.values[whole] = Value{static_cast<float>(inside + edge)};
            } else {
                object.values[client] = Value{static_cast<float>(
                    std::max(number_of(object, whole) - edge, 0.0))};
            }
        };
        fill("width", "clientwidth", frame.width);
        fill("height", "clientheight", frame.height);
        object.normal_size.reset();
    }

    // Takes over where the host has the form's window, as far as that
    // differs by a pixel or more from what the program set.
    static void adopt_position(Interpreter& in, ControlObject& form) {
        const auto place = runtime(in).host->form_place(form.window);
        if (!place.has_value()) {
            return;
        }
        const auto take = [&form](const char* key, const double now) {
            if (std::fabs(number_of(form, key) - now) >= 15.0) {
                form.values[key] = Value{static_cast<float>(now)};
            }
        };
        take("left", place->window.left);
        take("top", place->window.top);
    }
    static void adopt_place(Interpreter& in, ControlObject& form) {
        const auto place = runtime(in).host->form_place(form.window);
        if (!place.has_value()) {
            return;
        }
        const auto take = [&form](const char* key, const double now) {
            if (std::fabs(number_of(form, key) - now) >= 8.0) {
                form.values[key] = Value{static_cast<float>(now)};
            }
        };
        take("width", place->window.width);
        take("height", place->window.height);
        set_client(form, place->client_width, place->client_height);
        if (form.shown) {
            adopt_position(in, form);
            form.values["windowstate"] =
                Value{static_cast<Int16>(place->state)};
        }
    }

    // The size a shown form has in its WindowState.
    static void apply_window_state(Interpreter& in, ControlObject& form) {
        if (runtime(in).headless == nullptr) {
            adopt_place(in, form);
            return;
        }
        // No windows: the sizes of a 1920 by 1080 screen.
        const long state = static_cast<long>(number_of(form, "windowstate"));
        if (state == 0 && !form.normal_size.has_value()) {
            return;
        }
        if (!form.normal_size.has_value()) {
            form.normal_size = {number_of(form, "width"),
                                number_of(form, "height")};
        }
        const auto pixels = [](const double twips) {
            return static_cast<float>(std::floor(twips / 15.0 + 0.5) * 15.0);
        };
        if (state == 0) {
            form.values["width"] = Value{pixels(form.normal_size->first)};
            form.values["height"] = Value{pixels(form.normal_size->second)};
            form.normal_size.reset();
        } else {
            form.values["width"] = Value{state == 2 ? 29040.0F : 2400.0F};
            form.values["height"] = Value{state == 2 ? 16440.0F : 420.0F};
        }
        if (state == 1) {
            set_client(form, 0.0, 0.0);
        } else {
            fit_client(in, form);
        }
    }

    // The program set the form's position or size: the window follows, and
    // a new client size raises Resize.
    [[nodiscard]] static bool size_form(Interpreter& in, ControlObject& form,
                                        const std::size_t offset) {
        const auto owner = form.form.lock();
        if (owner == nullptr) {
            return true;
        }
        const double width = number_of(form, "clientwidth");
        const double height = number_of(form, "clientheight");
        fit_client(in, form);
        // (Less than the frame is for the host to widen: the least size.)
        const FrameSize frame = frame_size(in, form);
        runtime(in).host->set_bounds(
            form.window,
            ui::Rect{number_of(form, "left"), number_of(form, "top"),
                     number_of(form, "width") - frame.width,
                     number_of(form, "height") - frame.height});
        adopt_place(in, form);
        return (number_of(form, "clientwidth") == width &&
                number_of(form, "clientheight") == height) ||
               form_resized(in, *owner, offset);
    }

    // The form has a new size: its Resize, then the layout of its aligned
    // controls (an MDI form's client window has its new place before).
    [[nodiscard]] static bool form_resized(Interpreter& in, InstanceData& form,
                                           const std::size_t offset) {
        std::vector<Value> none;
        place_mdi_client(in, form);
        return raise(in, form, "", -1, "resize", none, offset) &&
               align_controls(in, form, nullptr, offset);
    }

    [[nodiscard]] static bool is_aligned(const ControlObject& control) {
        return !control.is_form && number_of(control, "align") != 0.0;
    }
    // Whether the Align of a control sets that dimension of it.
    [[nodiscard]] static bool alignment_rules(const ControlObject& control,
                                              const std::string& member) {
        return (member == "width" || member == "height") &&
               is_aligned(control) &&
               (number_of(control, "align") <= 2.0) == (member == "width");
    }

    // The visible aligned controls in layout order, as a VB6-compiled probe
    // showed: those at the top by Top, at the bottom by Top from the lowest
    // up, at the left by Left, at the right by Left from the right; on a tie
    // the control made later goes first.
    [[nodiscard]] static std::vector<ControlObject*> aligned_controls(
        InstanceData& form) {
        std::vector<ControlObject*> found;
        for_each_control(form, [&](ControlObject& control) {
            if (is_aligned(control) && control.container.empty() &&
                (!control.values.contains("visible") ||
                 flag_of(control, "visible"))) {
                found.push_back(&control);
            }
        });
        std::sort(found.begin(), found.end(),
                  [](const ControlObject* a, const ControlObject* b) {
                      const double side = number_of(*a, "align");
                      if (side != number_of(*b, "align")) {
                          return side < number_of(*b, "align");
                      }
                      const char* key = side <= 2.0 ? "top" : "left";
                      const double first = number_of(*a, key);
                      const double second = number_of(*b, key);
                      if (first != second) {
                          return side == 1.0 || side == 3.0 ? first < second
                                                            : first > second;
                      }
                      return a->order != b->order ? a->order > b->order
                                                  : a->index > b->index;
                  });
        return found;
    }

    // Gives the MDI client window what the aligned controls leave.
    static void place_mdi_client(Interpreter& in, InstanceData& form) {
        ControlObject* object = control_of(form);
        if (object == nullptr || object->class_key != "mdiform") {
            return;
        }
        double edges[5] = {};
        for (const ControlObject* control : aligned_controls(form)) {
            const auto side = static_cast<std::size_t>(
                std::clamp(number_of(*control, "align"), 0.0, 4.0));
            edges[side] += number_of(*control, side <= 2U ? "height" : "width");
        }
        const double width = std::max(
            number_of(*object, "clientwidth") - edges[3] - edges[4], 0.0);
        const double height = std::max(
            number_of(*object, "clientheight") - edges[1] - edges[2], 0.0);
        object->mdi_width = std::max(width - 60.0, 0.0);
        object->mdi_height = std::max(height - 60.0, 0.0);
        runtime(in).host->set_mdi_client(
            object->window, ui::Rect{edges[3], edges[1], width, height});
    }

    // Lays out the aligned controls; each whose size changed gets its
    // Resize, in layout order (`own` raises its own afterwards). `design`:
    // the layout when the form is made raises nothing, and VB6 makes the
    // controls one pixel longer then, so the first display sizes them again.
    [[nodiscard]] static bool align_controls(Interpreter& in,
                                             InstanceData& form,
                                             const ControlObject* own,
                                             const std::size_t offset,
                                             const bool design = false) {
        ControlObject* object = control_of(form);
        if (object == nullptr || !has_frame(*object) || object->aligning ||
            object->window == ui::kNoWindow) {
            return true;
        }
        const auto controls = aligned_controls(form);
        std::vector<ControlObject*> sized;
        if (!controls.empty() && number_of(*object, "windowstate") != 1.0) {
            object->aligning = true;
            double left = 0.0;
            double top = 0.0;
            double right = number_of(*object, "clientwidth");
            double bottom = number_of(*object, "clientheight");
            const double more = design ? 15.0 : 0.0;
            for (ControlObject* control : controls) {
                const double side = number_of(*control, "align");
                const double width = number_of(*control, "width");
                const double height = number_of(*control, "height");
                const auto set = [control](const char* key, const double now) {
                    control->values[key] = Value{static_cast<float>(now)};
                };
                if (side <= 2.0) {
                    set("left", left);
                    set("width", std::max(right - left + more, 15.0));
                    set("top", side == 1.0 ? top : bottom - height);
                } else {
                    set("top", top);
                    set("height", std::max(bottom - top + more, 15.0));
                    set("left", side == 3.0 ? left : right - width);
                }
                mirror_all(in, *control);
                // (A Toolbar fits its height to its rows of buttons.)
                const double thick =
                    number_of(*control, side <= 2.0 ? "height" : "width");
                if (side == 2.0 && thick != height) {
                    set("top", bottom - thick);
                    mirror_all(in, *control);
                }
                if (side == 1.0) {
                    top += thick;
                } else if (side == 2.0) {
                    bottom -= thick;
                } else if (side == 3.0) {
                    left += thick;
                } else {
                    right -= thick;
                }
                if (control != own &&
                    (number_of(*control, "width") != width ||
                     number_of(*control, "height") != height)) {
                    sized.push_back(control);
                }
            }
            object->aligning = false;
        }
        place_mdi_client(in, form);
        if (design) {
            return true;
        }
        for (ControlObject* control : sized) {
            if (ui::find_event(*control->cls, "Resize") != nullptr &&
                !raise_table_event(in, *control, "Resize", {}, offset)) {
                return false;
            }
        }
        return true;
    }

    // The program set the place or thickness of an aligned control: a new
    // place only changes the order, and its own Resize (`sized`) comes last.
    [[nodiscard]] static bool thickness_set(Interpreter& in,
                                            ControlObject& control,
                                            const std::size_t offset,
                                            const bool sized) {
        const auto owner = control.form.lock();
        if (owner == nullptr) {
            return true;
        }
        mirror_all(in, control);
        return align_controls(in, *owner, &control, offset) &&
               (!sized || ui::find_event(*control.cls, "Resize") == nullptr ||
                raise_table_event(in, control, "Resize", {}, offset));
    }

    // A control fitted its own height (a Toolbar to its rows of buttons).
    static void fitted_itself(Interpreter& in, ControlObject& control) {
        const auto owner = control.form.lock();
        if (owner != nullptr && is_aligned(control)) {
            static_cast<void>(align_controls(in, *owner, &control, in.offset_));
        }
    }

    // The options a TextBox's properties ask of its edit window (REQ-0118).
    [[nodiscard]] static ui::EditOptions edit_options(
        const ControlObject& box) {
        ui::EditOptions options;
        options.password_char = text_value(box, "passwordchar");
        options.max_length = static_cast<long>(number_of(box, "maxlength"));
        options.locked = flag_of(box, "locked");
        options.hide_selection = flag_of(box, "hideselection");
        return options;
    }

    // A text box, or a combo box that is not just a list.
    [[nodiscard]] static bool has_edit(const ControlObject& control) {
        return control.class_key == "textbox" ||
               (control.class_key == "combobox" &&
                number_of(control, "style") != 2.0);
    }

    // A control whose window has an edit field with a selection.
    [[nodiscard]] static bool has_selection(const ControlObject& control) {
        return has_edit(control) || control.class_key == "imagecombo";
    }

    // Pushes a text box's SelStart and SelLength (byte offsets into its
    // text) to the host, which counts UTF-16 units; after SelText, also the
    // text, with its Change event.
    [[nodiscard]] static bool push_edit_selection(Interpreter& in,
                                                  ControlObject& box,
                                                  const bool text_changed,
                                                  NativeFailure& failure) {
        if (text_changed) {
            box.list_index = -1;
        }
        if (box.window == ui::kNoWindow || !has_selection(box)) {
            return true;
        }
        auto& host = *runtime(in).host;
        const std::string content = text_value(box, "text");
        const auto offset = [&](const char* key) {
            return std::min(
                static_cast<std::size_t>(std::max(0.0, number_of(box, key))),
                content.size());
        };
        const std::size_t start = offset("selstart");
        const std::size_t end =
            std::min(start + offset("sellength"), content.size());
        if (text_changed) {
            host.set_text(box.window, content);
        }
        const auto units = [&content](const std::size_t bytes) {
            return static_cast<long>(utf16_length(content.substr(0, bytes)));
        };
        host.set_edit_selection(box.window, units(start),
                                units(end) - units(start));
        if (!text_changed) {
            return true;
        }
        if (!raise_table_event(in, box, "Change", {}, in.offset_)) {
            failure = reported();
            return false;
        }
        return true;
    }

    // Reads the user's selection in a live text box back into SelStart and
    // SelLength.
    static void pull_edit_selection(Interpreter& in, ControlObject& box) {
        if (box.window == ui::kNoWindow || !has_selection(box)) {
            return;
        }
        const auto selection = runtime(in).host->edit_selection(box.window);
        if (!selection) {
            return;
        }
        const std::u16string wide = to_utf16_units(text_value(box, "text"));
        const auto bytes = [&wide](const long units) {
            const auto count = std::min(
                static_cast<std::size_t>(std::max(0L, units)), wide.size());
            return static_cast<Integer>(
                from_utf16_units(wide.substr(0, count)).size());
        };
        const Integer start = bytes(selection->first);
        box.values["selstart"] = Value{start};
        box.values["sellength"] = Value{static_cast<Integer>(
            bytes(selection->first + selection->second) - start)};
    }

    // The place of a control without a window, for clicks and screen readers.
    static void push_place(Interpreter& in, const ControlObject& object) {
        ui::Rect place{number_of(object, "left"), number_of(object, "top"),
                       number_of(object, "width"), number_of(object, "height")};
        if (object.class_key == "line") {
            const auto [left, right] =
                std::minmax({number_of(object, "x1"), number_of(object, "x2")});
            const auto [top, bottom] =
                std::minmax({number_of(object, "y1"), number_of(object, "y2")});
            place = ui::Rect{left, top, right - left, bottom - top};
        }
        runtime(in).host->set_bounds(object.window, place);
    }

    // The program changed `member` of a control without a window.
    static void push_drawn(Interpreter& in, ControlObject& object,
                           const std::string& member) {
        auto& host = *runtime(in).host;
        if (member == "visible") {
            host.set_visible(object.window, flag_of(object, "visible"));
        } else if (member == "enabled") {
            host.set_enabled(object.window, flag_of(object, "enabled"));
        } else if (member == "tooltiptext" || member == "mousepointer" ||
                   member == "mouseicon" || member == "oledropmode" ||
                   member == "oledragmode") {
            push_pointer_and_tip(in, object);
        } else if (is_geometry_member(object, member) || member == "picture" ||
                   member == "stretch" || member == "borderstyle") {
            push_place(in, object);  // a picture may size its Image
        }
    }

    static void mirror_all(Interpreter& in, ControlObject& object) {
        auto& host = *runtime(in).host;
        const auto number_of = [&](const char* key) {
            const auto found = object.values.find(key);
            return found == object.values.end() ? 0.0
                                                : as_double(found->second);
        };
        for (const char* key : {"caption", "text"}) {
            const auto found = object.values.find(key);
            if (found != object.values.end() &&
                std::holds_alternative<std::string>(found->second)) {
                host.set_text(object.window,
                              std::get<std::string>(found->second));
            }
        }
        if (object.class_key == "textbox") {
            host.set_edit_options(object.window, edit_options(object));
        }
        if (object.class_key == "combobox") {
            host.set_combo_style(object.window,
                                 static_cast<int>(number_of("style")));
        }
        push_pointer_and_tip(in, object);
        if (object.is_form) {
            push_form_icon(in, object);
            host.set_form_frame(object.window, form_frame(object));
            host.set_window_state(object.window,
                                  static_cast<int>(number_of("windowstate")));
        }
        if (object.class_key == "line") {
            push_place(in, object);
        } else {
            host.set_bounds(object.window,
                            ui::Rect{number_of("left"), number_of("top"),
                                     object.is_form ? client_width(object)
                                                    : number_of("width"),
                                     object.is_form ? client_height(object)
                                                    : number_of("height")});
        }
        if (takes_host_colors(object)) {
            push_label_style(in, object);
        }
        if (takes_host_font(object) && has_font_values(object)) {
            host.set_font(object.window, font_of(object));
        }
        if (!object.is_form && flag_of(object, "integralheight") &&
            (object.class_key == "listbox" ||
             object.class_key == "filelistbox" ||
             object.class_key == "dirlistbox")) {
            // IntegralHeight: the list is as tall as its whole items (with
            // its font), as VB6 reports it.
            const double height = host.bounds(object.window).height;
            if (height > 0.0 && height != number_of("height")) {
                object.values["height"] = Value{static_cast<float>(height)};
            }
        }
        if (object.class_key == "label" &&
            object.values.contains("alignment")) {
            host.set_alignment(object.window,
                               static_cast<int>(number_of("alignment")));
        }
        const auto flag = [&](const char* key, const bool fallback) {
            const auto found = object.values.find(key);
            if (found != object.values.end()) {
                if (const auto* value = std::get_if<bool>(&found->second)) {
                    return *value;
                }
            }
            return fallback;
        };
        host.set_enabled(object.window, flag("enabled", true));
        if (!object.is_form) {
            host.set_visible(object.window, flag("visible", true));
        }
        if (object.class_key == "timer") {
            apply_timer(in, object);
        }
        update_paints(in, object);
        if (has_host_border(object) && object.class_key != "textbox") {
            // (A text box was made with its edge.)
            push_border(in, object);
        }
        if (object.is_form && object.values.contains("backcolor")) {
            // A form's own BackColor paints its surface.
            ui::DrawOp clear = base_op(object, "cls");
            clear.color = color_of(object, "backcolor");
            draw_op(in, object, clear);
            paint_surface_picture(in, object);
        }
        if (object.class_key == "picturebox") {
            if (object.values.contains("backcolor")) {
                ui::DrawOp clear = base_op(object, "cls");
                clear.color = color_of(object, "backcolor");
                draw_op(in, object, clear);
            }
            paint_surface_picture(in, object);
        }
        apply_button_picture(in, object);
        if (object.is_file_list() && object.items.empty()) {
            refresh_file_list(in, object);
        }
        if (object.is_list() && !object.is_file_list() &&
            !object.items.empty()) {
            sync_list(in, object);
        }
        push_state(in, object);
        comctl_push(in, object);
    }

    static void apply_timer(Interpreter& in, ControlObject& timer) {
        auto& host = *runtime(in).host;
        const auto form = timer.form.lock();
        const ControlObject* owner = form ? control_of(*form) : nullptr;
        const auto interval = timer.values.find("interval");
        const bool on = flag_of(timer, "enabled");
        const long milliseconds =
            interval != timer.values.end()
                ? static_cast<long>(as_double(interval->second))
                : 0;
        if (on && milliseconds > 0 && owner != nullptr && owner->loaded) {
            host.set_timer(timer.window, milliseconds);
        } else {
            host.kill_timer(timer.window);
        }
    }

    [[nodiscard]] static bool ensure_loaded(Interpreter& in, InstanceData& form,
                                            const std::size_t offset) {
        auto* object = control_of(form);
        if (object == nullptr || object->loaded || object->unloading) {
            return true;
        }
        object->loaded = true;
        for_each_control(form, [](ControlObject& item) {
            if (std::exchange(item.was_unloaded, false) && item.as_designed) {
                item.as_designed(item);
            }
        });
        if (!create_windows(in, form, *object)) {
            return false;
        }
        repaint_lightweight_surfaces(in, form);
        runtime(in).loaded.push_back(form.weak_from_this());
        comctl_form_loaded(in, form);
        std::vector<Value> none;
        if (!raise(in, form, "", -1, "load", none, offset)) {
            return false;
        }
        // AutoShowChildren: a loaded MDI child shows itself (measured from
        // VB6, REQ-0110).
        if (is_mdi_child(*object) && object->loaded && !object->shown) {
            if (const auto parent = mdi_parent(in)) {
                const ControlObject* frame = control_of(*parent);
                if (frame != nullptr && flag_of(*frame, "autoshowchildren")) {
                    return show(in, form, offset);
                }
            }
        }
        return true;
    }

    // Loads the owning form before an object's first use.
    [[nodiscard]] static bool touch(Interpreter& in, ControlObject& self,
                                    NativeFailure& failure) {
        const auto form = self.form.lock();
        if (form == nullptr) {
            return true;
        }
        if (!ensure_loaded(in, *form, in.offset_)) {
            failure = reported();
            return false;
        }
        return true;
    }

    // Saves a PNG of the form's window (Win32 host with --screenshots).
    static void screenshot(Interpreter& in, const ControlObject& form,
                           const char* moment) {
        if (in.screenshot_directory_.empty() || form.window == ui::kNoWindow) {
            return;
        }
        const ui::WindowId window = form.window;
        if (wants_paint(in, form)) {
            // What its Paint draws is in the picture.
            runtime(in).host->expose(window, ui::Rect{}, true);
            static_cast<void>(paint_waiting(in, window));
        }
        std::error_code ignored;
        std::filesystem::create_directories(in.screenshot_directory_, ignored);
        const auto path = std::filesystem::path(in.screenshot_directory_) /
                          (form.display_name + "-" + moment + ".png");
        static_cast<void>(
            runtime(in).host->capture(form.window, path.string()));
    }

    // Validate of one control; `cancelled`: it keeps the focus.
    [[nodiscard]] static bool validate_control(Interpreter& in,
                                               const ControlObject& object,
                                               bool& cancelled,
                                               const std::size_t offset) {
        const auto form = object.form.lock();
        if (form == nullptr || object.is_form ||
            ui::find_event(*object.cls, "Validate") == nullptr) {
            return true;
        }
        std::vector<Value> cancel{Value{false}};
        if (!raise(in, *form, object.name, object.index, "validate", cancel,
                   offset)) {
            return false;
        }
        const auto* flag = std::get_if<bool>(&cancel[0]);
        cancelled =
            (flag != nullptr && *flag) ||
            (flag == nullptr && whole_value(cancel[0]).value_or(0) != 0);
        return true;
    }

    // GotFocus or LostFocus of the control that has the focus itself.
    [[nodiscard]] static bool leaf_focus(Interpreter& in, ControlObject& leaf,
                                         const char* event,
                                         const std::size_t offset) {
        if (!leaf.is_form) {
            return raise_table_event(in, leaf, event, {}, offset);
        }
        const auto uc = leaf.form.lock();
        std::vector<Value> none;
        return leaf.class_key != "usercontrol" || uc == nullptr ||
               raise(in, *uc, "", -1, lower_text(event), none, offset);
    }

    // The focus leaves the controls of a path from its `level` inwards: the
    // control itself, then ExitFocus and LostFocus of each UserControl.
    [[nodiscard]] static bool leave_focus(Interpreter& in,
                                          const FocusPath& path,
                                          const std::size_t level,
                                          const std::size_t offset) {
        if (path.leaf == nullptr) {
            return true;
        }
        if (!leaf_focus(in, *path.leaf, "LostFocus", offset) ||
            (!path.leaf->is_form && !bind_update(in, *path.leaf))) {
            return false;
        }
        for (std::size_t i = path.hosts.size(); i-- > level;) {
            if (!raise_hosted(in, *path.hosts[i], "exitfocus") ||
                !raise_table_event(in, *path.hosts[i], "LostFocus", {},
                                   offset)) {
                return false;
            }
        }
        return true;
    }

    [[nodiscard]] static bool enter_focus(Interpreter& in,
                                          const FocusPath& path,
                                          const std::size_t level) {
        for (std::size_t i = level; i < path.hosts.size(); ++i) {
            if (path.hosts[i]->window == ui::kNoWindow) {
                return true;  // an event has unloaded the form
            }
            if (!raise_hosted(in, *path.hosts[i], "enterfocus")) {
                return false;
            }
        }
        return true;
    }

    [[nodiscard]] static bool got_focus(Interpreter& in, const FocusPath& path,
                                        const std::size_t level,
                                        const std::size_t offset) {
        for (std::size_t i = level; i < path.hosts.size(); ++i) {
            if (path.hosts[i]->window == ui::kNoWindow) {
                return true;  // an event has unloaded the form
            }
            if (!raise_table_event(in, *path.hosts[i], "GotFocus", {},
                                   offset)) {
                return false;
            }
        }
        return path.leaf->window == ui::kNoWindow ||
               leaf_focus(in, *path.leaf, "GotFocus", offset);
    }

    // Ambient.DisplayAsDefault of the UserControls of a form that act as a
    // button: True for the one with the focus, else for the Default one
    // while no other button has the focus.
    [[nodiscard]] static bool update_default(Interpreter& in,
                                             InstanceData& form,
                                             const FocusPath& path) {
        const bool elsewhere =
            path.leaf != nullptr && path.leaf->class_key == "commandbutton";
        for (const auto& entry : user_control_hosts(form)) {
            ControlObject* host = control_of(*entry);
            if (host == nullptr || !acts_as_button(*host)) {
                continue;
            }
            const bool inside = std::find(path.hosts.begin(), path.hosts.end(),
                                          host) != path.hosts.end();
            const bool other = std::any_of(path.hosts.begin(), path.hosts.end(),
                                           [](const ControlObject* item) {
                                               return acts_as_button(*item);
                                           });
            const bool shown = inside || (flag_or(*host, "default", false) &&
                                          !elsewhere && !other);
            if (shown != host->default_shown) {
                host->default_shown = shown;
                if (!notify_host(in, *host, "DisplayAsDefault")) {
                    return false;
                }
            }
        }
        return true;
    }

    // Sets keyboard focus, raising LostFocus and GotFocus, for controls in
    // UserControls with the events of those (measured from VB6: corpus 269).
    // `validate`: the user moves the focus; SetFocus in code raises no
    // Validate (evidence/reference/control-probe-5/events). `letter`: the
    // access key that did it.
    [[nodiscard]] static bool focus_control(Interpreter& in, InstanceData& form,
                                            const std::string& control,
                                            const long index,
                                            const std::size_t offset,
                                            const bool validate = true,
                                            const char letter = 0) {
        auto& host = *runtime(in).host;
        ControlObject* target = control_named(form, control, index);
        if (target == nullptr || target->window == ui::kNoWindow ||
            (!target->is_form && !can_focus(*target))) {
            return true;
        }
        const FocusPath was = focus_path(runtime(in));
        // A UserControl that holds the focus keeps it where it is.
        const bool stays = host.focus() == target->window ||
                           std::find(was.hosts.begin(), was.hosts.end(),
                                     target) != was.hosts.end();
        if (stays && letter == 0) {
            return true;
        }
        const FocusPath now = stays ? was : path_to(focus_leaf(target));
        if (now.leaf == nullptr || now.leaf->window == ui::kNoWindow) {
            return true;
        }
        std::size_t level = 0;
        while (level < was.hosts.size() && level < now.hosts.size() &&
               was.hosts[level] == now.hosts[level]) {
            ++level;
        }
        const auto root = now.root();
        // Leaving a control validates it when the new control asks for it.
        if (validate && was.leaf != nullptr &&
            flag_or(*now.at(level), "causesvalidation", true)) {
            for (std::size_t i = was.hosts.size() + 1U; i-- > level;) {
                bool cancelled = false;
                if (!validate_control(in, *was.at(i), cancelled, offset)) {
                    return false;
                }
                if (cancelled) {
                    return true;  // the control keeps the focus
                }
            }
        }
        if (!stays && root != nullptr && !update_default(in, *root, now)) {
            return false;
        }
        if (letter != 0 && !access_key(in, *target, letter)) {
            return false;
        }
        if (stays) {
            return true;
        }
        host.set_focus(now.leaf->window);
        return enter_focus(in, now, level) &&
               leave_focus(in, was, level, offset) &&
               got_focus(in, now, level, offset);
    }

    [[nodiscard]] static bool show(Interpreter& in, InstanceData& form,
                                   const std::size_t offset) {
        if (!ensure_loaded(in, form, offset)) {
            return false;
        }
        auto* object = control_of(form);
        if (object == nullptr) {
            return true;
        }
        if (is_mdi_child(*object)) {
            if (const auto parent = mdi_parent(in)) {
                if (!show(in, *parent, offset)) {
                    return false;
                }
            }
        }
        if (!object->activated && !is_mdi_child(*object)) {
            // StartUpPosition 1 (center owner) or 2 (center screen) places
            // the form at its first display.
            if (const auto placed = runtime(in).host->center_form(
                    object->window,
                    static_cast<int>(number_of(*object, "startupposition")))) {
                object->values["left"] =
                    Value{static_cast<float>(std::nearbyint(placed->first))};
                object->values["top"] =
                    Value{static_cast<float>(std::nearbyint(placed->second))};
            }
        }
        object->shown = true;
        paint_surface_picture(in, *object);
        object->values["visible"] = Value{true};
        runtime(in).host->set_visible(object->window, true);
        std::vector<Value> none;
        const bool first_display = !object->activated;
        object->activated = true;
        if (has_frame(*object)) {
            // A hidden form takes its WindowState when it is shown.
            const double width = number_of(*object, "clientwidth");
            const double height = number_of(*object, "clientheight");
            apply_window_state(in, *object);
            if (!first_display &&
                (number_of(*object, "clientwidth") != width ||
                 number_of(*object, "clientheight") != height) &&
                !form_resized(in, form, offset)) {
                return false;
            }
        }
        object->shown_minimized = first_display && has_frame(*object) &&
                                  !is_mdi_child(*object) &&
                                  number_of(*object, "windowstate") == 1.0;
        if (object->shown_minimized) {
            return form_resized(in, form, offset) &&
                   show_user_controls(in, form);
        }
        if (!activate(in, form, first_display, offset)) {
            return false;
        }
        if (first_display) {
            screenshot(in, *object, "shown");
        }
        return true;
    }

    // The control of `form` that has the focus, if any.
    [[nodiscard]] static ControlObject* focused_on(Interpreter& in,
                                                   const InstanceData& form) {
        return focus_path(runtime(in)).on(form);
    }

    // The active form loses the activation: LostFocus of the control that
    // has the focus (the form's own when it has none), then Deactivate
    // (evidence/reference/control-probe-5/events).
    [[nodiscard]] static bool deactivate(Interpreter& in, InstanceData& form,
                                         const std::size_t offset) {
        auto* object = control_of(form);
        if (object == nullptr || !object->loaded) {
            return true;
        }
        std::vector<Value> none;
        if (ControlObject* had = focused_on(in, form)) {
            object->focus_name = had->name;
            object->focus_index = had->index;
            if (!leave_focus(in, focus_path(runtime(in)), 0, offset)) {
                return false;
            }
        } else if (tab_sequence(form).empty() &&
                   !raise(in, form, "", -1, "lostfocus", none, offset)) {
            return false;
        }
        return raise(in, form, "", -1, "deactivate", none, offset);
    }

    // `form` becomes the active form: a first display raises Resize, the
    // previous form is deactivated, then Activate, then GotFocus of the
    // control that had the focus last (else the first tab stop; the form's
    // own when it has none).
    [[nodiscard]] static bool activate(Interpreter& in, InstanceData& form,
                                       const bool first_display,
                                       const std::size_t offset) {
        auto& state = runtime(in);
        auto* object = control_of(form);
        if (object != nullptr && is_mdi_child(*object)) {
            return activate_child(in, form, first_display, offset);
        }
        const auto previous = state.active.lock();
        if (object == nullptr || previous.get() == &form) {
            return true;
        }
        auto self =
            std::static_pointer_cast<InstanceData>(form.shared_from_this());
        state.active = self;
        std::erase_if(state.activations, [&](const auto& entry) {
            const auto alive = entry.lock();
            return alive == nullptr || alive.get() == &form;
        });
        state.activations.push_back(self);
        std::vector<Value> none;
        if (first_display) {
            // Datagrams a Load handler provoked have arrived by now.
            if (!ocx_poll_sockets(in)) {
                return false;
            }
            if (!form_resized(in, form, offset) ||
                !show_user_controls(in, form)) {
                return false;
            }
        }
        // An MDI form and its children share the activation.
        const ControlObject* before =
            previous != nullptr ? control_of(*previous) : nullptr;
        if (before != nullptr && before->class_key != "mdiform" &&
            object->class_key != "mdiform" && !is_mdi_child(*before) &&
            !is_mdi_child(*object) && !deactivate(in, *previous, offset)) {
            return false;
        }
        return raise_activation(in, form, offset);
    }

    // Activate, then GotFocus of the control that had the focus last (else
    // the first tab stop; the form's own when it has none).
    [[nodiscard]] static bool raise_activation(Interpreter& in,
                                               InstanceData& form,
                                               const std::size_t offset) {
        auto* object = control_of(form);
        if (object == nullptr) {
            return true;
        }
        std::vector<Value> none;
        const auto stops = tab_sequence(form);
        ControlObject* target =
            object->focus_name.empty()
                ? nullptr
                : control_named(form, object->focus_name, object->focus_index);
        if (target == nullptr ||
            std::find(stops.begin(), stops.end(), target) == stops.end()) {
            target = stops.empty() ? nullptr : stops.front();
        }
        auto& host = *runtime(in).host;
        FocusPath path;
        if (target != nullptr && target->window != ui::kNoWindow) {
            path = path_to(focus_leaf(target));
            if (!update_default(in, form, path)) {
                return false;
            }
            host.set_focus(path.leaf->window);
            if (!enter_focus(in, path, 0)) {
                return false;
            }
        } else {
            target = nullptr;
        }
        if (!raise(in, form, "", -1, "activate", none, offset)) {
            return false;
        }
        if (target != nullptr) {
            return host.focus() != path.leaf->window ||
                   got_focus(in, path, 0, offset);
        }
        return !stops.empty() ||
               raise(in, form, "", -1, "gotfocus", none, offset);
    }

    // An MDI child becomes the active child, as a VB6-compiled probe
    // showed: its MDI form is (or becomes) the active form and is not
    // deactivated; the previous child is deactivated, then this one gets
    // Activate and GotFocus.
    [[nodiscard]] static bool activate_child(Interpreter& in,
                                             InstanceData& form,
                                             const bool first_display,
                                             const std::size_t offset) {
        auto& state = runtime(in);
        if (const auto parent = mdi_parent(in)) {
            if (state.active.lock() != parent &&
                !activate(in, *parent, false, offset)) {
                return false;
            }
        }
        const auto previous = state.active_child.lock();
        if (previous.get() == &form) {
            return true;
        }
        auto self =
            std::static_pointer_cast<InstanceData>(form.shared_from_this());
        state.active_child = self;
        std::erase_if(state.activations, [&](const auto& entry) {
            const auto alive = entry.lock();
            return alive == nullptr || alive.get() == &form;
        });
        state.activations.push_back(self);
        std::vector<Value> none;
        if (first_display && (!form_resized(in, form, offset) ||
                              !show_user_controls(in, form))) {
            return false;
        }
        if (previous != nullptr && !deactivate(in, *previous, offset)) {
            return false;
        }
        return raise_activation(in, form, offset);
    }

    // After the active form is hidden or unloaded, the most recently
    // activated other form that is shown becomes active; with none, no
    // form is active and no event is raised. An MDI child passes the
    // activation to another shown child only.
    [[nodiscard]] static bool pass_activation(Interpreter& in,
                                              InstanceData& form,
                                              const std::size_t offset) {
        auto& state = runtime(in);
        if (state.active_child.lock().get() == &form) {
            state.active_child.reset();
            for (auto it = state.activations.rbegin();
                 it != state.activations.rend(); ++it) {
                const auto other = it->lock();
                const ControlObject* candidate =
                    other != nullptr ? control_of(*other) : nullptr;
                if (other.get() != &form && candidate != nullptr &&
                    is_mdi_child(*candidate) && candidate->loaded &&
                    candidate->shown) {
                    return activate(in, *other, false, offset);
                }
            }
            return true;
        }
        if (state.active.lock().get() != &form) {
            return true;
        }
        for (auto it = state.activations.rbegin();
             it != state.activations.rend(); ++it) {
            const auto other = it->lock();
            const ControlObject* candidate =
                other != nullptr ? control_of(*other) : nullptr;
            if (other.get() != &form && candidate != nullptr &&
                candidate->loaded && candidate->shown) {
                return activate(in, *other, false, offset);
            }
        }
        state.active.reset();
        return true;
    }

    [[nodiscard]] static bool hide(Interpreter& in, InstanceData& form,
                                   const std::size_t offset) {
        auto* object = control_of(form);
        if (object == nullptr || !object->loaded) {
            return true;
        }
        object->shown = false;
        object->values["visible"] = Value{false};
        runtime(in).host->set_visible(object->window, false);
        return pass_activation(in, form, offset);
    }

    // Unloads a form: QueryUnload, Unload, then the windows go away.
    [[nodiscard]] static bool unload(Interpreter& in, InstanceData& form,
                                     const long mode,
                                     const std::size_t offset) {
        auto* object = control_of(form);
        if (object == nullptr || !object->loaded || object->unloading) {
            return true;
        }
        object->unloading = true;
        if (object->class_key == "mdiform") {
            screenshot(in, *object, "closing-with-children");
            auto children = mdi_children(in);
            for (auto it = children.rbegin(); it != children.rend(); ++it) {
                const ControlObject* child = control_of(**it);
                if (!unload(in, **it, 4, offset) ||
                    (child != nullptr && child->loaded)) {
                    object->unloading = false;  // a child refused
                    return !in.has_pending_error();
                }
            }
        }
        std::vector<Value> query{Value{Int16{0}},
                                 Value{static_cast<Int16>(mode)}};
        if (!raise(in, form, "", -1, "queryunload", query, offset)) {
            object->unloading = false;
            return false;
        }
        bool cancelled = whole_value(query[0]).value_or(0) != 0;
        if (!cancelled) {
            bool updated = true;
            for_each_control(form, [&](ControlObject& bound) {
                updated = updated && bind_update(in, bound);
            });
            if (!updated) {
                object->unloading = false;
                return false;
            }
            std::vector<Value> unload_arguments{Value{Int16{0}}};
            if (!raise(in, form, "", -1, "unload", unload_arguments, offset)) {
                object->unloading = false;
                return false;
            }
            cancelled = whole_value(unload_arguments[0]).value_or(0) != 0;
        }
        object->unloading = false;
        if (cancelled) {
            return true;
        }
        screenshot(in, *object, "closing");
        terminate_user_controls(in, form);
        destroy_windows(in, form, *object);
        {
            auto& state = runtime(in);
            if (state.active_child.lock().get() == &form) {
                // An MDI child is gone: no Deactivate, the most recent other
                // shown child activates.
                state.active_child.reset();
                std::erase_if(state.activations, [&](const auto& entry) {
                    return entry.lock().get() == &form;
                });
                for (auto it = state.activations.rbegin();
                     it != state.activations.rend(); ++it) {
                    const auto other = it->lock();
                    const ControlObject* candidate =
                        other != nullptr ? control_of(*other) : nullptr;
                    if (candidate != nullptr && is_mdi_child(*candidate) &&
                        candidate->loaded && candidate->shown) {
                        if (!activate(in, *other, false, offset)) {
                            return false;
                        }
                        break;
                    }
                }
            }
            if (state.active.lock().get() == &form) {
                // The form is gone: no Deactivate, the next form activates.
                state.active.reset();
                state.activations.erase(
                    std::remove_if(state.activations.begin(),
                                   state.activations.end(),
                                   [&](const auto& entry) {
                                       return entry.lock().get() == &form;
                                   }),
                    state.activations.end());
                for (auto it = state.activations.rbegin();
                     it != state.activations.rend(); ++it) {
                    const auto other = it->lock();
                    const ControlObject* candidate =
                        other != nullptr ? control_of(*other) : nullptr;
                    if (candidate != nullptr && candidate->loaded &&
                        candidate->shown) {
                        if (!activate(in, *other, false, offset)) {
                            return false;
                        }
                        break;
                    }
                }
            }
        }
        // Form_Terminate waits for the last reference to the form
        // (Interpreter::terminate_released_form).
        static_cast<void>(offset);
        return true;
    }

    static void destroy_windows(Interpreter& in, InstanceData& form,
                                ControlObject& object) {
        auto& state = runtime(in);
        state.host->destroy_window(object.window);
        std::erase_if(state.bindings, [&](const auto& entry) {
            return entry.second.form.lock().get() == &form;
        });
        std::erase_if(state.loaded, [&](const auto& entry) {
            const auto alive = entry.lock();
            return alive == nullptr || alive.get() == &form;
        });
        object.loaded = false;
        object.shown = false;
        object.activated = false;
        object.focus_name.clear();
        object.focus_index = -1;
        object.window = ui::kNoWindow;
        const auto reset = [](ControlObject& item) {
            ocx_unloaded(item);
            release_activex(item);
            item.values = item.design;
            item.was_unloaded = true;
            item.window = ui::kNoWindow;
            item.control_shown = false;
            item.events_live = false;
        };
        reset(object);
        for (auto& [name, value] : form.fields.variables) {
            if (auto* item = control_of(value)) {
                if (!item->is_form) {
                    reset(*item);
                }
            } else if (const auto* holder = std::get_if<ObjectInstance>(&value);
                       holder != nullptr && holder->data != nullptr) {
                if (auto* array = dynamic_cast<ControlArray*>(
                        holder->data->native.get())) {
                    for (auto& [at, element] : array->elements) {
                        if (auto* member = control_of(element)) {
                            reset(*member);
                        }
                    }
                }
            }
        }
    }

    // Puts `name:=value` arguments of a method in its parameters' places.
    [[nodiscard]] static bool order_named(
        const ui::MemberRow& method, std::vector<CallArgument>& arguments) {
        const auto first =
            std::find_if(arguments.begin(), arguments.end(),
                         [](const CallArgument& a) { return !a.name.empty(); });
        if (first == arguments.end()) {
            return true;
        }
        const auto parameters = ui::parameters_of(method);
        std::vector<CallArgument> ordered(
            std::make_move_iterator(arguments.begin()),
            std::make_move_iterator(first));
        for (auto it = first; it != arguments.end(); ++it) {
            const auto found = std::find_if(
                parameters.begin(), parameters.end(), [&](const auto& known) {
                    return lower_text(known.name) == it->name;
                });
            if (found == parameters.end()) {
                return false;
            }
            const auto at =
                static_cast<std::size_t>(found - parameters.begin());
            while (ordered.size() <= at) {
                CallArgument none;
                none.omitted = true;
                ordered.push_back(std::move(none));
            }
            ordered[at] = std::move(*it);
            ordered[at].name.clear();
        }
        arguments = std::move(ordered);
        return true;
    }

    // The Click of a menu: one that is disabled has none.
    [[nodiscard]] static bool menu_click(Interpreter& in,
                                         const ui::WindowId window) {
        const auto& bindings = runtime(in).bindings;
        const auto binding = bindings.find(window);
        const auto form =
            binding != bindings.end() ? binding->second.form.lock() : nullptr;
        ControlObject* const item =
            form != nullptr ? control_named(*form, binding->second.control,
                                            binding->second.index)
                            : nullptr;
        if (item == nullptr || !flag_of(*item, "enabled")) {
            return true;
        }
        auto& opening = runtime(in).opening;
        opening.push_back(binding->second);
        const bool ok = raise_table_event(in, *item, "Click", {}, in.offset_);
        opening.pop_back();
        return ok;
    }

    // Whether the menu that holds `item` opens and its Click still runs.
    [[nodiscard]] static bool parent_opens(Interpreter& in,
                                           const ControlObject& item) {
        const auto& opening = runtime(in).opening;
        return item.class_key == "menu" && !item.container.empty() &&
               std::any_of(opening.begin(), opening.end(),
                           [&](const WindowBinding& menu) {
                               return menu.form.lock() == item.form.lock() &&
                                      lower_text(menu.control) ==
                                          lower_text(item.container);
                           });
    }

    // What the host raises while a menu is open. After a failure nothing
    // more runs until the program has seen it.
    [[nodiscard]] static bool menu_event(Interpreter& in,
                                         const ui::UiEvent& event) {
        auto& state = runtime(in);
        if (state.menu_failed) {
            return false;
        }
        ++state.in_menu;
        bool ok = true;
        if (event.name == "WfcWake") {
            flush_repaints(in);
            ok = flush_shows(in) &&
                 (state.headless != nullptr || ocx_poll_sockets(in));
        } else if (event.name == "WfcExit") {
            state.exit_requested = true;
        } else {
            const auto source = state.bindings.find(event.window);
            const auto owner = source != state.bindings.end()
                                   ? source->second.form.lock()
                                   : nullptr;
            const ControlObject* object =
                owner != nullptr ? control_named(*owner, source->second.control,
                                                 source->second.index)
                                 : nullptr;
            ok = object != nullptr && object->class_key == "menu"
                     ? menu_click(in, event.window)
                     : dispatch(in, event);
        }
        --state.in_menu;
        state.menu_failed = !ok;
        return ok;
    }

    // PopupMenu, as measured with VB6: the menu's own Click, then the menu
    // (timers go on while it is open), then the Click of the chosen item,
    // all before the method returns.
    static void popup_menu(Interpreter& in, const ControlObject& self,
                           InstanceData& form,
                           const std::vector<CallArgument>& arguments,
                           NativeFailure& failure) {
        const auto given = [&](const std::size_t at) {
            return at < arguments.size() && !arguments[at].omitted;
        };
        const auto menu_at = [&](const std::size_t at) -> const ControlObject* {
            const ControlObject* object =
                given(at) ? control_of(arguments[at].value) : nullptr;
            return object != nullptr && object->class_key == "menu" ? object
                                                                    : nullptr;
        };
        const auto is_parent = [](const ControlObject& menu) {
            bool found = false;
            if (const auto owner = menu.form.lock()) {
                for_each_control(*owner, [&](const ControlObject& item) {
                    found = found || (item.class_key == "menu" &&
                                      lower_text(item.container) ==
                                          lower_text(menu.name));
                });
            }
            return found;
        };
        const ControlObject* const menu = menu_at(0);
        if (menu == nullptr || (given(4) && menu_at(4) == nullptr)) {
            failure = NativeFailure{
                427, "Invalid object type; Menu control required"};
            return;
        }
        if (!is_parent(*menu)) {
            failure =
                NativeFailure{428, "Popup menu must have at least one submenu"};
            return;
        }
        ui::PopupMenuRequest request;
        request.owner = self.window;
        request.menu = menu->window;
        if (const ControlObject* item = menu_at(4)) {
            if (item->form.lock() != menu->form.lock() ||
                lower_text(item->container) != lower_text(menu->name) ||
                !flag_of(*item, "visible") || is_parent(*item)) {
                failure = NativeFailure{490,
                                        "Top-level or invalid menu specified "
                                        "as PopupMenu default"};
                return;
            }
            request.default_item = item->window;
        }
        double numbers[3]{};
        for (std::size_t at = 1; at <= 3U; ++at) {
            if (!given(at)) {
                continue;
            }
            Value value = arguments[at].value;
            if (!resolve(in, value)) {
                failure = reported();
                return;
            }
            std::optional<double> number;
            if (is_number(value)) {
                number = as_double(value);
            } else if (const auto* flag = std::get_if<bool>(&value)) {
                number = *flag ? -1.0 : 0.0;
            } else if (std::holds_alternative<Empty>(value)) {
                number = 0.0;
            } else if (const auto* text = std::get_if<std::string>(&value)) {
                const auto parsed = parse_numeric_string(*text);
                if (parsed.status == NumericStringStatus::valid) {
                    number = parsed.value;
                }
            }
            if (!number) {
                failure = NativeFailure{13, "Type mismatch"};
                return;
            }
            if (!(std::fabs(*number) < 2147483648.0)) {
                failure = NativeFailure{6, "Overflow"};
                return;
            }
            numbers[at - 1U] = *number;
        }
        request.flags = static_cast<long>(numbers[0]);
        const bool scaled = self.class_key != "mdiform";
        if (given(2)) {
            request.x = scaled ? to_twips_x(self, numbers[1]) : numbers[1];
        }
        if (given(3)) {
            request.y = scaled ? to_twips_y(self, numbers[2]) : numbers[2];
        }
        auto& state = runtime(in);
        if (state.popup_open || state.in_menu > 0) {
            return;
        }
        state.popup_open = true;
        struct Done {
            bool& open;
            ~Done() { open = false; }
        } done{state.popup_open};
        if (!menu_click(in, request.menu)) {
            failure = reported();
            return;
        }
        ui::WindowId chosen = ui::kNoWindow;
        // The scripted `answer popupmenu <name>` picks an item.
        if (const auto answer = in.form_dialog_answer("popupmenu")) {
            if (const ControlObject* item =
                    control_named(form, lower_text(*answer), -1)) {
                chosen = item->window;
            }
        } else {
            chosen = state.host->popup_menu(request).value_or(ui::kNoWindow);
        }
        if (std::exchange(state.menu_failed, false) ||
            (chosen != ui::kNoWindow && !menu_click(in, chosen))) {
            failure = reported();
        }
    }

    [[nodiscard]] static bool call_method(Interpreter& in, ControlObject& self,
                                          const std::string& member,
                                          std::vector<CallArgument>& arguments,
                                          Value& result,
                                          NativeFailure& failure) {
        const auto form = self.form.lock();
        result = Value{Empty{}};
        if (self.class_key == "data" &&
            (member == "refresh" || member == "updatecontrols" ||
             member == "updaterecord")) {
            // The Data control and DAO/Jet are deferred beyond 1.0.
            failure = NativeFailure{3170, "Could not find installable ISAM."};
            return true;
        }
        if (member == "setfocus" && self.is_form && form != nullptr &&
            self.shown) {
            // SetFocus on a shown form activates it.
            if (!activate(in, *form, false, in.offset_)) {
                failure = reported();
            }
            return true;
        }
        if (member == "setfocus") {
            if (form == nullptr ||
                !focus_control(in, *form, self.is_form ? "" : self.name,
                               self.index, in.offset_, false)) {
                failure = reported();
            }
            return true;
        }
        if (self.class_key == "usercontrol" && member == "size") {
            double wanted[2]{};
            for (std::size_t at = 0; at < 2U; ++at) {
                if (at >= arguments.size() || arguments[at].omitted) {
                    failure = NativeFailure{449, "Argument not optional"};
                    return true;
                }
                Value value = arguments[at].value;
                if (!resolve(in, value)) {
                    failure = reported();
                    return true;
                }
                if (!coerce_property(in, value, "Single", failure)) {
                    return true;
                }
                wanted[at] = as_double(value);
            }
            if (wanted[0] < 0.0 || wanted[1] < 0.0) {
                failure =
                    NativeFailure{5, "Invalid procedure call or argument"};
            } else if (!size_user_control(in, self, wanted[0], wanted[1])) {
                failure = reported();
            }
            return true;
        }
        if (member == "move") {
            static const char* const keys[] = {"left", "top", "width",
                                               "height"};
            const double width_before = number_of(self, "width");
            const double height_before = number_of(self, "height");
            moving_control() = true;
            for (std::size_t i = 0; i < arguments.size() && i < 4U; ++i) {
                if (arguments[i].omitted || alignment_rules(self, keys[i])) {
                    continue;
                }
                std::vector<CallArgument> none;
                if (!self.put(in, keys[i], none, arguments[i].value, failure)) {
                    failure = NativeFailure{438,
                                            "Object doesn't support this "
                                            "property or method"};
                }
                if (failure.number != 0) {
                    moving_control() = false;
                    return true;
                }
            }
            moving_control() = false;
            double at_x = 0.0;
            double at_y = 0.0;
            if (const ControlObject* painted =
                    self.class_key != "line"
                        ? painted_surface(in, self, at_x, at_y)
                        : nullptr;
                painted != nullptr && !paint_at_once(in, *painted)) {
                failure = reported();
                return true;
            }
            if (self.window != ui::kNoWindow &&
                (has_frame(self) || is_aligned(self))) {
                const bool sized = number_of(self, "width") != width_before ||
                                   number_of(self, "height") != height_before;
                if (!(has_frame(self)
                          ? size_form(in, self, in.offset_)
                          : thickness_set(in, self, in.offset_, sized))) {
                    failure = reported();
                }
                return true;
            }
            if (self.is_user_control_host() && !resize_user_control(in, self)) {
                failure = reported();
                return true;
            }
            if (!self.is_form &&
                (number_of(self, "width") != width_before ||
                 number_of(self, "height") != height_before) &&
                ui::find_event(*self.cls, "Resize") != nullptr &&
                !raise_table_event(in, self, "Resize", {}, in.offset_)) {
                failure = reported();
            }
            return true;
        }
        if (is_surface(self) &&
            surface_method(in, self, member, arguments, result, failure)) {
            return true;
        }
        if (self.is_list() && (member == "additem" || member == "removeitem" ||
                               member == "clear")) {
            return list_method(in, self, member, arguments, failure);
        }
        if (member == "linkexecute" || member == "linkpoke" ||
            member == "linkrequest" || member == "linksend") {
            // DDE is excluded from the product (REQ-0130 disposition).
            failure = NativeFailure{
                282, "No foreign application responded to a DDE initiate"};
            return true;
        }
        if (self.class_key == "usercontrol" && form != nullptr &&
            (member == "asyncread" || member == "cancelasyncread")) {
            const auto text_at = [&](const std::size_t at) {
                return at < arguments.size() && !arguments[at].omitted
                           ? text_of(arguments[at].value)
                           : std::string{};
            };
            if (member == "cancelasyncread") {
                const auto found =
                    self.async_reads.find(lower_text(text_at(0)));
                if (found != self.async_reads.end()) {
                    found->second = true;
                } else {
                    failure = NativeFailure{
                        -2147024882,
                        "System Error &H80070057 (-2147024809).  The "
                        "parameter is incorrect. "};
                }
                return true;
            }
            const auto kind = arguments.size() > 1U
                                  ? whole_value(arguments[1].value).value_or(-1)
                                  : -1;
            if (kind < 0 || kind > 2) {
                failure =
                    NativeFailure{5, "Invalid procedure call or argument"};
                return true;
            }
            async_read(in, self, *form, text_at(0), static_cast<Integer>(kind),
                       text_at(2), failure);
            return true;
        }
        if (member == "validatecontrols" && form != nullptr) {
            // Validates the control that has the focus; a cancelled
            // validation raises 380.
            ControlObject* focused = focused_on(in, *form);
            bool cancelled = false;
            if (focused != nullptr &&
                !validate_control(in, *focused, cancelled, in.offset_)) {
                failure = reported();
            } else if (cancelled) {
                failure = NativeFailure{380, "Invalid property value"};
            }
            return true;
        }
        if (member == "popupmenu" && form != nullptr) {
            popup_menu(in, self, *form, arguments, failure);
            return true;
        }
        if (member == "arrange" && self.class_key == "mdiform") {
            const long mode = arguments.empty()
                                  ? 0
                                  : whole_value(arguments[0].value).value_or(0);
            runtime(in).host->arrange(self.window, mode);
            return true;
        }
        if (member == "printform" && self.is_form) {
            return print_form(in, self, failure);
        }
        if (member == "printform" || member == "arrange" ||
            member == "whatsthismode" || member == "showwhatsthis") {
            return true;
        }
        if (member == "oledrag") {
            if (form != nullptr && !start_ole_drag(in, *form, self)) {
                failure = reported();
            }
            return true;
        }
        if (member == "drag") {
            // vbBeginDrag (1) starts a drag; vbEndDrag (0) and vbCancel (2)
            // end it. Drops arrive from scripted `drag` input.
            const long action =
                arguments.empty() || arguments[0].omitted
                    ? 1
                    : whole_value(arguments[0].value).value_or(1);
            runtime(in).drag_source = action == 1 ? self.window : ui::kNoWindow;
            if (action == 1) {
                runtime(in).host->begin_drag(self.window);
            }
            return true;
        }
        if (member == "refresh") {
            // As in VB6 the control is repainted at once, not when the
            // program next waits for input.
            flush_repaints(in);
            ui::WindowId window = self.window;
            if (is_lightweight(self) && form != nullptr) {
                double dx = 0.0;
                double dy = 0.0;
                const ControlObject* surface = surface_for(*form, self, dx, dy);
                window = surface != nullptr ? surface->window : ui::kNoWindow;
            }
            if (window != ui::kNoWindow) {
                runtime(in).host->refresh_window(window);
                if (!is_lightweight(self) && !paint_waiting(in, window)) {
                    failure = reported();
                }
            }
            return true;
        }
        if (member == "zorder") {
            const long position =
                arguments.empty() || arguments[0].omitted
                    ? 0L
                    : whole_value(arguments[0].value).value_or(0);
            if (form != nullptr) {
                z_order(in, *form, self, position == 0);
            }
            return true;
        }
        if (member == "cls" || member == "setfocus") {
            return true;
        }
        if (self.is_form && member == "show") {
            const bool modal = !arguments.empty() && !arguments[0].omitted &&
                               whole_value(arguments[0].value).value_or(0) != 0;
            if (!modal && current_program().library) {
                // Its messages would depend on the program that loaded it.
                failure = NativeFailure{
                    406,
                    "Non-modal forms cannot be displayed in this host "
                    "application from an ActiveX DLL, ActiveX Control, or "
                    "Property Page."};
                return true;
            }
            if (form == nullptr || !show(in, *form, in.offset_) ||
                (modal && !run_modal(in, *form))) {
                failure = reported();
            }
            return true;
        }
        if (self.is_form && member == "hide") {
            if (form == nullptr || !hide(in, *form, in.offset_)) {
                failure = reported();
            }
            return true;
        }
        return false;
    }

    // ----- Data binding (REQ-0131) --------------------------------------

    [[nodiscard]] static bool is_bindable(const ControlObject& object) {
        return !object.is_form &&
               (object.class_key == "textbox" || object.class_key == "label" ||
                object.class_key == "checkbox" ||
                object.class_key == "combobox");
    }

    [[nodiscard]] static const char* bound_property(
        const ControlObject& object) {
        if (object.class_key == "label") {
            return "caption";
        }
        return object.class_key == "checkbox" ? "value" : "text";
    }

    // The object a bound control reads from (DataSource, then DataMember);
    // `ok` is false when an error was raised. Empty without a binding.
    [[nodiscard]] static std::optional<Value> bound_source(
        Interpreter& in, ControlObject& object, bool& ok) {
        ok = true;
        const auto found = object.values.find("datasource");
        if (found == object.values.end() ||
            !std::holds_alternative<ObjectInstance>(found->second) ||
            text_value(object, "datafield").empty()) {
            return std::nullopt;
        }
        Value source = found->second;
        const std::string member = text_value(object, "datamember");
        if (!member.empty()) {
            std::vector<Value> arguments{source, Value{member},
                                         Value{Integer{2}}};
            auto next =
                in.evaluate_misc_function("callbyname", arguments, in.offset_);
            if (!next.has_value()) {
                ok = false;
                return std::nullopt;
            }
            source = std::move(*next);
            if (!std::holds_alternative<ObjectInstance>(source)) {
                static_cast<void>(in.raise_runtime(
                    91, "Object variable or With block variable not set",
                    in.offset_));
                ok = false;
                return std::nullopt;
            }
        }
        return source;
    }

    // Reads the bound field into the control (DataChanged becomes False).
    [[nodiscard]] static bool bind_refresh(Interpreter& in,
                                           ControlObject& object) {
        if (!is_bindable(object)) {
            return true;
        }
        bool ok = true;
        const auto source = bound_source(in, object, ok);
        if (!source.has_value()) {
            return ok;
        }
        std::vector<Value> arguments{
            *source, Value{text_value(object, "datafield")}, Value{Integer{2}}};
        auto field =
            in.evaluate_misc_function("callbyname", arguments, in.offset_);
        if (!field.has_value()) {
            return false;
        }
        const std::string property = bound_property(object);
        Value shown;
        if (std::holds_alternative<Null>(*field) ||
            std::holds_alternative<Empty>(*field)) {
            shown =
                property == "value" ? Value{Int16{0}} : Value{std::string{}};
        } else if (property == "value") {
            const bool on = whole_value(*field).value_or(0) != 0 ||
                            (std::holds_alternative<bool>(*field) &&
                             std::get<bool>(*field));
            shown = Value{Int16{static_cast<std::int16_t>(on ? 1 : 0)}};
        } else {
            shown = Value{Interpreter::render(*field)};
        }
        const bool changed = !(object.values[property] == shown);
        object.values[property] = shown;
        object.values["datachanged"] = Value{false};
        if (object.window != ui::kNoWindow) {
            auto& host = *runtime(in).host;
            if (property == "value") {
                push_state(in, object);
            } else {
                host.set_text(object.window, std::get<std::string>(shown));
            }
        }
        if (changed && property != "value" && object.class_key != "label") {
            object.bind_busy = true;
            const bool raised =
                raise_table_event(in, object, "Change", {}, in.offset_);
            object.bind_busy = false;
            object.values["datachanged"] = Value{false};
            return raised;
        }
        return true;
    }

    // Writes a pending edit (DataChanged) back to the bound field.
    [[nodiscard]] static bool bind_update(Interpreter& in,
                                          ControlObject& object) {
        if (!is_bindable(object) || !flag_of(object, "datachanged")) {
            return true;
        }
        bool ok = true;
        const auto source = bound_source(in, object, ok);
        if (!source.has_value()) {
            return ok;
        }
        const std::string property = bound_property(object);
        const Value current = object.values[property];
        std::vector<Value> arguments{*source,
                                     Value{text_value(object, "datafield")},
                                     Value{Integer{4}}, current};
        if (!in.evaluate_misc_function("callbyname", arguments, in.offset_)
                 .has_value()) {
            return false;
        }
        object.values["datachanged"] = Value{false};
        return true;
    }

    // ----- Drive, directory and file list boxes ------------------------

    [[nodiscard]] static std::string text_value(const ControlObject& object,
                                                const char* key) {
        const auto found = object.values.find(key);
        if (found != object.values.end()) {
            if (const auto* text = std::get_if<std::string>(&found->second)) {
                return *text;
            }
        }
        if (const auto fallback = property_default(object.class_key, key)) {
            if (const auto* text = std::get_if<std::string>(&*fallback)) {
                return *text;
            }
        }
        return {};
    }

    // Rebuilds the items of a drive, directory or file list box.
    static void refresh_file_list(Interpreter& in, ControlObject& list) {
        namespace fs = std::filesystem;
        std::error_code ignored;
        list.items.clear();
        list.display.clear();
        list.list_index = -1;
        list.list_base = 0;
        list.top_index = 0;
        if (list.class_key == "drivelistbox") {
            const std::string current = text_value(list, "drive");
            for (char letter = 'a'; letter <= 'z'; ++letter) {
                const std::string drive = std::string(1U, letter) + ":";
                if (fs::exists(drive + "\\", ignored)) {
                    if (drive == current) {
                        list.list_index = static_cast<long>(list.items.size());
                    }
                    list.items.push_back(drive);
                }
            }
        } else if (list.class_key == "dirlistbox") {
            const fs::path path = text_value(list, "path");
            std::vector<fs::path> chain;
            for (fs::path step = path;; step = step.parent_path()) {
                chain.insert(chain.begin(), step);
                if (step == step.parent_path() || step.empty()) {
                    break;
                }
            }
            std::size_t depth = 0;
            for (const auto& step : chain) {
                const std::string name = step.filename().string();
                list.items.push_back(directory_text(step));
                list.display.push_back(
                    std::string(depth * 2U, ' ') +
                    (name.empty() ? directory_text(step) : name));
                ++depth;
            }
            list.list_base = static_cast<long>(list.items.size());
            list.list_index = list.list_base - 1;
            std::vector<std::string> children;
            for (fs::directory_iterator it(path, ignored), end;
                 !ignored && it != end; it.increment(ignored)) {
                if (it->is_directory(ignored)) {
                    children.push_back(it->path().filename().string());
                }
            }
            std::sort(children.begin(), children.end(),
                      [](const std::string& a, const std::string& b) {
                          return fold_case(a) < fold_case(b);
                      });
            for (const auto& child : children) {
                list.items.push_back(directory_text(path / child));
                list.display.push_back(std::string(depth * 2U, ' ') + child);
            }
        } else if (list.class_key == "filelistbox") {
            const fs::path path = text_value(list, "path");
            std::vector<std::string> patterns;
            std::string pattern_text = text_value(list, "pattern");
            std::size_t start = 0;
            while (start <= pattern_text.size()) {
                auto end = pattern_text.find(';', start);
                if (end == std::string::npos) {
                    end = pattern_text.size();
                }
                std::string part = pattern_text.substr(start, end - start);
                const auto first = part.find_first_not_of(' ');
                const auto last = part.find_last_not_of(' ');
                if (first != std::string::npos) {
                    patterns.push_back(part.substr(first, last - first + 1U));
                }
                start = end + 1U;
            }
            if (patterns.empty()) {
                patterns.push_back("*.*");
            }
            // The attribute filters, as measured from VB6: a hidden or
            // system file needs Hidden or System; then Normal lists every
            // file, and Archive, ReadOnly, Hidden and System each list the
            // files with that attribute.
            const bool archive = flag_of(list, "archive");
            const bool hidden = flag_of(list, "hidden");
            const bool normal = flag_of(list, "normal");
            const bool read_only = flag_of(list, "readonly");
            const bool system = flag_of(list, "system");
            const auto listed = [&](const int attributes) {
                const bool is_hidden = (attributes & 2) != 0;
                const bool is_system = (attributes & 4) != 0;
                if ((is_hidden && !hidden) || (is_system && !system)) {
                    return false;
                }
                return normal || (archive && (attributes & 32) != 0) ||
                       (read_only && (attributes & 1) != 0) ||
                       (hidden && is_hidden) || (system && is_system);
            };
            std::vector<std::string> files;
            for (fs::directory_iterator it(path, ignored), end;
                 !ignored && it != end; it.increment(ignored)) {
                if (!it->is_regular_file(ignored)) {
                    continue;
                }
                const std::string name = it->path().filename().string();
                const std::u8string utf8 = it->path().u8string();
                if (!listed(
                        file_attributes(std::string(utf8.begin(), utf8.end()))
                            .value_or(0))) {
                    continue;
                }
                for (const auto& pattern : patterns) {
                    // "*.*" matches names without an extension, as in VB.
                    const std::string effective =
                        pattern == "*.*" ? "*" : pattern;
                    if (wildcard_match(effective, name)) {
                        files.push_back(name);
                        break;
                    }
                }
            }
            std::sort(files.begin(), files.end(),
                      [](const std::string& a, const std::string& b) {
                          return fold_case(a) < fold_case(b);
                      });
            const std::string chosen = fold_case(text_value(list, "filename"));
            for (const auto& name : files) {
                if (!chosen.empty() && fold_case(name) == chosen) {
                    list.list_index = static_cast<long>(list.items.size());
                }
                list.items.push_back(name);
            }
        }
        list.chosen.assign(list.items.size(), false);
        sync_list(in, list);
    }

    [[nodiscard]] static bool report_bind(Interpreter& in, ControlObject& self,
                                          NativeFailure& failure) {
        if (!bind_refresh(in, self)) {
            failure = reported();
        }
        return true;
    }

    // The post-assignment work of Path, Pattern, Drive and FileName.
    [[nodiscard]] static bool file_list_changed(Interpreter& in,
                                                ControlObject& self,
                                                const std::string& member,
                                                const Value& old_value,
                                                NativeFailure& failure) {
        namespace fs = std::filesystem;
        std::error_code ignored;
        const std::size_t offset = in.offset_;
        const auto revert = [&](const int number, const char* description) {
            self.values[member] = old_value;
            failure = NativeFailure{number, description};
            return true;
        };
        if (member == "path" && self.class_key != "drivelistbox") {
            const std::string requested = text_value(self, "path");
            if (!fs::is_directory(host_path(requested), ignored)) {
                return revert(76, "Path not found");
            }
            self.values["path"] = Value{directory_text(host_path(requested))};
            refresh_file_list(in, self);
            return raise_table_event(
                in, self,
                self.class_key == "filelistbox" ? "PathChange" : "Change", {},
                offset);
        }
        if (member == "pattern" && self.class_key == "filelistbox") {
            refresh_file_list(in, self);
            return raise_table_event(in, self, "PatternChange", {}, offset);
        }
        if (self.class_key == "filelistbox" &&
            (member == "filename" || member == "archive" ||
             member == "hidden" || member == "normal" || member == "readonly" ||
             member == "system")) {
            refresh_file_list(in, self);
            return true;
        }
        if (member == "drive" && self.class_key == "drivelistbox") {
            const std::string text = text_value(self, "drive");
            if (text.empty() ||
                !std::isalpha(static_cast<unsigned char>(text.front()))) {
                return revert(68, "Device unavailable");
            }
            const std::string drive =
                std::string(1U, static_cast<char>(std::tolower(
                                    static_cast<unsigned char>(text[0])))) +
                ":";
            if (!fs::exists(drive + "\\", ignored)) {
                return revert(68, "Device unavailable");
            }
            self.values["drive"] = Value{drive};
            refresh_file_list(in, self);
            return raise_table_event(in, self, "Change", {}, offset);
        }
        return true;
    }

    // Mirrors a changed property to the host and raises its events.
    // An Image without Stretch takes the size of its picture and stands on
    // whole pixels. A new BorderStyle moves the edges by one pixel each.
    static void fit_image(ControlObject& image, const std::string& member,
                          const Value& old_value) {
        constexpr double kPixel = 15.0;
        if ((member != "picture" && member != "stretch" &&
             member != "borderstyle") ||
            flag_of(image, "stretch")) {
            return;
        }
        const auto held = image.values.find("picture");
        const PictureObject* picture =
            held != image.values.end() ? picture_of(held->second) : nullptr;
        if (picture == nullptr || picture->bytes.empty()) {
            return;
        }
        const auto whole = [](const double twips) {
            return std::floor(twips / kPixel + 0.5) * kPixel;
        };
        const auto set = [&image](const char* key, const double twips) {
            image.values[key] = Value{static_cast<float>(twips)};
        };
        const bool border = number_of(image, "borderstyle") != 0.0;
        if (member == "borderstyle") {
            if (image.values[member] == old_value) {
                return;
            }
            const double change = border ? 2.0 * kPixel : -2.0 * kPixel;
            set("width", std::max(kPixel, number_of(image, "width") + change));
            set("height",
                std::max(kPixel, number_of(image, "height") + change));
            return;
        }
        const double extra = 2.0 * edge_width(image);
        set("left", whole(number_of(image, "left")));
        set("top", whole(number_of(image, "top")));
        set("width", whole(himetric_to_twips(picture->info.width)) + extra);
        set("height", whole(himetric_to_twips(picture->info.height)) + extra);
    }

    // A new Appearance brings the colors that go with it (measured from VB6):
    // those of a window when flat, else those of a new control.
    [[nodiscard]] static bool reset_colors(Interpreter& in, ControlObject& self,
                                           NativeFailure& failure) {
        const bool flat = is_flat(self) || self.class_key == "ole";
        const auto put = [&](const char* key, const Integer window) {
            const Value old_color = self.values[key];
            self.values[key] = flat ? Value{window}
                                    : property_default(self.class_key, key)
                                          .value_or(Value{window});
            return property_changed(in, self, key, old_color, failure);
        };
        if (self.class_key != "ole" &&
            !put("forecolor", -2147483640)) {  // vbWindowText
            return false;
        }
        return put("backcolor", -2147483643);  // vbWindowBackground
    }

    [[nodiscard]] static bool property_changed(Interpreter& in,
                                               ControlObject& self,
                                               const std::string& member,
                                               const Value& old_value,
                                               NativeFailure& failure) {
        auto& host = *runtime(in).host;
        const Value& now = self.values[member];
        const bool live = self.window != ui::kNoWindow;
        if (self.comctl != nullptr) {
            comctl_push(in, self);
        }
        if (member == "default" && live && self.is_user_control_host()) {
            const FocusPath path = focus_path(runtime(in));
            const auto form = self.form.lock();
            if (form != nullptr && path.root() == form &&
                !update_default(in, *form, path)) {
                failure = reported();
                return true;
            }
        }
        if (self.is_form && live && !(now == old_value)) {
            const std::string ambient = member == "backcolor"   ? "BackColor"
                                        : member == "forecolor" ? "ForeColor"
                                        : member.rfind("font", 0) == 0
                                            ? "Font"
                                            : std::string{};
            const auto form = self.form.lock();
            if (!ambient.empty() && form != nullptr &&
                !notify_ambient(in, *form, ambient)) {
                failure = reported();
                return true;
            }
        }
        if (live && self.class_key == "label" &&
            (member == "backcolor" || member == "backstyle" ||
             member == "visible" || member == "caption" ||
             is_geometry_member(self, member))) {
            // The background of a Label is painted on its surface.
            double at_x = 0.0;
            double at_y = 0.0;
            if (const ControlObject* painted =
                    member != "caption" ? painted_surface(in, self, at_x, at_y)
                                        : nullptr) {
                if (member != "backcolor" ||
                    label_fills_surface(*self.form.lock(), self)) {
                    expose_control(in, self, member, old_value, *painted, at_x,
                                   at_y);
                }
            } else if (const auto owner = self.form.lock();
                       owner && label_fills_surface(*owner, self)) {
                double dx = 0.0;
                double dy = 0.0;
                if (ControlObject* surface =
                        surface_for(*owner, self, dx, dy)) {
                    if (runtime(in).headless != nullptr) {
                        repaint_surface(in, *owner, *surface);
                    } else {
                        mark_dirty(in, owner, *surface);
                    }
                }
            }
            if (member == "caption") {
                push_label_style(in, self);  // text or not: transparent or not
            }
        }
        if (self.class_key == "image" && live) {
            fit_image(self, member, old_value);
        }
        if (is_lightweight(self) && live) {
            push_drawn(in, self, member);
            double at_x = 0.0;
            double at_y = 0.0;
            if (const ControlObject* painted =
                    painted_surface(in, self, at_x, at_y)) {
                expose_control(in, self, member, old_value, *painted, at_x,
                               at_y);
                if (is_geometry_member(self, member) &&
                    self.class_key != "line" && !moving_control() &&
                    !(now == old_value) && !paint_at_once(in, *painted)) {
                    failure = reported();
                }
            } else if (const auto owner = self.form.lock()) {
                double dx = 0.0;
                double dy = 0.0;
                if (ControlObject* surface =
                        surface_for(*owner, self, dx, dy)) {
                    if (runtime(in).headless != nullptr) {
                        repaint_surface(in, *owner, *surface);
                    } else {
                        mark_dirty(in, owner, *surface);
                    }
                }
            }
            return true;
        }
        if (member == "value" || member == "checked" || member == "min" ||
            member == "max" || member == "smallchange" ||
            member == "largechange" || member == "arrows" ||
            (member == "orientation" && self.is_scroll()) ||
            (member == "appearance" && self.is_scroll())) {
            push_state(in, self);
        }
        if (member == "value" && self.class_key == "optionbutton" &&
            flag_of(self, "value")) {
            if (const auto form = self.form.lock()) {
                clear_option_group(in, *form, self);  // before its Click
            }
        }
        if (!self.is_form &&
            (member == "datasource" || member == "datamember" ||
             member == "datafield")) {
            return report_bind(in, self, failure);
        }
        if (is_bindable(self) && !self.bind_busy &&
            member == bound_property(self) &&
            !text_value(self, "datafield").empty()) {
            self.values["datachanged"] = Value{true};
        }
        if (self.is_file_list() && !self.is_form &&
            (member == "path" || member == "pattern" || member == "drive" ||
             member == "filename" || member == "archive" ||
             member == "hidden" || member == "normal" || member == "readonly" ||
             member == "system")) {
            return file_list_changed(in, self, member, old_value, failure);
        }
        const std::size_t offset = in.offset_;
        const auto report = [&](const bool ok) {
            if (!ok) {
                failure = reported();
            }
            return ok;
        };
        if (live && self.class_key == "label" && member == "alignment") {
            host.set_alignment(self.window,
                               static_cast<int>(number_of(self, "alignment")));
            return true;
        }
        if (live && takes_host_font(self) &&
            (member == "fontname" || member == "fontsize" ||
             member == "fontbold" || member == "fontitalic" ||
             member == "fontunderline" || member == "fontstrikethru")) {
            host.set_font(self.window, font_of(self));
            autosize_label(in, self);
            return true;
        }
        if (member == "caption" || member == "text") {
            if (member == "text" && has_edit(self) && !(now == old_value)) {
                self.values["selstart"] = Value{Integer{0}};
                self.values["sellength"] = Value{Integer{0}};
                self.list_index = -1;
            }
            if (live && std::holds_alternative<std::string>(now)) {
                host.set_text(self.window, std::get<std::string>(now));
                autosize_label(in, self);
            }
            const bool changed = !(now == old_value);
            if (changed && !self.is_form &&
                (self.class_key == "textbox" || self.class_key == "label" ||
                 self.class_key == "combobox")) {
                return report(
                    raise_table_event(in, self, "Change", {}, offset));
            }
            return true;
        }
        if (live && takes_host_colors(self) &&
            (member == "forecolor" || member == "backcolor" ||
             member == "backstyle")) {
            push_label_style(in, self);
            return true;
        }
        if (member == "borderstyle" && live && has_host_border(self)) {
            push_border(in, self);
            if (self.class_key == "label") {
                autosize_label(in, self);
                push_label_style(in, self);  // paints it again
            }
            return true;
        }
        if (member == "appearance" && !(now == old_value) &&
            has_host_border(self) && self.class_key != "usercontrol" &&
            self.class_key != "frame") {
            if (live) {
                push_border(in, self);
            }
            return reset_colors(in, self, failure);
        }
        if (self.is_form && live && member == "borderstyle") {
            host.set_form_frame(self.window, form_frame(self));
            return true;
        }
        if (self.is_form && live && member == "icon") {
            push_form_icon(in, self);
            return true;
        }
        if (live && (member == "tooltiptext" || member == "mousepointer" ||
                     member == "mouseicon" || member == "usemnemonic" ||
                     member == "oledropmode" || member == "oledragmode" ||
                     member == "righttoleft")) {
            push_pointer_and_tip(in, self);
            return true;
        }
        if (live && self.class_key == "textbox" &&
            (member == "passwordchar" || member == "maxlength" ||
             member == "locked" || member == "hideselection")) {
            host.set_edit_options(self.window, edit_options(self));
            return true;
        }
        if (self.is_form && live && member == "windowstate") {
            host.set_window_state(self.window,
                                  static_cast<int>(number_of(self, member)));
            const auto owner = self.form.lock();
            if (has_frame(self) && self.shown && !(now == old_value) &&
                owner != nullptr) {
                apply_window_state(in, self);
                if (!form_resized(in, *owner, offset)) {
                    return report(false);
                }
                // A form shown minimized is activated when it is restored.
                return number_of(self, "windowstate") == 1.0 ||
                       !std::exchange(self.shown_minimized, false) ||
                       report(activate(in, *owner, false, offset));
            }
            return true;
        }
        if (member == "backcolor" && live &&
            (self.is_form || self.class_key == "picturebox")) {
            // A new BackColor clears the surface to it (AutoRedraw off).
            if (const auto owner = self.form.lock()) {
                repaint_surface(in, *owner, self);
            } else {
                ui::DrawOp clear = base_op(self, "cls");
                clear.color = color_of(self, "backcolor");
                draw_op(in, self, clear);
                paint_surface_picture(in, self);
            }
            return true;
        }
        if (member == "enabled" && live) {
            host.set_enabled(self.window, std::get<bool>(now));
            if (self.class_key == "timer") {
                apply_timer(in, self);
            }
            apply_button_picture(in, self);
            return true;
        }
        if (member == "interval" && live && self.class_key == "timer") {
            apply_timer(in, self);
            return true;
        }
        if (is_picture_property(member) && live &&
            (self.is_form || self.class_key == "picturebox") &&
            member == "picture") {
            PictureObject* picture = picture_of(now);
            if (picture != nullptr && !picture->bytes.empty() &&
                self.class_key == "picturebox" && flag_of(self, "autosize")) {
                // AutoSize fits the box to the picture (plus the border).
                const double border =
                    !self.values.contains("borderstyle") ||
                            number_of(self, "borderstyle") != 0.0
                        ? 60.0
                        : 0.0;
                const auto fitted = [border](const long himetric) {
                    constexpr double kPixel = 15.0;
                    return Value{static_cast<float>(
                        std::floor(himetric_to_twips(himetric) / kPixel + 0.5) *
                            kPixel +
                        border)};
                };
                self.values["width"] = fitted(picture->info.width);
                self.values["height"] = fitted(picture->info.height);
                host.set_bounds(
                    self.window,
                    ui::Rect{number_of(self, "left"), number_of(self, "top"),
                             number_of(self, "width"),
                             number_of(self, "height")});
            }
            ui::DrawOp clear = base_op(self, "cls");
            clear.color = color_of(self, "backcolor");
            draw_op(in, self, clear);
            paint_surface_picture(in, self);
            if (wants_paint(in, self)) {
                host.expose(self.window, std::nullopt, false);
                if (!paint_at_once(in, self)) {
                    failure = reported();
                }
            }
            return true;
        }
        if (member == "autoredraw" && live) {
            update_paints(in, self);
            return true;
        }
        if (live && !self.is_form &&
            (member == "picture" || member == "maskcolor" ||
             member == "usemaskcolor" || member == "downpicture" ||
             member == "disabledpicture" || member == "value")) {
            apply_button_picture(in, self);
        }
        if (member == "visible" && self.is_form) {
            const auto form = self.form.lock();
            if (form != nullptr && std::get<bool>(now)) {
                return report(show(in, *form, offset));
            }
            if (form != nullptr) {
                return report(hide(in, *form, offset));
            }
            return true;
        }
        if (member == "visible" && live) {
            if (!(now == old_value) && parent_opens(in, self)) {
                self.values["visible"] = old_value;
                failure = NativeFailure{
                    388, "Can't set Visible property from a parent menu"};
                return true;
            }
            host.set_visible(self.window, std::get<bool>(now));
            if (is_aligned(self) && !(now == old_value)) {
                const auto owner = self.form.lock();
                return owner == nullptr ||
                       report(align_controls(in, *owner, nullptr, offset));
            }
            if (self.is_user_control_host()) {
                return report(user_control_visible(in, self));
            }
            return true;
        }
        if ((member == "left" || member == "top" || member == "width" ||
             member == "height") &&
            live) {
            if (has_frame(self)) {
                return moving_control() || report(size_form(in, self, offset));
            }
            if (is_aligned(self)) {
                const bool size = member == "width" || member == "height";
                return moving_control() ||
                       report(thickness_set(in, self, offset,
                                            size && !(now == old_value)));
            }
            mirror_all(in, self);
            double at_x = 0.0;
            double at_y = 0.0;
            if (const ControlObject* painted =
                    !moving_control() && !(now == old_value)
                        ? painted_surface(in, self, at_x, at_y)
                        : nullptr;
                painted != nullptr && !paint_at_once(in, *painted)) {
                failure = reported();
                return true;
            }
            if (self.is_user_control_host() &&
                (member == "width" || member == "height")) {
                return moving_control() ||
                       report(resize_user_control(in, self));
            }
            if ((member == "width" || member == "height") && !self.is_form &&
                !now.valueless_by_exception() && !(now == old_value) &&
                !moving_control() &&
                ui::find_event(*self.cls, "Resize") != nullptr) {
                return report(
                    raise_table_event(in, self, "Resize", {}, offset));
            }
            return true;
        }
        if (member == "align" && live && !self.is_form) {
            const auto owner = self.form.lock();
            return now == old_value || owner == nullptr ||
                   report(align_controls(in, *owner, nullptr, offset));
        }
        if (member == "value" && self.is_scroll() && !(now == old_value)) {
            return report(raise_table_event(in, self, "Change", {}, offset));
        }
        if (member == "value" && !self.is_form &&
            (self.class_key == "checkbox" || self.class_key == "optionbutton" ||
             self.class_key == "commandbutton") &&
            !(now == old_value)) {
            const bool clicked =
                report(raise_table_event(in, self, "Click", {}, offset));
            if (self.class_key == "commandbutton") {
                // A button is pressed for its Click only.
                self.values["value"] = Value{false};
            }
            return clicked;
        }
        return true;
    }

    // True while `Move` sets a control's position and size: it raises one
    // Resize at the end instead of one per property.
    [[nodiscard]] static bool& moving_control() {
        static thread_local bool moving = false;
        return moving;
    }

    // Delivers a host event to the matching handler.
    [[nodiscard]] static bool dispatch(Interpreter& in,
                                       const ui::UiEvent& event) {
        auto& state = runtime(in);
        if (event.name == "WfcOle") {
            // Handlers of a drag ran while the host waited for input.
            return !std::exchange(state.ole_failed, false);
        }
        if (event.name == "WfcMenu") {
            // So did those that ran while a menu of the bar was open.
            return !std::exchange(state.menu_failed, false);
        }
        // The control gets the character of a KeyPress as the handlers left
        // it, when all of them are done.
        struct Typing {
            FormRuntime& state;
            std::uint64_t held;
            long code;
            void finish() {
                if (held != 0U) {
                    state.host->type_char(std::exchange(held, 0U), code);
                }
            }
            ~Typing() { finish(); }
        } typing{state, event.held,
                 event.held != 0U && !event.arguments.empty() &&
                         std::holds_alternative<long>(event.arguments[0])
                     ? std::get<long>(event.arguments[0])
                     : 0L};
        const auto binding = state.bindings.find(event.window);
        if (binding == state.bindings.end()) {
            return true;
        }
        const auto form = binding->second.form.lock();
        if (form == nullptr) {
            return true;
        }
        ControlObject* source = control_named(*form, binding->second.control,
                                              binding->second.index);
        if (source == nullptr) {
            return true;
        }
        const std::string name = lower_text(event.name);
        if (name == "paint") {
            return paint_now(in, *form, *source);
        }
        // The Click of a menu a script opens has the limits of a real one:
        // it may not show or hide the items of its own menu (error 388).
        struct Opening {
            std::vector<WindowBinding>* menus{nullptr};
            ~Opening() {
                if (menus != nullptr) {
                    menus->pop_back();
                }
            }
        } opening;
        if (source->class_key == "menu" && name == "click") {
            state.opening.push_back(binding->second);
            opening.menus = &state.opening;
        }
        // While a modal form runs, the user's input to other forms is
        // ignored.
        if (!state.modal.empty() && state.modal.back() != form.get() &&
            (name == "click" || name == "dblclick" || name == "keydown" ||
             name == "keyup" || name == "keypress" || name == "mousedown" ||
             name == "mouseup" || name == "mousemove" || name == "close" ||
             name == "userselect" || name == "userscroll" ||
             name == "userscrollby" || name == "userfocus" ||
             name == "scripttype" || name == "comctlinput" ||
             name == "dropon" || name == "olebegin")) {
            return true;
        }
        if (name == "olebegin") {
            return start_ole_drag(in, *form, *source);
        }
        if (name == "close") {
            return !source->is_form || unload(in, *form, 0, in.offset_);
        }
        if (name == "resize" && has_frame(*source)) {
            // The user or a system call sized the window; what the program
            // did is known already.
            if (!source->shown) {
                return true;
            }
            const double width = number_of(*source, "clientwidth");
            const double height = number_of(*source, "clientheight");
            adopt_place(in, *source);
            return (number_of(*source, "clientwidth") == width &&
                    number_of(*source, "clientheight") == height) ||
                   form_resized(in, *form, in.offset_);
        }
        if (name == "change" && state.headless == nullptr &&
            (source->class_key == "textbox" ||
             source->class_key == "combobox")) {
            // An echo of a change the program made is not a user edit.
            const std::string typed = state.host->text(source->window);
            const auto known = source->values.find("text");
            if (known != source->values.end() &&
                std::holds_alternative<std::string>(known->second) &&
                std::get<std::string>(known->second) == typed) {
                return true;
            }
            source->values["text"] = Value{typed};
            source->list_index = -1;
            if (is_bindable(*source) &&
                !text_value(*source, "datafield").empty()) {
                source->values["datachanged"] = Value{true};
            }
        }
        const bool input = name == "click" || name == "dblclick" ||
                           name == "keydown" || name == "keyup" ||
                           name == "keypress" || name == "mousedown" ||
                           name == "mouseup" || name == "mousemove";
        if (input && !source->is_form) {
            const auto enabled = source->values.find("enabled");
            if (enabled != source->values.end() &&
                std::holds_alternative<bool>(enabled->second) &&
                !std::get<bool>(enabled->second)) {
                return true;
            }
            if (name == "click" && !focus_control(in, *form, source->name,
                                                  source->index, in.offset_)) {
                return false;
            }
        }
        if (name == "dblclick" && source->class_key == "dirlistbox" &&
            source->list_index >= 0 &&
            static_cast<std::size_t>(source->list_index) <
                source->items.size()) {
            // Double-clicking a directory makes it the current one.
            const Value previous = source->values["path"];
            source->values["path"] = Value{
                source->items[static_cast<std::size_t>(source->list_index)]};
            NativeFailure ignored;
            if (!file_list_changed(in, *source, "path", previous, ignored)) {
                return false;
            }
        }
        if (name == "userfocus") {
            // The user put the focus on a control (a host that draws its
            // controls itself, on a mouse click that raises no Click).
            // On a form: the form becomes the active one, its first tab
            // stop the focus.
            return source->is_form ? move_focus(in, *form, nullptr, true)
                                   : focus_control(in, *form, source->name,
                                                   source->index, in.offset_);
        }
        if (name == "userscroll" || name == "userscrollby") {
            if (source->is_scroll() && !event.arguments.empty()) {
                const double amount = std::get<double>(event.arguments[0]);
                const double base =
                    name == "userscroll" ? 0.0 : number_of(*source, "value");
                if (!focus_control(in, *form, source->name, source->index,
                                   in.offset_)) {
                    return false;
                }
                return scroll_to(in, *source, base + amount,
                                 name == "userscroll");
            }
            return true;
        }
        if (name == "usercheck") {
            // The user toggled a check-box list item.
            if (checked_list(*source) && !event.arguments.empty()) {
                const long index = std::get<long>(event.arguments[0]);
                if (index >= 0 &&
                    static_cast<std::size_t>(index) < source->chosen.size()) {
                    if (!focus_control(in, *form, source->name, source->index,
                                       in.offset_)) {
                        return false;
                    }
                    const auto at = static_cast<std::size_t>(index);
                    return set_check(in, *source, at, !source->chosen[at],
                                     false);
                }
            }
            return true;
        }
        if (name == "userselect") {
            if (source->is_list() && !event.arguments.empty()) {
                const long index = std::get<long>(event.arguments[0]);
                if (index >= 0 &&
                    static_cast<std::size_t>(index) < source->items.size()) {
                    if (!focus_control(in, *form, source->name, source->index,
                                       in.offset_)) {
                        return false;
                    }
                    if (flag_of(*source, "multiselect") &&
                        !checked_list(*source)) {
                        source->chosen[static_cast<std::size_t>(index)] =
                            !source->chosen[static_cast<std::size_t>(index)];
                    }
                    const long previous = source->list_index;
                    if (!select_item(in, *source, index, true)) {
                        return false;
                    }
                    return previous != index ||
                           raise_table_event(in, *source, "Click", {},
                                             in.offset_);
                }
            }
            return true;
        }
        if (name == "click" && !source->is_form) {
            if (source->class_key == "checkbox") {
                const auto current = source->values.find("value");
                const long now =
                    current == source->values.end()
                        ? 0
                        : static_cast<long>(as_double(current->second));
                source->values["value"] =
                    Value{Int16{static_cast<Int16>(now == 1 ? 0 : 1)}};
            } else if (source->class_key == "commandbutton") {
                // A button's Value is True while its own Click runs.
                source->values["value"] = Value{true};
            } else if (source->class_key == "optionbutton") {
                source->values["value"] = Value{true};
                clear_option_group(in, *form, *source);
            }
            push_state(in, *source);
        }
        // With KeyPreview the form sees key events first and can swallow
        // them by zeroing the key code.
        std::vector<ui::EventArgument> raw_arguments = event.arguments;
        if (name == "keypress") {
            state.script_typed = 0L;  // unless the handlers say otherwise
        }
        if ((name == "keydown" || name == "keyup" || name == "keypress") &&
            !source->is_form) {
            ControlObject* owner = control_of(*form);
            if (owner != nullptr && flag_of(*owner, "keypreview")) {
                auto preview =
                    table_arguments(*owner, event.name, event.arguments);
                typing.code = 0;
                if (!raise(in, *form, "", -1, name, preview, in.offset_)) {
                    return false;
                }
                const long left =
                    preview.empty() ? 0L : whole_value(preview[0]).value_or(0);
                if (left == 0) {
                    return true;
                }
                // The control sees what the form made of the key.
                raw_arguments[0] = left;
            }
        }
        if (name == "scripttype" && event.arguments.size() == 1U &&
            (source->class_key == "textbox" ||
             source->class_key == "combobox")) {
            // A scripted keystroke in a real window: the edit control gets
            // no input from the system, so the text changes here.
            const long given = std::holds_alternative<long>(event.arguments[0])
                                   ? std::get<long>(event.arguments[0])
                                   : 0L;
            return default_typing(
                in, *source,
                std::exchange(state.script_typed, std::nullopt)
                    .value_or(given));
        }
        if (name == "comctlinput" && source->comctl != nullptr &&
            event.arguments.size() == 2U) {
            // User input on a common control in the Win32 host.
            const std::string action =
                std::holds_alternative<std::string>(event.arguments[0])
                    ? std::get<std::string>(event.arguments[0])
                    : std::string{};
            const std::string rest =
                std::holds_alternative<std::string>(event.arguments[1])
                    ? std::get<std::string>(event.arguments[1])
                    : std::string{};
            ComctlSupport::from_host(*source, !state.host->echoes_common());
            const bool ok = ComctlSupport::user_input(in, *form, *source,
                                                      lower_text(action), rest);
            ComctlSupport::from_host(*source, false);
            if (state.host->echoes_common()) {
                comctl_push(in, *source);
            }
            return ok;
        }
        if (name == "dropon" && event.arguments.size() == 3U) {
            // The end of a mouse drag over `source` (the drop target).
            const auto from = state.bindings.find(
                static_cast<ui::WindowId>(std::get<long>(event.arguments[0])));
            state.drag_source = ui::kNoWindow;
            if (from == state.bindings.end()) {
                return true;
            }
            Target dragged;
            dragged.form = from->second.form.lock();
            dragged.control = from->second.control;
            dragged.index = from->second.index;
            Target target;
            target.form = form;
            target.control = source->is_form ? std::string{} : source->name;
            target.index = source->index;
            if (dragged.form == nullptr) {
                return true;
            }
            const ControlObject* scale_owner =
                is_surface(*source) ? source : control_of(*form);
            return drop_on(in, dragged, target,
                           from_twips_x(*scale_owner,
                                        std::get<double>(event.arguments[1])),
                           from_twips_y(*scale_owner,
                                        std::get<double>(event.arguments[2])));
        }
        if ((name == "mousedown" || name == "mouseup" || name == "mousemove") &&
            raw_arguments.size() == 4U) {
            state.mouse_at = {std::get<double>(raw_arguments[2]),
                              std::get<double>(raw_arguments[3])};
            // The host reports twips. A form and a picture box give their own
            // scale units, and so does the form for a control of a library;
            // the other controls give twips (measured from VB6, REQ-0289).
            const bool library =
                source->comctl != nullptr || source->is_activex();
            const ControlObject* scale_owner =
                is_surface(*source)                    ? source
                : library && !in_frame(*form, *source) ? control_of(*form)
                                                       : nullptr;
            if (scale_owner != nullptr) {
                raw_arguments[2] = from_twips_x(
                    *scale_owner, std::get<double>(raw_arguments[2]));
                raw_arguments[3] = from_twips_y(
                    *scale_owner, std::get<double>(raw_arguments[3]));
            }
            if (name == "mousedown" && !source->is_form &&
                number_of(*source, "dragmode") == 1.0) {
                // DragMode = Automatic: the press starts a drag.
                state.drag_source = source->window;
                state.host->begin_drag(source->window);
            }
        }
        auto arguments = table_arguments(*source, event.name, raw_arguments);
        if (!raise(in, *form, source->is_form ? std::string{} : source->name,
                   source->index, name, arguments, in.offset_)) {
            typing.code = 0;  // an error ends the program
            return false;
        }
        if (name == "keypress" && !arguments.empty()) {
            typing.code = whole_value(arguments[0]).value_or(0);
            state.script_typed = typing.code;
            typing.finish();
        }
        if (name == "click" && !source->is_form &&
            source->class_key == "commandbutton") {
            source->values["value"] = Value{false};
        }
        if (name == "keypress" && !arguments.empty() &&
            state.headless != nullptr && !source->is_form &&
            (source->class_key == "textbox" ||
             source->class_key == "combobox")) {
            return default_typing(in, *source,
                                  whole_value(arguments[0]).value_or(0));
        }
        if (name == "keypress" && !arguments.empty() &&
            state.headless == nullptr && !source->is_form) {
            const long typed = whole_value(arguments[0]).value_or(0);
            bool handled = false;
            if (typed != 0 && !host_typing(in, *source, 0, 0, typed, handled)) {
                return false;
            }
        }
        if (name == "keydown" && !arguments.empty()) {
            const long code = whole_value(arguments[0]).value_or(0);
            const long shift = arguments.size() > 1U
                                   ? whole_value(arguments[1]).value_or(0)
                                   : 0;
            bool handled = false;
            if (code == 32 && shift == 0 && checked_list(*source) &&
                source->list_index >= 0) {
                // Space toggles the current item: Click, then ItemCheck.
                handled = true;
                const auto at = static_cast<std::size_t>(source->list_index);
                if (!raise_table_event(in, *source, "Click", {}, in.offset_) ||
                    !set_check(in, *source, at, !source->chosen[at], false)) {
                    return false;
                }
            }
            if (!handled && code != 0 && state.headless == nullptr &&
                !source->is_form &&
                !host_typing(in, *source, code, shift, 0, handled)) {
                return false;
            }
            if (code != 0 && !handled) {
                return key_default(in, *form, *source, code, shift);
            }
        }
        return true;
    }

    static void loaded_forms(Interpreter& in, std::vector<Value>& items) {
        if (!in.forms_) {
            return;
        }
        for (const auto& weak : in.forms_->loaded) {
            if (const auto form = weak.lock()) {
                items.push_back(Value{ObjectInstance{form}});
            }
        }
    }

    [[nodiscard]] static std::shared_ptr<InstanceData> find_form(
        Interpreter& in, const std::string& name) {
        if (in.forms_ != nullptr) {
            for (const auto& weak : in.forms_->loaded) {
                if (const auto form = weak.lock()) {
                    const auto* object = control_of(*form);
                    if (object != nullptr && lower_text(object->name) == name) {
                        return form;
                    }
                }
            }
        }
        const auto variable = in.find_variable_raw(name);
        if (variable.value != nullptr) {
            if (const auto* holder =
                    std::get_if<ObjectInstance>(variable.value)) {
                return holder->data;
            }
        }
        return nullptr;
    }

    // `target` is `Form.Control`, `Form.Control(3)`, `Control` or `Form`.
    struct Target {
        std::shared_ptr<InstanceData> form;
        std::string control;
        long index{-1};
    };

    [[nodiscard]] static bool resolve_target(Interpreter& in,
                                             const std::string& text,
                                             Target& target) {
        std::string form_name;
        std::string control = lower_text(text);
        const auto dot = control.find('.');
        if (dot != std::string::npos) {
            form_name = control.substr(0, dot);
            control = control.substr(dot + 1U);
        }
        const auto paren = control.find('(');
        if (paren != std::string::npos) {
            target.index = std::atol(control.c_str() + paren + 1U);
            control = control.substr(0, paren);
        }
        if (!form_name.empty()) {
            target.form = find_form(in, form_name);
        } else {
            // A bare name: a form, else a control of a loaded form.
            target.form = find_form(in, control);
            if (target.form != nullptr) {
                control.clear();
            } else if (in.forms_) {
                for (const auto& weak : in.forms_->loaded) {
                    const auto form = weak.lock();
                    if (form != nullptr &&
                        control_named(*form, control, target.index) !=
                            nullptr) {
                        target.form = form;
                        break;
                    }
                }
            }
        }
        target.control = control;
        return target.form != nullptr;
    }

    // Raises DragOver then DragDrop on `destination` with `source` as the
    // dragged control (the scripted equivalent of a mouse drag).
    [[nodiscard]] static bool drop_on(Interpreter& in, const Target& source,
                                      const Target& destination, const double x,
                                      const double y) {
        ControlObject* dragged =
            control_named(*source.form, source.control, source.index);
        if (dragged == nullptr) {
            return true;
        }
        runtime(in).drag_source = dragged->window;
        const Value source_value = control_value(*source.form, *dragged);
        for (const char* event : {"dragover", "dragdrop"}) {
            std::vector<Value> arguments{source_value,
                                         Value{static_cast<float>(x)},
                                         Value{static_cast<float>(y)}};
            if (std::string_view(event) == "dragover") {
                arguments.push_back(Value{Int16{0}});  // vbEnter
            }
            if (!raise(in, *destination.form, destination.control,
                       destination.index, event, arguments, in.offset_)) {
                return false;
            }
        }
        runtime(in).drag_source = ui::kNoWindow;
        return true;
    }

    // ----- OLE drag and drop (REQ-0114) ---------------------------------

    static constexpr char kFolderEnd =
#ifdef _WIN32
        '\\';
#else
        '/';
#endif
    [[nodiscard]] static std::size_t offset_of(const Interpreter& in) {
        return in.offset_;
    }

    // A new DataObject, or Nothing when the program never names one: it has
    // no handler that could use it then.
    [[nodiscard]] static std::optional<Value> make_data_object(
        Interpreter& in, const bool target) {
        if (!in.class_definitions_.contains("wfcdataobject")) {
            return Value{Nothing{}};
        }
        auto made = in.instantiate_class("wfcdataobject", in.offset_);
        if (made.has_value()) {
            if (const auto* held = std::get_if<ObjectInstance>(&*made)) {
                held->data->fields.variables["mtarget"] = Value{target};
            }
        }
        return made;
    }

    // The text an OLEDragMode = Automatic control drags.
    [[nodiscard]] static std::string ole_text(Interpreter& in,
                                              ControlObject& control) {
        std::string text;
        if (control.is_list() && control.class_key != "combobox") {
            for (std::size_t i = 0; i < control.items.size(); ++i) {
                const bool taken =
                    number_of(control, "multiselect") != 0.0
                        ? i < control.chosen.size() && control.chosen[i]
                        : static_cast<long>(i) == control.list_index;
                if (taken) {
                    text += (text.empty() ? "" : "\r\n") + control.items[i];
                }
            }
            return text;
        }
        std::vector<CallArgument> none;
        Value chosen{std::string{}};
        NativeFailure problem;
        if (control.get(in, "seltext", none, chosen, problem)) {
            text = text_of(chosen);
        }
        return text;
    }

    // What an OLEDragMode = Automatic control offers (measured with VB6).
    static void ole_prefill(Interpreter& in, ControlObject& control,
                            ui::OleData& data, long& allowed) {
        if (control.class_key == "textbox" || control.class_key == "combobox" ||
            control.class_key == "listbox") {
            data.push_back(
                {1, text_to_ansi_bytes(ole_text(in, control)), true, false});
            allowed = control.class_key == "listbox" ? 1 : 3;
        } else if (control.class_key == "filelistbox") {
            std::string path = text_value(control, "path");
            if (!path.empty() && path.back() != kFolderEnd) {
                path += kFolderEnd;
            }
            std::string names;
            std::istringstream lines(ole_text(in, control));
            for (std::string line; std::getline(lines, line);) {
                if (!line.empty() && line.back() == '\r') {
                    line.pop_back();
                }
                names += path + line;
                names.push_back('\0');
            }
            if (!names.empty()) {
                data.push_back({15, names, false, false});
            }
            allowed = 1;
        } else {
            const auto held = control.values.find("picture");
            const PictureObject* picture = held != control.values.end()
                                               ? picture_of(held->second)
                                               : nullptr;
            if (picture != nullptr && !picture->bytes.empty()) {
                data.push_back({2, picture->bytes, false, false});
                data.push_back({8, picture->bytes, false, false});
            }
            allowed = 3;
        }
    }

    // One value given to DataObject.SetData, as the bytes of its format.
    [[nodiscard]] static ui::OleItem ole_item(const long format,
                                              const Value& value,
                                              const bool late) {
        ui::OleItem item;
        item.format = format;
        item.late = late;
        if (const PictureObject* picture = picture_of(value)) {
            item.data = picture->bytes;
        } else if (const auto* array = std::get_if<ArrayValue>(&value);
                   array != nullptr && (format == 1 || format == 7)) {
            // As text a Byte array is a string in VB6's own form.
            std::u16string units;
            for (std::size_t i = 0; i < array->elements.size(); i += 2U) {
                const auto part = [&](const std::size_t at) {
                    return at < array->elements.size()
                               ? whole_value(array->elements[at]).value_or(0)
                               : 0;
                };
                units.push_back(
                    static_cast<char16_t>(part(i) | (part(i + 1U) << 8)));
            }
            item.text = true;
            item.data = text_to_ansi_bytes(from_utf16_units(units));
        } else if (array != nullptr) {
            for (const auto& element : array->elements) {
                item.data.push_back(
                    static_cast<char>(whole_value(element).value_or(0) & 0xFF));
            }
        } else if (!late) {
            item.text = true;
            item.data = text_to_ansi_bytes(text_of(value));
        }
        return item;
    }

    // The formats of the DataObject of a drag this program starts.
    [[nodiscard]] static ui::OleData ole_items(const Value& object) {
        ui::OleData data;
        const auto* held = std::get_if<ObjectInstance>(&object);
        if (held == nullptr) {
            return data;
        }
        auto& fields = held->data->fields.variables;
        const auto count = whole_value(fields["mcount"]).value_or(0);
        const auto* formats = std::get_if<ArrayValue>(&fields["mformats"]);
        const auto* values = std::get_if<ArrayValue>(&fields["mdata"]);
        const auto* late = std::get_if<ArrayValue>(&fields["mlate"]);
        std::string names;
        if (const auto* files =
                std::get_if<ObjectInstance>(&fields["mfiles"])) {
            auto& inner = files->data->fields.variables;
            const auto many = whole_value(inner["mcount"]).value_or(0);
            if (const auto* list = std::get_if<ArrayValue>(&inner["mnames"])) {
                for (Integer i = 0; i < many; ++i) {
                    names +=
                        text_of(list->elements[static_cast<std::size_t>(i)]);
                    names.push_back('\0');
                }
            }
        }
        if (formats == nullptr || values == nullptr || late == nullptr) {
            return data;
        }
        for (Integer i = 0; i < count; ++i) {
            const auto at = static_cast<std::size_t>(i);
            const long format = whole_value(formats->elements[at]).value_or(0);
            if (format == 15) {
                // Data.Files is offered once SetData names vbCFFiles.
                if (!names.empty()) {
                    data.push_back({15, names, false, false});
                }
            } else {
                const auto* waits = std::get_if<bool>(&late->elements[at]);
                data.push_back(ole_item(format, values->elements[at],
                                        waits != nullptr && *waits));
            }
        }
        return data;
    }

    // Fills the DataObject of OLEStartDrag with what the control offers.
    static void ole_fill(const Value& object, const ui::OleData& data) {
        const auto* held = std::get_if<ObjectInstance>(&object);
        if (held == nullptr) {
            return;
        }
        ArrayValue formats{};
        formats.is_dynamic = true;
        formats.is_allocated = true;
        formats.lower_bound = 1;
        ArrayValue values = formats;
        ArrayValue late = formats;
        formats.element_type_index = Value{Integer{}}.index();
        values.is_variant_element = true;
        values.element_type_index = Value{Empty{}}.index();
        late.element_type_index = Value{false}.index();
        for (const auto& item : data) {
            Value value{ansi_bytes_to_text(item.data)};
            if (item.format == 15) {
                value = Value{Empty{}};  // the names are in ole_files
            } else if (!item.text) {
                value = ole_picture(item.data);
            }
            formats.elements.push_back(
                Value{static_cast<Integer>(item.format)});
            values.elements.push_back(std::move(value));
            late.elements.push_back(Value{item.format == 15});
        }
        auto& fields = held->data->fields.variables;
        fields["mcount"] = Value{static_cast<Integer>(formats.elements.size())};
        if (!formats.elements.empty()) {
            fields["mformats"] = Value{std::move(formats)};
            fields["mdata"] = Value{std::move(values)};
            fields["mlate"] = Value{std::move(late)};
        }
    }

    [[nodiscard]] static Value ole_picture(const std::string& bytes) {
        PictureInfo info;
        return read_picture_header(bytes, info)
                   ? make_picture_value(bytes, info)
                   : make_empty_picture_value();
    }

    // `OLEDrag`, or the mouse dragging an OLEDragMode = Automatic control:
    // OLEStartDrag, the drag itself, OLECompleteDrag. False: a handler
    // failed.
    [[nodiscard]] static bool start_ole_drag(Interpreter& in,
                                             InstanceData& form,
                                             ControlObject& control) {
        auto& state = ole_runtime(in);
        if (!std::holds_alternative<Nothing>(state.ole_source) ||
            state.ole_from.form.lock() != nullptr) {
            return true;  // one drag at a time
        }
        const auto binding = state.bindings.find(control.window);
        if (binding == state.bindings.end()) {
            return true;
        }
        const std::string name = control.is_form ? std::string{} : control.name;
        const long index = control.index;
        const bool automatic = number_of(control, "oledragmode") == 1.0;
        ui::OleData offered;
        long allowed = 0;
        if (automatic) {
            ole_prefill(in, control, offered, allowed);
        }
        auto made = make_data_object(in, false);
        if (!made.has_value()) {
            return false;
        }
        struct Session {
            FormRuntime& state;
            explicit Session(FormRuntime& runtime) : state(runtime) {}
            ~Session() {
                state.ole_source = Value{Nothing{}};
                state.ole_from = WindowBinding{};
                state.ole_to_self = false;
            }
        } session{state};
        state.ole_source = *made;
        state.ole_from = binding->second;
        ole_fill(*made, offered);
        std::vector<Value> start{*made, Value{static_cast<Integer>(allowed)}};
        if (!raise(in, form, name, index, "olestartdrag", start, in.offset_)) {
            return false;
        }
        allowed = whole_value(start[1]).value_or(0);
        if (!std::holds_alternative<Nothing>(*made)) {
            ui::OleData given = ole_items(*made);
            // The program may keep the file names the control put there.
            for (const auto& item : offered) {
                if (item.format == 15 &&
                    std::none_of(given.begin(), given.end(),
                                 [](const ui::OleItem& one) {
                                     return one.format == 15;
                                 })) {
                    given.push_back(item);
                }
            }
            offered = std::move(given);
        }
        ControlObject* from = control_named(form, name, index);
        if (offered.empty() || from == nullptr) {
            return true;  // nothing to drag: not even OLECompleteDrag
        }
        const long effect =
            state.host->ole_drag(from->window, offered, allowed);
        if (std::exchange(state.ole_failed, false)) {
            return false;
        }
        from = control_named(form, name, index);
        if (from == nullptr) {
            return true;
        }
        if (automatic && effect == 2 && !state.ole_to_self &&
            !ole_remove(in, *from)) {
            return false;
        }
        std::vector<Value> done{Value{static_cast<Integer>(effect)}};
        return raise(in, form, name, index, "olecompletedrag", done,
                     in.offset_);
    }

    [[nodiscard]] static bool ole_assign(Interpreter& in,
                                         ControlObject& control,
                                         const std::string& property,
                                         const Value& value) {
        std::vector<CallArgument> none;
        NativeFailure problem;
        static_cast<void>(control.put(in, property, none, value, problem));
        return problem.number == 0;
    }

    // What was moved out of an automatic source leaves it.
    [[nodiscard]] static bool ole_remove(Interpreter& in,
                                         ControlObject& control) {
        if (has_edit(control)) {
            return ole_assign(in, control, "seltext", Value{std::string{}});
        }
        if (control.class_key == "picturebox" || control.class_key == "image") {
            return ole_assign(in, control, "picture",
                              make_empty_picture_value());
        }
        return true;
    }

    // Text dropped on an OLEDropMode = Automatic text box goes where the
    // pointer is and is selected. Dropping a selection on itself does
    // nothing; moving it inside its box takes it from its old place.
    [[nodiscard]] static long ole_drop_text(Interpreter& in,
                                            ControlObject& control,
                                            const std::string& text,
                                            const long effect,
                                            const long position) {
        auto& state = runtime(in);
        const auto form = control.self.lock();
        const auto number = [&](const char* property) {
            std::vector<CallArgument> none;
            Value value{Integer{0}};
            NativeFailure problem;
            static_cast<void>(control.get(in, property, none, value, problem));
            return static_cast<long>(whole_value(value).value_or(0));
        };
        const auto length = [&]() {
            return static_cast<long>(text_value(control, "text").size());
        };
        const auto assign = [&](const char* property, const long value) {
            return ole_assign(in, control, property,
                              Value{static_cast<Integer>(value)});
        };
        const auto source = state.bindings.find(control.window);
        const bool own =
            source != state.bindings.end() &&
            state.ole_from.form.lock() != nullptr &&
            state.ole_from.form.lock() == source->second.form.lock() &&
            state.ole_from.control == source->second.control &&
            state.ole_from.index == source->second.index;
        const long from = number("selstart");
        const long taken = number("sellength");
        long at = position < 0 ? length() : std::min(position, length());
        if (own && taken > 0 && at >= from && at <= from + taken) {
            return 0;
        }
        const long before = length();
        bool ok = assign("selstart", at) && assign("sellength", 0);
        std::string fitting = text;
        if (const long limit =
                static_cast<long>(number_of(control, "maxlength"));
            limit > 0) {
            fitting.resize(std::min<std::size_t>(
                fitting.size(),
                static_cast<std::size_t>(std::max(0L, limit - before))));
        }
        ok = ok && ole_assign(in, control, "seltext", Value{fitting});
        const long added = length() - before;
        if (ok && own && effect == 2) {
            const long old = at <= from ? from + added : from;
            ok = assign("selstart", old) && assign("sellength", taken) &&
                 ole_assign(in, control, "seltext", Value{std::string{}});
            if (at > from) {
                at -= taken;
            }
            state.ole_to_self = true;
        }
        ok = ok && assign("selstart", at) && assign("sellength", added);
        if (!ok) {
            state.ole_failed = true;
        }
        return effect;
    }

    // One line of the scripted input.
    [[nodiscard]] static bool run_script_line(Interpreter& in,
                                              const std::string& line) {
        std::istringstream words(line);
        std::string command;
        words >> command;
        command = lower_text(command);
        if (command.empty() || command.front() == '#' ||
            command.front() == '\'') {
            return true;
        }
        std::string target_text;
        words >> target_text;
        std::string rest;
        std::getline(words, rest);
        if (!rest.empty() && rest.front() == ' ') {
            rest.erase(0, 1);
        }
        auto& state = runtime(in);
        if (command == "trace") {
            // Print the drawing operations since the last `trace`.
            if (state.headless != nullptr) {
                for (const auto& drawn : state.headless->take_drawing()) {
                    if (in.has_output_line_ && !in.output_line_open_) {
                        in.output_.push_back('\n');
                    }
                    in.output_ += drawn;
                    in.has_output_line_ = true;
                    in.output_line_open_ = false;
                }
            }
            return true;
        }
        if (command == "messages") {
            // messages: prints the message boxes shown since the last call.
            for (const auto& text : in.message_log_) {
                if (in.has_output_line_ && !in.output_line_open_) {
                    in.output_.push_back('\n');
                }
                // One line each: a line break in the text shows as " / ".
                std::string one_line;
                for (std::size_t i = 0; i < text.size(); ++i) {
                    if (text[i] == '\r') {
                        continue;
                    }
                    if (text[i] == '\n') {
                        one_line += " / ";
                    } else {
                        one_line.push_back(text[i]);
                    }
                }
                in.output_ += "msgbox: " + one_line;
                in.has_output_line_ = true;
                in.output_line_open_ = false;
            }
            in.message_log_.clear();
            return true;
        }
        if (command == "waitfor") {
            // waitfor <control> <property> <value>: lets events and sockets
            // run until the property reads as the value (30 seconds at most),
            // so a script can wait for what another program sends. The
            // control may not exist yet: it is looked for again each time.
            std::istringstream words_in(rest);
            std::string property;
            words_in >> property;
            std::string wanted;
            std::getline(words_in, wanted);
            while (!wanted.empty() && wanted.front() == ' ') {
                wanted.erase(0, 1);
            }
            property = lower_text(property);
            const auto until =
                std::chrono::steady_clock::now() + std::chrono::seconds(30);
            while (std::chrono::steady_clock::now() < until) {
                Target found;
                if (resolve_target(in, target_text, found)) {
                    ControlObject* watched =
                        control_named(*found.form, found.control, found.index);
                    if (watched != nullptr) {
                        std::vector<CallArgument> none;
                        Value value{Empty{}};
                        NativeFailure problem;
                        if (watched->get(in, property, none, value, problem) &&
                            problem.number == 0) {
                            std::string text = Interpreter::render(value);
                            const auto blank = [](const char c) {
                                return c == ' ' || c == '\n' || c == '\r' ||
                                       c == '\t';
                            };
                            while (!text.empty() && blank(text.front())) {
                                text.erase(0, 1);
                            }
                            while (!text.empty() && blank(text.back())) {
                                text.pop_back();
                            }
                            if (text == wanted) {
                                return true;
                            }
                        }
                    }
                }
                if (!ocx_poll_sockets(in)) {
                    return false;
                }
                if (state.headless != nullptr) {
                    state.headless->advance_time(5);
                    std::this_thread::sleep_for(std::chrono::milliseconds(5));
                } else if (const auto event = state.host->next_event(false)) {
                    if (!dispatch(in, *event)) {
                        return false;
                    }
                } else {
                    std::this_thread::sleep_for(std::chrono::milliseconds(5));
                }
            }
            return true;
        }
        if (command == "answer") {
            state.answers.emplace_back(lower_text(target_text), rest);
            return true;
        }
        if (command == "wait" || command == "waitclock") {
            // `wait <ms>` lets events and sockets run for that long;
            // `waitclock <ms since 1970>` until that wall-clock time, so
            // programs that share a virtual LAN can act in step.
            const bool absolute = command == "waitclock";
            const long long amount = std::atoll(target_text.c_str());
            if (state.headless != nullptr && !absolute && !net::virtual_lan()) {
                state.headless->advance_time(static_cast<long>(amount));
                return ocx_poll_sockets(in);
            }
            const auto until =
                absolute ? std::chrono::system_clock::
                               time_point{std::chrono::milliseconds(amount)}
                         : std::chrono::system_clock::now() +
                               std::chrono::milliseconds(amount);
            while (std::chrono::system_clock::now() < until) {
                if (!ocx_poll_sockets(in)) {
                    return false;
                }
                if (state.headless != nullptr) {
                    state.headless->advance_time(5);
                    std::this_thread::sleep_for(std::chrono::milliseconds(5));
                } else if (const auto event = state.host->next_event(false)) {
                    if (!dispatch(in, *event)) {
                        return false;
                    }
                } else {
                    std::this_thread::sleep_for(std::chrono::milliseconds(5));
                }
            }
            return true;
        }
        if (command == "screenshot") {
            // screenshot <form> [moment]: a PNG of the form (with
            // --screenshots).
            Target shot;
            if (resolve_target(in, target_text, shot) && shot.form != nullptr) {
                if (const ControlObject* form_object = control_of(*shot.form)) {
                    screenshot(in, *form_object,
                               rest.empty() ? "script" : rest.c_str());
                }
            }
            return true;
        }
        if (command == "pump") {
            // pump <ms>: let the Winsock controls run for that long.
            const auto until =
                std::chrono::steady_clock::now() +
                std::chrono::milliseconds(std::atol(target_text.c_str()));
            while (std::chrono::steady_clock::now() < until) {
                if (!ocx_poll_sockets(in)) {
                    return false;
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }
            return true;
        }
        if (command == "ui") {
            // ui <target> <action> [arguments]: a scripted action on a
            // common control (select a tab, click a button, ...).
            Target ui_target;
            if (!resolve_target(in, target_text, ui_target)) {
                return true;
            }
            ControlObject* ui_object = control_named(
                *ui_target.form, ui_target.control, ui_target.index);
            if (ui_object == nullptr || ui_object->comctl == nullptr) {
                return true;
            }
            std::istringstream parts(rest);
            std::string action;
            parts >> action;
            std::string tail;
            std::getline(parts, tail);
            if (!tail.empty() && tail.front() == ' ') {
                tail.erase(0, 1);
            }
            const bool done = ComctlSupport::user_input(
                in, *ui_target.form, *ui_object, lower_text(action), tail);
            // A tab chosen by the mouse shows by itself, one chosen here
            // does not. (The event may have unloaded the form.)
            ControlObject* const shown = control_named(
                *ui_target.form, ui_target.control, ui_target.index);
            if (done && shown == ui_object && shown->class_key == "tabstrip") {
                comctl_push(in, *shown);
            }
            return done;
        }
        if (command == "oledrag") {
            // oledrag <source> <destination> [x y]
            std::istringstream tail(rest);
            std::string destination_text;
            double x = 0;
            double y = 0;
            tail >> destination_text >> x >> y;
            Target source;
            Target destination;
            if (!resolve_target(in, target_text, source) ||
                !resolve_target(in, destination_text, destination)) {
                return true;
            }
            ControlObject* from =
                control_named(*source.form, source.control, source.index);
            const ControlObject* to = control_named(
                *destination.form, destination.control, destination.index);
            if (from == nullptr || to == nullptr || state.headless == nullptr) {
                return true;
            }
            state.headless->aim_ole_drag(to->window, x, y);
            return start_ole_drag(in, *source.form, *from);
        }
        if (command == "drag") {
            // drag <source> <destination> [x y]
            std::istringstream tail(rest);
            std::string destination_text;
            double x = 0;
            double y = 0;
            tail >> destination_text >> x >> y;
            Target source;
            Target destination;
            if (!resolve_target(in, target_text, source) ||
                !resolve_target(in, destination_text, destination)) {
                return true;
            }
            return drop_on(in, source, destination, x, y);
        }
        if (command == "press") {
            long code = 0;
            long shift = 0;
            long ascii = 0;
            if (!parse_key(target_text, code, shift, ascii)) {
                return true;
            }
            const ui::WindowId at = state.host->focus();
            const ui::WindowId window =
                at != ui::kNoWindow
                    ? at
                    : (state.loaded.empty() || !state.loaded.front().lock()
                           ? ui::kNoWindow
                           : control_of(*state.loaded.front().lock())->window);
            if (window == ui::kNoWindow) {
                return true;
            }
            state.host->post_event(
                ui::UiEvent{window, "KeyDown", {code, shift}});
            if (ascii != 0) {
                state.host->post_event(
                    ui::UiEvent{window, "KeyPress", {ascii}});
            }
            state.host->post_event(ui::UiEvent{window, "KeyUp", {code, shift}});
            return true;
        }
        Target target;
        if (!resolve_target(in, target_text, target)) {
            return true;  // input for a window that is gone is dropped
        }
        ControlObject* object =
            control_named(*target.form, target.control, target.index);
        if (object == nullptr || object->window == ui::kNoWindow) {
            return true;
        }
        if (command == "get") {
            // get <control> <property>: prints "<control>.<property> = value"
            // to the program's output, so a script can state what it expects.
            std::string property = lower_text(rest);
            while (!property.empty() && property.back() == ' ') {
                property.pop_back();
            }
            // `list(7)` reads an indexed property: each comma-separated
            // item in the parentheses is an argument, a number when it reads
            // as one and otherwise text (quotes optional).
            std::vector<CallArgument> arguments;
            if (const auto open = property.find('(');
                open != std::string::npos && property.back() == ')') {
                std::string inside =
                    rest.substr(open + 1, property.size() - open - 2);
                property.erase(open);
                while (!property.empty() && property.back() == ' ') {
                    property.pop_back();
                }
                std::istringstream items(inside);
                std::string item;
                while (std::getline(items, item, ',')) {
                    while (!item.empty() && item.front() == ' ') {
                        item.erase(0, 1);
                    }
                    while (!item.empty() && item.back() == ' ') {
                        item.pop_back();
                    }
                    Value argument{item};
                    char* end = nullptr;
                    const double number = std::strtod(item.c_str(), &end);
                    if (!item.empty() && end == item.c_str() + item.size()) {
                        const bool whole =
                            number >= -2147483648.0 && number <= 2147483647.0 &&
                            number == static_cast<double>(
                                          static_cast<Integer>(number));
                        argument = whole ? Value{static_cast<Integer>(number)}
                                         : Value{number};
                    } else if (item.size() >= 2 && item.front() == '"' &&
                               item.back() == '"') {
                        argument = Value{item.substr(1, item.size() - 2)};
                    }
                    arguments.push_back(
                        CallArgument{argument, nullptr, false, {}});
                }
            }
            Value value{Empty{}};
            NativeFailure problem;
            if (!object->get(in, property, arguments, value, problem) ||
                problem.number != 0) {
                value = Value{std::string{"<error>"}};
            }
            std::string text;
            if (const PictureObject* picture = picture_of(value)) {
                text = picture->handle == 0 ? "empty" : "picture";
            } else if (std::holds_alternative<ObjectInstance>(value)) {
                text = "<object>";
            } else {
                text = Interpreter::render(value);
                while (!text.empty() && text.front() == ' ') {
                    text.erase(0, 1);
                }
                while (!text.empty() && text.back() == ' ') {
                    text.pop_back();
                }
            }
            if (in.has_output_line_ && !in.output_line_open_) {
                in.output_.push_back('\n');
            }
            in.output_ += target_text + "." + rest + " = " + text;
            in.has_output_line_ = true;
            in.output_line_open_ = false;
            return true;
        }
        if (command == "let") {
            // let <control> <property> <value>: sets the property as the
            // program's code would (a number when the value reads as one),
            // so a script can put the caret of a text box somewhere.
            std::istringstream parts(rest);
            std::string property;
            parts >> property;
            std::string text;
            std::getline(parts, text);
            if (!text.empty() && text.front() == ' ') {
                text.erase(0, 1);
            }
            Value value{text};
            char* end = nullptr;
            const double number = std::strtod(text.c_str(), &end);
            if (!text.empty() && end == text.c_str() + text.size()) {
                value = Value{number};
            }
            std::vector<CallArgument> none;
            NativeFailure problem;
            static_cast<void>(
                object->put(in, lower_text(property), none, value, problem));
            return true;
        }
        if (command == "click") {
            state.host->post_event(ui::UiEvent{object->window, "Click", {}});
        } else if (command == "dblclick") {
            state.host->post_event(ui::UiEvent{object->window, "Click", {}});
            state.host->post_event(ui::UiEvent{object->window, "DblClick", {}});
        } else if ((command == "scroll" || command == "scrollby") &&
                   object->is_scroll()) {
            state.host->post_event(
                ui::UiEvent{object->window,
                            command == "scroll" ? "UserScroll" : "UserScrollBy",
                            {static_cast<double>(std::atof(rest.c_str()))}});
        } else if (command == "select" && object->is_list()) {
            const long index = std::atol(rest.c_str());
            state.host->post_event(
                ui::UiEvent{object->window, "UserSelect", {index}});
        } else if (command == "mousedown" || command == "mouseup" ||
                   command == "mousemove") {
            // mouse<kind> <target> [button x y]: twips inside the target.
            std::istringstream numbers(rest);
            long button = 1;
            double x = 0;
            double y = 0;
            numbers >> button >> x >> y;
            if (command == "mouseup" && state.drag_source != ui::kNoWindow) {
                state.host->post_event(
                    ui::UiEvent{object->window,
                                "DropOn",
                                {static_cast<long>(state.drag_source), x, y}});
            } else {
                state.host->post_event(
                    ui::UiEvent{object->window,
                                command == "mousedown" ? "MouseDown"
                                : command == "mouseup" ? "MouseUp"
                                                       : "MouseMove",
                                {button, 0L, x, y}});
            }
        } else if (command == "focus") {
            return focus_control(in, *target.form, target.control, target.index,
                                 in.offset_);
        } else if (command == "set" || command == "type") {
            if (command == "set") {
                const Value text{rest};
                object->values["text"] = text;
                if (has_edit(*object)) {
                    object->list_index = -1;
                }
                if (is_bindable(*object) &&
                    !text_value(*object, "datafield").empty()) {
                    object->values["datachanged"] = Value{true};
                }
                state.host->set_text(object->window, rest);
                state.host->post_event(
                    ui::UiEvent{object->window, "Change", {}});
            } else {
                for (const char c : rest) {
                    const long code =
                        std::toupper(static_cast<unsigned char>(c));
                    state.host->post_event(
                        ui::UiEvent{object->window, "KeyDown", {code, 0L}});
                    state.host->post_event(ui::UiEvent{
                        object->window,
                        "KeyPress",
                        {static_cast<long>(static_cast<unsigned char>(c))}});
                    if (state.headless == nullptr) {
                        state.host->post_event(
                            ui::UiEvent{object->window,
                                        "ScriptType",
                                        {static_cast<long>(
                                            static_cast<unsigned char>(c))}});
                    }
                    state.host->post_event(
                        ui::UiEvent{object->window, "KeyUp", {code, 0L}});
                }
            }
        } else if (command == "close") {
            return unload(in, *target.form, 0, in.offset_);
        }
        return true;
    }

    // Runs input until the script is exhausted; then closes every form.
    static void load_script(Interpreter& in) {
        auto& state = runtime(in);
        if (!state.script_loaded) {
            state.script_loaded = true;
            if (!in.ui_script_.empty()) {
                std::ifstream stream(in.ui_script_);
                std::string line;
                while (std::getline(stream, line)) {
                    if (!line.empty() && line.back() == '\r') {
                        line.pop_back();
                    }
                    state.script.push_back(line);
                }
            }
        }
    }

    // Handles one queued event or one script line. `progressed` is false
    // when there was nothing to do; the result is false on a handler error.
    [[nodiscard]] static bool step(Interpreter& in, bool& progressed) {
        auto& state = runtime(in);
        flush_repaints(in);
        load_script(in);
        progressed = true;
        if (state.ended) {
            progressed = false;
            return true;
        }
        // A scripted headless run polls sockets in `pump`, `wait` and DoEvents
        // only, so a script's order of events stays deterministic.
        if (state.headless == nullptr && in.exit_after_ms_ > 0 &&
            !state.exit_armed) {
            state.exit_armed = true;
            state.host->wake_timer(1, in.exit_after_ms_);
        }
        if (state.exit_requested) {
            progressed = false;
            return true;
        }
        bool ok = state.headless != nullptr || ocx_poll_sockets(in);
        if (!ok) {
            // A Winsock handler failed.
        } else if (const auto event = state.host->next_event(
                       state.headless == nullptr && !state.host->exhausted() &&
                       in.ui_script_.empty())) {
            if (event->name == "WfcExit") {
                state.exit_requested = true;
                state.host->wake_timer(1, 0);
                ok = true;
            } else if (event->name == "WfcWake") {
                ok = true;  // the poll at the top of the step has run
            } else {
                ok = dispatch(in, *event);
            }
        } else if (!state.pending_shows.empty()) {
            ok = flush_shows(in);
        } else if (deliver_pending_key(in)) {
            ok = true;
        } else if (state.script_next < state.script.size()) {
            ok = run_script_line(in, state.script[state.script_next++]);
        } else {
            progressed = false;
            return true;
        }
        if (!ok && in.end_requested_) {
            // `End` in a handler stops the program without unloading forms.
            in.error_ = wfc::Evaluation{};
            state.ended = true;
            progressed = false;
            return true;
        }
        return ok;
    }

    // `Form.Show vbModal`: runs input until the form is hidden or unloaded.
    // When the input ends the user "closes" the form.
    [[nodiscard]] static bool run_modal(Interpreter& in, InstanceData& form) {
        auto* object = control_of(form);
        auto& state = runtime(in);
        const ui::WindowId window =
            object != nullptr ? object->window : ui::kNoWindow;
        state.modal.push_back(&form);
        state.host->set_modal(window, true);
        struct Done {
            FormRuntime& state;
            ui::WindowId window;
            ~Done() {
                state.modal.pop_back();
                state.host->set_modal(window, false);
            }
        } done{state, window};
        while (object != nullptr && object->loaded && object->shown) {
            bool progressed = false;
            if (!step(in, progressed)) {
                return false;
            }
            if (runtime(in).ended) {
                in.end_requested_ = true;  // keep ending the program
                return false;
            }
            if (!progressed) {
                return unload(in, form, 0, in.offset_);
            }
        }
        return true;
    }

    [[nodiscard]] static bool run_loop(Interpreter& in) {
        auto& state = runtime(in);
        while (true) {
            bool progressed = false;
            if (!step(in, progressed)) {
                return false;
            }
            if (!progressed) {
                break;
            }
        }
        if (state.ended) {
            return true;  // End: the forms just disappear
        }
        // The user "closes" what is left.
        auto remaining = state.loaded;
        for (auto it = remaining.rbegin(); it != remaining.rend(); ++it) {
            if (const auto form = it->lock()) {
                if (!unload(in, *form, 0, in.offset_)) {
                    if (in.end_requested_) {
                        // `End` in an Unload handler: the program just ends.
                        in.error_ = wfc::Evaluation{};
                        state.ended = true;
                        return true;
                    }
                    return false;
                }
            }
        }
        return true;
    }
};

namespace {

bool coerce_property(Interpreter& in, Value& value, const std::string& type,
                     NativeFailure& failure, const bool comctl_enums) {
    static_cast<void>(in);
    const auto mismatch = [&] {
        failure = NativeFailure{13, "Type mismatch"};
        return false;
    };
    if (type == "String") {
        if (is_object_reference(value) ||
            std::holds_alternative<ArrayValue>(value)) {
            return mismatch();
        }
        if (!std::holds_alternative<std::string>(value)) {
            value = Value{FormSupport::text_of(value)};
        }
        return true;
    }
    if (type == "Boolean") {
        if (const auto* flag = std::get_if<bool>(&value)) {
            static_cast<void>(flag);
            return true;
        }
        if (is_number(value)) {
            value = Value{as_double(value) != 0.0};
            return true;
        }
        return mismatch();
    }
    if (type == "Date") {
        if (std::holds_alternative<DateValue>(value)) {
            return true;
        }
        if (const auto* text = std::get_if<std::string>(&value)) {
            const auto date = parse_local_date_text(*text);
            if (!date.has_value()) {
                return mismatch();
            }
            value = Value{DateValue{*date}};
            return true;
        }
        if (!is_number(value)) {
            return mismatch();
        }
        value = Value{DateValue{as_double(value)}};
        return true;
    }
    if (type == "Integer" || type == "Long" || type == "Single" ||
        type == "Double") {
        if (std::holds_alternative<bool>(value)) {
            value = Value{std::get<bool>(value) ? -1.0 : 0.0};
        } else if (const auto* text = std::get_if<std::string>(&value)) {
            const auto parsed = parse_numeric_string(*text);
            if (parsed.status != NumericStringStatus::valid) {
                return mismatch();
            }
            value = Value{parsed.value};
        } else if (!is_number(value)) {
            return mismatch();
        }
        const double number = as_double(value);
        if (type == "Integer") {
            const double rounded = std::nearbyint(number);
            if (rounded < -32768.0 || rounded > 32767.0) {
                failure = NativeFailure{6, "Overflow"};
                return false;
            }
            value = Value{static_cast<Int16>(rounded)};
        } else if (type == "Long") {
            const double rounded = std::nearbyint(number);
            if (rounded < -2147483648.0 || rounded > 2147483647.0) {
                failure = NativeFailure{6, "Overflow"};
                return false;
            }
            value = Value{static_cast<Integer>(rounded)};
        } else if (type == "Single") {
            value = Value{static_cast<float>(number)};
        } else {
            value = Value{number};
        }
        return true;
    }
    if (const auto range =
            comctl_enums ? comctl_enum_range(type) : std::nullopt) {
        // The enumerations of MSCOMCTL.OCX are Long, and a value outside the
        // enumeration is refused (measured with evidence/reference/
        // control-probe).
        if (std::holds_alternative<bool>(value)) {
            value = Value{std::get<bool>(value) ? -1.0 : 0.0};
        } else if (const auto* text = std::get_if<std::string>(&value)) {
            const auto parsed = parse_numeric_string(*text);
            if (parsed.status != NumericStringStatus::valid) {
                return mismatch();
            }
            value = Value{parsed.value};
        } else if (!is_number(value)) {
            return mismatch();
        }
        const double rounded = std::nearbyint(as_double(value));
        if (rounded < -2147483648.0 || rounded > 2147483647.0) {
            failure = NativeFailure{6, "Overflow"};
            return false;
        }
        const auto number = static_cast<Integer>(rounded);
        const bool custom = type == "MousePointerConstants" && number == 99;
        if (!custom && (number < range->first || number > range->second)) {
            failure = NativeFailure{380, "Invalid property value"};
            return false;
        }
        value = Value{number};
        return true;
    }
    return true;  // Variant, Picture, Font, Object, ...: stored as given
}

}  // namespace

namespace {

// `Control.Font`: a view of the control's font properties.
class FontObject final : public NativeObject {
public:
    explicit FontObject(std::shared_ptr<InstanceData> owner_instance)
        : owner(std::move(owner_instance)) {}
    [[nodiscard]] std::string type_name() const override { return "Font"; }
    [[nodiscard]] bool has_member(const std::string& member) const override {
        return key_for(member) != nullptr || member == "_default" ||
               member == "hfont" || member == "clone" || member == "isequal" ||
               member == "setratio" || member == "addrefhfont" ||
               member == "releasehfont";
    }
    [[nodiscard]] bool get(Interpreter& in, const std::string& member_name,
                           std::vector<CallArgument>& arguments, Value& result,
                           NativeFailure& failure) override {
        const std::string member =
            member_name == "_default" ? "name" : member_name;
        const char* key = key_for(member);
        ControlObject* object = control_of(*owner);
        if (object == nullptr) {
            return false;
        }
        if (member == "hfont") {
            // A stable nonzero handle for the font's current attributes.
            std::size_t hash = 17;
            for (const char* part :
                 {"fontname", "fontsize", "fontbold", "fontitalic",
                  "fontunderline", "fontstrikethru", "fontweight",
                  "fontcharset"}) {
                const auto found = object->values.find(part);
                hash = hash * 31U +
                       (found == object->values.end()
                            ? 0U
                            : std::hash<std::string>{}(
                                  FormSupport::render_value(found->second)));
            }
            result = Value{static_cast<Integer>(0x100 + (hash % 0x7000))};
            return true;
        }
        if (member == "clone") {
            // IFont.Clone ppfont fills its argument; Font.Clone returns it.
            result = clone();
            if (arguments.size() == 1U &&
                arguments[0].byref_target != nullptr) {
                *arguments[0].byref_target = result;
                result = Value{Empty{}};
            }
            return true;
        }
        if (member == "setratio" || member == "addrefhfont" ||
            member == "releasehfont") {
            // The font's size does not depend on a mapping ratio here, and
            // its handle is not shared with the program (VB6 itself crashes
            // on AddRefHfont).
            result = Value{Empty{}};
            return true;
        }
        if (member == "isequal") {
            const FontObject* other = nullptr;
            if (arguments.size() == 1U &&
                std::holds_alternative<ObjectInstance>(arguments[0].value)) {
                other = dynamic_cast<const FontObject*>(
                    std::get<ObjectInstance>(arguments[0].value)
                        .data->native.get());
            }
            if (other == nullptr) {
                failure = NativeFailure{13, "Type mismatch"};
                return true;
            }
            bool same = true;
            for (const char* part :
                 {"fontname", "fontsize", "fontbold", "fontitalic",
                  "fontunderline", "fontstrikethru", "fontweight",
                  "fontcharset"}) {
                Value mine;
                Value its;
                std::vector<CallArgument> none;
                NativeFailure ignored;
                const std::string name = std::string(part).substr(4);
                static_cast<void>(get(in, name, none, mine, ignored));
                static_cast<void>(const_cast<FontObject*>(other)->get(
                    in, name, none, its, ignored));
                same = same && mine == its;
            }
            result = Value{same};
            return true;
        }
        if (key == nullptr) {
            return false;
        }
        if (member == "weight") {
            const auto found = object->values.find("fontweight");
            result =
                found != object->values.end()
                    ? found->second
                    : Value{static_cast<Int16>(
                          FormSupport::flag_of(*object, "fontbold") ? 700
                                                                    : 400)};
            return true;
        }
        const auto found = object->values.find(key);
        if (found != object->values.end()) {
            result = found->second;
        } else if (const auto fallback =
                       property_default(object->class_key, key)) {
            result = *fallback;
        } else {
            result = member == "name"      ? Value{std::string{}}
                     : member == "size"    ? Value{0.0F}
                     : member == "charset" ? Value{Int16{0}}
                                           : Value{false};
        }
        return true;
    }
    [[nodiscard]] bool put(Interpreter& in, const std::string& member,
                           std::vector<CallArgument>&, const Value& value,
                           NativeFailure& failure) override {
        const char* key = key_for(member);
        ControlObject* object = control_of(*owner);
        if (key == nullptr || object == nullptr) {
            return false;
        }
        Value converted = value;
        const std::string type = member == "name"   ? "String"
                                 : member == "size" ? "Single"
                                 : member == "weight" || member == "charset"
                                     ? "Integer"
                                     : "Boolean";
        if (!coerce_property(in, converted, type, failure)) {
            return true;
        }
        if (member == "weight") {
            object->values["fontweight"] = converted;
            converted = Value{as_double(converted) >= 700.0};
        } else if (member == "bold") {
            object->values["fontweight"] = Value{
                static_cast<Int16>(std::holds_alternative<bool>(converted) &&
                                           std::get<bool>(converted)
                                       ? 700
                                       : 400)};
        }
        const Value before =
            object->values.contains(key) ? object->values[key] : Value{Empty{}};
        object->values[key] = std::move(converted);
        if (!standalone && !(before == object->values[key]) &&
            !FormSupport::property_changed(in, *object, key, before, failure)) {
            return true;  // the window refused the new font
        }
        if (standalone && !(before == object->values[key])) {
            // FontEvents.FontChanged(PropertyName)
            const auto self_instance = self.lock();
            if (self_instance != nullptr &&
                !self_instance->event_sinks.empty()) {
                std::string label = member;
                label[0] = static_cast<char>(
                    std::toupper(static_cast<unsigned char>(label[0])));
                std::vector<Value> argument{Value{label}};
                std::vector<CallArgument> call{
                    CallArgument{argument[0], &argument[0], false, {}}};
                if (!FormSupport::notify_sinks(in, *self_instance,
                                               "fontchanged", call)) {
                    failure = NativeFailure{kErrorAlreadyReported, {}};
                }
            }
        }
        return true;
    }
    // A copy that is its own object (`Clone`).
    [[nodiscard]] Value clone() const {
        Value copy = make_standalone_font();
        const ControlObject* from = control_of(*owner);
        auto* view = dynamic_cast<FontObject*>(
            std::get<ObjectInstance>(copy).data->native.get());
        ControlObject* to = control_of(*view->owner);
        if (from != nullptr && to != nullptr) {
            for (const char* part :
                 {"fontname", "fontsize", "fontbold", "fontitalic",
                  "fontunderline", "fontstrikethru", "fontweight",
                  "fontcharset"}) {
                const auto found = from->values.find(part);
                if (found != from->values.end()) {
                    to->values[part] = found->second;
                }
            }
        }
        return copy;
    }
    std::shared_ptr<InstanceData> owner;
    std::weak_ptr<InstanceData> self;
    bool standalone{false};

private:
    [[nodiscard]] static const char* key_for(const std::string& member) {
        if (member == "name") {
            return "fontname";
        }
        if (member == "size") {
            return "fontsize";
        }
        if (member == "bold" || member == "weight") {
            return "fontbold";
        }
        if (member == "italic") {
            return "fontitalic";
        }
        if (member == "underline") {
            return "fontunderline";
        }
        if (member == "strikethrough") {
            return "fontstrikethru";
        }
        if (member == "charset") {
            return "fontcharset";
        }
        return nullptr;
    }
};

}  // namespace

Value make_standalone_font() {
    // A font that belongs to no control: its attributes live in a hidden
    // label so FontObject works unchanged.
    auto holder = std::make_shared<InstanceData>();
    holder->class_name = "wfcnative";
    auto hidden = std::make_shared<ControlObject>(
        ui::find_control_class("Label"), "font", -1L, false);
    hidden->self = holder;
    holder->native = hidden;
    auto view = std::make_shared<FontObject>(holder);
    view->standalone = true;
    auto data = std::make_shared<InstanceData>();
    data->class_name = "wfcnative";
    data->native = view;
    view->self = data;
    return Value{ObjectInstance{std::move(data)}};
}

void unwrap_user_control(Value& value, const std::string& class_name) {
    const ControlObject* host =
        class_name.empty() ? nullptr : control_of(value);
    if (host == nullptr || host->usercontrol_class != class_name) {
        return;
    }
    if (const auto uc = FormSupport::hosted_instance(*host)) {
        value = Value{ObjectInstance{uc}};
    }
}

// What the host calls while an OLE drag runs (REQ-0114).
class OleSite final : public ui::OleDragSite {
public:
    explicit OleSite(Interpreter& interpreter) : in_(interpreter) {}

    [[nodiscard]] long drag_over(const ui::WindowId window, ui::OleReader& data,
                                 const long allowed, const long button,
                                 const long shift, const double x,
                                 const double y, const int state) override {
        Target target;
        if (!find(window, target)) {
            return 0;
        }
        if (target.mode == 2) {
            return state == 1 ? 0
                              : automatic_effect(target, data, allowed, shift);
        }
        return raise(target, data, "oledragover", allowed, button, shift, x, y,
                     state);
    }

    [[nodiscard]] long drag_drop(const ui::WindowId window, ui::OleReader& data,
                                 const long allowed, const long button,
                                 const long shift, const double x,
                                 const double y) override {
        Target target;
        if (!find(window, target)) {
            return 0;
        }
        if (target.mode != 2) {
            return raise(target, data, "oledragdrop", allowed, button, shift, x,
                         y, -1);
        }
        const long effect = automatic_effect(target, data, allowed, shift);
        if (effect == 0) {
            return 0;
        }
        auto& runtime = FormSupport::runtime(in_);
        if (target.control->class_key == "textbox") {
            std::string text = data.get(1).value_or(std::string{});
            text.resize(std::min(text.size(), text.find('\0')));
            return FormSupport::ole_drop_text(
                in_, *target.control, ansi_bytes_to_text(text), effect,
                runtime.host->text_position(window, x, y));
        }
        const auto bytes = data.get(data.has(2) ? 2 : 8);
        if (!bytes.has_value() ||
            !FormSupport::ole_assign(in_, *target.control, "picture",
                                     FormSupport::ole_picture(*bytes))) {
            return 0;
        }
        return effect;
    }

    [[nodiscard]] std::string late_data(const long format) override {
        auto& state = FormSupport::runtime(in_);
        const auto form = state.ole_from.form.lock();
        if (form == nullptr || state.ole_failed) {
            return {};
        }
        std::vector<Value> arguments{state.ole_source,
                                     Value{static_cast<Int16>(format)}};
        if (!FormSupport::raise(in_, *form, state.ole_from.control,
                                state.ole_from.index, "olesetdata", arguments,
                                FormSupport::offset_of(in_))) {
            state.ole_failed = true;
            return {};
        }
        for (const auto& item : FormSupport::ole_items(state.ole_source)) {
            if ((item.format & 0xFFFF) == (format & 0xFFFF)) {
                return item.data;
            }
        }
        return {};
    }

    [[nodiscard]] bool give_feedback(const long effect) override {
        auto& state = FormSupport::runtime(in_);
        const auto form = state.ole_from.form.lock();
        if (form == nullptr || state.ole_failed) {
            return true;
        }
        std::vector<Value> arguments{Value{static_cast<Integer>(effect)},
                                     Value{true}};
        if (!FormSupport::raise(in_, *form, state.ole_from.control,
                                state.ole_from.index, "olegivefeedback",
                                arguments, FormSupport::offset_of(in_))) {
            state.ole_failed = true;
            return true;
        }
        const auto* own = std::get_if<bool>(&arguments[1]);
        return own == nullptr || *own;
    }

    [[nodiscard]] bool failed() const override {
        return FormSupport::runtime(in_).ole_failed;
    }

private:
    struct Target {
        std::shared_ptr<InstanceData> form;
        ControlObject* control{nullptr};
        long mode{0};
    };

    // The control under the pointer, when it takes drops now.
    [[nodiscard]] bool find(const ui::WindowId window, Target& target) const {
        auto& state = FormSupport::runtime(in_);
        const auto binding = state.bindings.find(window);
        if (binding == state.bindings.end() || state.ole_failed ||
            state.ended) {
            return false;
        }
        target.form = binding->second.form.lock();
        if (target.form == nullptr ||
            (!state.modal.empty() && state.modal.back() != target.form.get())) {
            return false;
        }
        target.control = FormSupport::control_named(
            *target.form, binding->second.control, binding->second.index);
        if (target.control == nullptr) {
            return false;
        }
        const auto enabled = target.control->values.find("enabled");
        if (enabled != target.control->values.end() &&
            std::holds_alternative<bool>(enabled->second) &&
            !std::get<bool>(enabled->second)) {
            return false;
        }
        target.mode = static_cast<long>(
            FormSupport::number_of(*target.control, "oledropmode"));
        return target.mode != 0;
    }

    // The effect of OLEDropMode = Automatic: a move, or a copy with Ctrl.
    [[nodiscard]] static long automatic_effect(const Target& target,
                                               ui::OleReader& data,
                                               const long allowed,
                                               const long shift) {
        const ControlObject& control = *target.control;
        const bool takes =
            control.class_key == "textbox"
                ? data.has(1) && !FormSupport::flag_of(control, "locked")
                : data.has(2) || data.has(8);
        if (!takes) {
            return 0;
        }
        if ((allowed & 1) != 0 && ((shift & 2) != 0 || (allowed & 2) == 0)) {
            return 1;
        }
        return allowed & 2;
    }

    // Raises OLEDragOver (with a `state`) or OLEDragDrop.
    [[nodiscard]] long raise(const Target& target, ui::OleReader& data,
                             const char* event, const long allowed,
                             const long button, const long shift,
                             const double x, const double y, const int state) {
        auto& runtime = FormSupport::runtime(in_);
        if (state == 0 || std::holds_alternative<Nothing>(runtime.ole_target)) {
            auto made = FormSupport::make_data_object(in_, true);
            if (!made.has_value()) {
                runtime.ole_failed = true;
                return 0;
            }
            runtime.ole_target = std::move(*made);
        }
        struct Reading {
            FormRuntime& state;
            ui::OleReader* previous;
            Reading(FormRuntime& forms, ui::OleReader& reader)
                : state(forms),
                  previous(std::exchange(forms.ole_reader, &reader)) {}
            ~Reading() { state.ole_reader = previous; }
        } reading{runtime, data};
        ControlObject& control = *target.control;
        const ControlObject* scale = FormSupport::is_surface(control)
                                         ? &control
                                         : control_of(*target.form);
        const bool scaled = scale != nullptr && state != 1;
        std::vector<Value> arguments{runtime.ole_target,
                                     Value{static_cast<Integer>(allowed)},
                                     Value{static_cast<Int16>(button)},
                                     Value{static_cast<Int16>(shift)}};
        arguments.push_back(Value{static_cast<float>(
            scaled ? FormSupport::from_twips_x(*scale, x) : x)});
        arguments.push_back(Value{static_cast<float>(
            scaled ? FormSupport::from_twips_y(*scale, y) : y)});
        if (state >= 0) {
            arguments.push_back(Value{static_cast<Int16>(state)});
        }
        const bool ok = FormSupport::raise(
            in_, *target.form, control.is_form ? std::string{} : control.name,
            control.index, event, arguments, FormSupport::offset_of(in_));
        if (state == 1 || state == -1) {
            runtime.ole_target = Value{Nothing{}};
        }
        if (!ok) {
            runtime.ole_failed = true;
            return 0;
        }
        return whole_value(arguments[1]).value_or(0);
    }

    Interpreter& in_;
};

std::unique_ptr<ui::OleDragSite> FormSupport::make_ole_site(Interpreter& in) {
    return std::make_unique<OleSite>(in);
}

Value ole_data(Interpreter& in, const bool get, const long format) {
    ui::OleReader* reader = FormSupport::runtime(in).ole_reader;
    if (!get) {
        return Value{reader != nullptr && reader->has(format)};
    }
    std::string bytes;
    if (reader != nullptr) {
        bytes = reader->get(format).value_or(std::string{});
    }
    if (format == 2 || format == 8) {
        return FormSupport::ole_picture(bytes);
    }
    if (format == 15) {
        return Value{bytes};
    }
    const long wanted = format & 0xFFFF;
    if (wanted == 1 || wanted == 7 || wanted == 0xBF01) {
        bytes.resize(std::min(bytes.size(), bytes.find('\0')));
        return Value{ansi_bytes_to_text(bytes)};
    }
    if (wanted == 13) {
        std::u16string units;
        for (std::size_t i = 0; i + 1U < bytes.size(); i += 2U) {
            const auto unit = static_cast<char16_t>(
                static_cast<unsigned char>(bytes[i]) |
                (static_cast<unsigned char>(bytes[i + 1U]) << 8U));
            if (unit == 0) {
                break;
            }
            units.push_back(unit);
        }
        return Value{from_utf16_units(units)};
    }
    ArrayValue data{};
    data.is_dynamic = true;
    data.is_allocated = true;
    data.element_type_index = Value{Byte{}}.index();
    for (const char byte : bytes) {
        data.elements.push_back(Value{static_cast<Byte>(byte)});
    }
    return Value{std::move(data)};
}

bool raise_hosted_ocx_event(Interpreter& in, InstanceData& ocx,
                            const std::string& event,
                            const std::vector<std::string>& names,
                            const std::vector<CallArgument>& arguments,
                            const std::size_t offset) {
    const auto site = ocx.event_site.lock();
    const ControlObject* host = site != nullptr ? control_of(*site) : nullptr;
    return host == nullptr || FormSupport::raise_from_host(
                                  in, *host, event, names, arguments, offset);
}

bool raise_user_control_event(Interpreter& in, InstanceData& uc,
                              const std::string& event,
                              const std::vector<CallArgument>& arguments,
                              const std::size_t offset) {
    return FormSupport::raise_from_user_control(in, uc, event, arguments,
                                                offset);
}

void FormSupport::fill_ambient(const ControlObject& control) {
    const auto* held = std::get_if<ObjectInstance>(&control.ambient);
    const ControlObject* host = control_of(control.extender);
    const auto form = host != nullptr ? host->form.lock() : nullptr;
    const ControlObject* owner = form != nullptr ? control_of(*form) : nullptr;
    if (held == nullptr || held->data == nullptr || owner == nullptr) {
        return;
    }
    auto& fields = held->data->fields.variables;
    const auto color = [&](const char* key, const Integer fallback) {
        const auto found = owner->values.find(key);
        return found != owner->values.end() && is_number(found->second)
                   ? Value{static_cast<Integer>(as_double(found->second))}
                   : Value{fallback};
    };
    fields["mbackcolor"] = color("backcolor", -2147483633);
    fields["mforecolor"] = color("forecolor", -2147483630);
    fields["musermode"] = Value{host->user_mode};
    fields["mdisplayasdefault"] = Value{host->default_shown};
    fields["mdisplayname"] =
        Value{host->index < 0 ? host->display_name
                              : host->display_name + "(" +
                                    std::to_string(host->index) + ")"};
    const FontObject view(form);
    fields["mfont"] = view.clone();
    // The units of the direct container; a Frame has none of its own.
    const ControlObject* holder =
        host->container.empty()
            ? owner
            : control_named(*form, host->container, host->container_index);
    static const std::array<const char*, 8> units = {
        "User",      "Twip", "Point",      "Pixel",
        "Character", "Inch", "Millimeter", "Centimeter"};
    std::size_t mode = 1U;
    if (holder != nullptr) {
        const auto found = holder->values.find("scalemode");
        if (found != holder->values.end()) {
            mode = static_cast<std::size_t>(as_double(found->second));
        }
    }
    fields["mscaleunits"] =
        Value{std::string{units[std::min(mode, units.size() - 1U)]}};
}

bool ControlObject::get(Interpreter& in, const std::string& member,
                        std::vector<CallArgument>& arguments, Value& result,
                        NativeFailure& failure) {
    if (!FormSupport::touch(in, *this, failure)) {
        return true;
    }
    if (printer != nullptr &&
        FormSupport::printer_get(in, *this, member, arguments, result,
                                 failure)) {
        return true;
    }
    if (is_form && current_program().hooks != nullptr) {
        if (const auto owner = self.lock();
            owner != nullptr && current_program().hooks->has(*owner, member)) {
            return current_program().hooks->get(*owner, member, arguments,
                                                result, failure);
        }
    }
    if (member == "linkexecute" || member == "linkpoke" ||
        member == "linkrequest" || member == "linksend" ||
        member == "linkopen") {
        // DDE is deferred beyond 1.0 (legacy-feature-dispositions.md).
        failure = NativeFailure{
            282, "No foreign application responded to a DDE initiate"};
        return true;
    }
    if (class_key == "usercontrol" &&
        (member == "extender" || member == "ambient" || member == "parent") &&
        std::holds_alternative<Nothing>(extender)) {
        // Before the control is on its container (Initialize) and after.
        failure = NativeFailure{398, "Client Site not available"};
        return true;
    }
    if (is_activex() && FormSupport::activex_forwards(*this, member)) {
        return FormSupport::activex_get(in, *this, member, arguments, result,
                                        failure);
    }
    if (is_activex() && member == "object") {
        result = inner;
        return true;
    }
    if (comctl != nullptr && member == "object") {
        // The control without its container: the same object here.
        if (auto own = self.lock()) {
            result = Value{ObjectInstance{std::move(own)}};
            return true;
        }
    }
    if (comctl != nullptr &&
        ComctlSupport::get(in, *this, member, arguments, result, failure)) {
        return true;
    }
    if (class_key == "ole" &&
        FormSupport::ole_member(in, *this, member, arguments, result,
                                failure)) {
        return true;
    }
    if (member == "name") {
        result = Value{display_name};
        return true;
    }
    if (member == "selstart" || member == "sellength" || member == "seltext") {
        FormSupport::pull_edit_selection(in, *this);
        if (member == "seltext" && FormSupport::has_edit(*this)) {
            const std::string content = FormSupport::text_value(*this, "text");
            const auto start =
                std::min(static_cast<std::size_t>(std::max(
                             0.0, FormSupport::number_of(*this, "selstart"))),
                         content.size());
            result = Value{content.substr(
                start, static_cast<std::size_t>(std::max(
                           0.0, FormSupport::number_of(*this, "sellength"))))};
            return true;
        }
    }
    if (FormSupport::is_geometry_member(*this, member)) {
        double sx = 1.0;
        double sy = 1.0;
        double ox = 0.0;
        double oy = 0.0;
        if (FormSupport::geometry_scale(*this, sx, sy, ox, oy)) {
            const double twips = FormSupport::number_of(*this, member);
            const bool horizontal = member == "left" || member == "x1" ||
                                    member == "x2" || member == "width";
            const bool is_size = member == "width" || member == "height";
            const double origin = is_size ? 0.0 : (horizontal ? ox : oy);
            result = Value{
                static_cast<float>(origin + twips * (horizontal ? sx : sy))};
            return true;
        }
    }
    if (member == "image" && FormSupport::is_surface(*this) &&
        window != ui::kNoWindow) {
        // What is drawn on the surface, as a picture.
        const std::string bytes =
            FormSupport::runtime(in).host->surface_image(window);
        PictureInfo info;
        if (!bytes.empty() && read_picture_header(bytes, info)) {
            result = make_picture_value(bytes, info);
        } else {
            result = make_empty_picture_value();
        }
        return true;
    }
    if (member == "hdc" && FormSupport::is_surface(*this) &&
        window != ui::kNoWindow) {
        // The surface's device context, for GDI calls through `Declare`.
        result = Value{static_cast<Integer>(
            FormSupport::runtime(in).host->surface_dc(window))};
        return true;
    }
    if (member == "index") {
        if (index < 0) {
            failure = NativeFailure{343, "Object not an array"};
            return true;
        }
        result = Value{static_cast<Int16>(index)};
        return true;
    }
    if (member == "_default") {
        const auto property = default_property_of(class_key);
        if (property.empty()) {
            return false;
        }
        return get(in, property, arguments, result, failure);
    }
    if (member == "font") {
        if (const auto owner = self.lock()) {
            auto data = std::make_shared<InstanceData>();
            data->class_name = "wfcnative";
            data->native = std::make_shared<FontObject>(owner);
            result = Value{ObjectInstance{std::move(data)}};
            return true;
        }
    }
    if (class_key == "usercontrol" && member == "propertychanged") {
        // The container of another program is told.
        auto& state = FormSupport::runtime(in);
        if (const auto owner = form.lock();
            owner != nullptr && state.sites.contains(owner.get())) {
            state.control_events->property_changed(
                *owner, arguments.empty() || arguments[0].omitted
                            ? std::string{}
                            : FormSupport::render_value(arguments[0].value));
        }
    }
    if (FormSupport::form_member(in, *this, member, result)) {
        // `Controls("name")`: the arguments index the returned collection.
        if (!arguments.empty()) {
            if (const auto* holder = std::get_if<ObjectInstance>(&result);
                holder != nullptr && holder->data->native != nullptr) {
                Value indexed;
                const auto keep = holder->data;
                if (keep->native->get(in, "_default", arguments, indexed,
                                      failure)) {
                    result = indexed;
                }
            }
        }
        return true;
    }
    if (shown && FormSupport::has_frame(*this) &&
        (member == "left" || member == "top")) {
        FormSupport::adopt_position(in, *this);  // the user may have moved it
    }
    if (FormSupport::is_surface(*this) &&
        FormSupport::surface_get(*this, member, result)) {
        return true;
    }
    if (is_list() &&
        FormSupport::list_get(in, *this, member, arguments, result, failure)) {
        return true;
    }
    if (const auto* getter = ui::find_member(*cls, member, 'g')) {
        if (member == "hwnd") {
            result = Value{static_cast<Integer>(
                FormSupport::runtime(in).host->native_handle(window))};
            return true;
        }
        const auto found = values.find(member);
        if (found != values.end()) {
            result = found->second;
        } else if (const auto fallback = property_default(class_key, member)) {
            result = *fallback;
        } else if (getter->type == std::string("Picture")) {
            result = make_empty_picture_value();
        } else {
            result = default_for_type(getter->type);
        }
        if (FormSupport::is_picture_property(member) &&
            std::holds_alternative<Nothing>(result)) {
            result = make_empty_picture_value();
        }
        if (member == "visible" && !is_form &&
            ui::find_control_class(cls->name) != nullptr &&
            class_key != "label" && class_key != "shape" &&
            class_key != "line" && class_key != "image") {
            // A control with a window reads as visible only while its form
            // is shown (VB6 asks the window; a Label, Shape, Line or Image
            // has none; evidence/reference/control-probe-5).
            const auto owner = form.lock();
            const auto* holder =
                owner != nullptr
                    ? dynamic_cast<const ControlObject*>(owner->native.get())
                    : nullptr;
            if (holder != nullptr && holder->is_form && !holder->shown) {
                result = Value{false};
            }
        }
        if (comctl_enum_range(getter->type).has_value() &&
            (comctl != nullptr ||
             (ui::find_comctl_class(cls->name) != nullptr &&
              ui::find_control_class(cls->name) == nullptr))) {
            // An enumeration of MSCOMCTL.OCX reads as a Long.
            result = is_number(result) ? Value{static_cast<Integer>(
                                             std::nearbyint(as_double(result)))}
                                       : Value{Integer{0}};
        }
        return true;
    }
    if (const auto* method = ui::find_member(*cls, member, 'm')) {
        if (comctl == nullptr &&
            !FormSupport::order_named(*method, arguments)) {
            failure = NativeFailure{448, "Named argument not found"};
            return true;
        }
        return FormSupport::call_method(in, *this, member, arguments, result,
                                        failure);
    }
    return false;
}

// The position and size of a form or an intrinsic control, and its place in
// the tab order, as VB6 keeps them (evidence/reference/control-probe-5):
// in twips a position is a whole number, a size is at least one pixel and
// never negative (380), and a TabIndex past the last control is the last
// place, the others moving up or down to make room. True when the value was
// handled (stored or refused).
bool ControlObject::put_intrinsic_geometry(const std::string& wanted,
                                           Value& converted,
                                           NativeFailure& failure) {
    const bool size = wanted == "width" || wanted == "height";
    const bool position = wanted == "left" || wanted == "top" ||
                          wanted == "x1" || wanted == "x2" || wanted == "y1" ||
                          wanted == "y2" || wanted == "currentx" ||
                          wanted == "currenty";
    if (wanted == "tabindex" && !is_form) {
        const auto owner = form.lock();
        if (owner == nullptr) {
            return false;
        }
        std::vector<ControlObject*> sequence;
        FormSupport::for_each_control(*owner, [&](ControlObject& other) {
            if (&other != this &&
                ui::find_member(*other.cls, "tabindex", 'l') != nullptr) {
                sequence.push_back(&other);
            }
        });
        const auto place = [](const ControlObject* object) {
            const auto found = object->values.find("tabindex");
            return found != object->values.end()
                       ? as_double(found->second)
                       : static_cast<double>(object->order);
        };
        std::stable_sort(sequence.begin(), sequence.end(),
                         [&](const ControlObject* a, const ControlObject* b) {
                             return place(a) < place(b);
                         });
        const auto wanted_place = static_cast<std::size_t>(
            std::max(0.0, std::nearbyint(as_double(converted))));
        sequence.insert(sequence.begin() + static_cast<std::ptrdiff_t>(std::min(
                                               wanted_place, sequence.size())),
                        this);
        for (std::size_t i = 0; i < sequence.size(); ++i) {
            sequence[i]->values["tabindex"] = Value{static_cast<Int16>(i)};
        }
        return true;
    }
    if (!size && !position) {
        return false;
    }
    // The scale the value is in: the form's own size and position are in
    // twips; a control's are in the scale of its container.
    bool twips = true;
    if (!is_form || wanted == "currentx" || wanted == "currenty") {
        const ControlObject* holder = this;
        if (!is_form && wanted != "currentx" && wanted != "currenty") {
            holder = nullptr;
            if (const auto owner = form.lock()) {
                holder = container.empty() ? dynamic_cast<const ControlObject*>(
                                                 owner->native.get())
                                           : FormSupport::control_named(
                                                 *owner, container, -1);
            }
        }
        if (holder != nullptr) {
            const auto mode = holder->values.find("scalemode");
            twips =
                mode == holder->values.end() || as_double(mode->second) == 1.0;
        }
    }
    double number = as_double(converted);
    if (size && number < 0.0) {
        failure = NativeFailure{380, "Invalid property value"};
        return true;
    }
    if (size && class_key == "usercontrol") {
        return false;  // whole pixels, also none (size_user_control)
    }
    if (!twips) {
        return false;
    }
    number = std::nearbyint(number);
    if (size && number < 15.0) {
        number = 15.0;  // one pixel
    }
    converted = Value{static_cast<float>(number)};
    return false;
}

// The text properties of a form or an intrinsic control as VB6 checks them
// (evidence/reference/control-probe-5): a font size above 0 and a font name,
// one password character, a control's LinkTopic as application|topic, and a
// selection inside the text, SelText replacing it. True when the value was
// handled (stored or refused).
bool ControlObject::put_intrinsic_text(const std::string& wanted,
                                       Value& converted,
                                       NativeFailure& failure) {
    const auto refuse = [&failure] {
        failure = NativeFailure{380, "Invalid property value"};
        return true;
    };
    if (wanted == "fontsize" && is_number(converted) &&
        as_double(converted) <= 0.0) {
        return refuse();
    }
    const auto* text = std::get_if<std::string>(&converted);
    if (wanted == "fontname" && text != nullptr && text->empty()) {
        return refuse();
    }
    if (wanted == "passwordchar" && text != nullptr && text->size() > 1U) {
        return refuse();
    }
    if (wanted == "linktopic" && !is_form && text != nullptr &&
        !text->empty() && text->find('|') == std::string::npos) {
        return refuse();
    }
    if ((class_key != "textbox" && class_key != "combobox") ||
        (wanted != "selstart" && wanted != "sellength" &&
         wanted != "seltext")) {
        return false;
    }
    const auto held = values.find("text");
    std::string content =
        held != values.end() &&
                std::holds_alternative<std::string>(held->second)
            ? std::get<std::string>(held->second)
            : std::string{};
    const auto number = [this](const char* key) {
        const auto found = values.find(key);
        return found != values.end() && is_number(found->second)
                   ? static_cast<std::size_t>(
                         std::max(0.0, as_double(found->second)))
                   : std::size_t{0};
    };
    std::size_t start = std::min(number("selstart"), content.size());
    std::size_t length = std::min(number("sellength"), content.size() - start);
    if (wanted == "selstart") {
        start = std::min(static_cast<std::size_t>(as_double(converted)),
                         content.size());
        length = 0;
    } else if (wanted == "sellength") {
        length = std::min(static_cast<std::size_t>(as_double(converted)),
                          content.size() - start);
    } else {
        const std::string inserted = FormSupport::text_of(converted);
        content.replace(start, length, inserted);
        values["text"] = Value{content};
        start += inserted.size();
        length = 0;
    }
    values["selstart"] = Value{static_cast<Integer>(start)};
    values["sellength"] = Value{static_cast<Integer>(length)};
    return true;
}

bool ControlObject::put(Interpreter& in, const std::string& member,
                        std::vector<CallArgument>& arguments,
                        const Value& value, NativeFailure& failure) {
    if (!FormSupport::touch(in, *this, failure)) {
        return true;
    }
    if (printer != nullptr &&
        FormSupport::printer_put(*this, member, value, failure)) {
        return true;
    }
    if (is_form && current_program().hooks != nullptr) {
        if (const auto owner = self.lock();
            owner != nullptr && current_program().hooks->has(*owner, member)) {
            return current_program().hooks->put(*owner, member, arguments,
                                                value, failure);
        }
    }
    if (member == "container" && !is_form && class_key != "menu") {
        FormSupport::move_into(in, *this, value, failure);
        return true;
    }
    if (is_activex() && FormSupport::activex_forwards(*this, member)) {
        return FormSupport::activex_put(in, *this, member, arguments, value,
                                        failure);
    }
    if (class_key == "winsock" &&
        ocx_put(in, *this, member, arguments, value, failure)) {
        return true;  // the control checks the values by itself
    }
    if (comctl != nullptr &&
        ComctlSupport::put(in, *this, member, arguments, value, failure)) {
        comctl_push(in, *this);
        return true;
    }
    static_cast<void>(arguments);
    if (member == "name" || member == "index") {
        failure = NativeFailure{383, "Property is read-only"};
        return true;
    }
    if (member == "linkmode" && as_double(value) != 0.0) {
        // DDE is deferred beyond 1.0 (legacy-feature-dispositions.md).
        failure = NativeFailure{
            282, "No foreign application responded to a DDE initiate"};
        return true;
    }
    if (shown && FormSupport::has_frame(*this) &&
        FormSupport::number_of(*this, "windowstate") != 0.0 &&
        (member == "left" || member == "top" || member == "width" ||
         member == "height")) {
        failure = NativeFailure{
            384, "A form can't be moved or sized while minimized or maximized"};
        return true;
    }
    if (FormSupport::alignment_rules(*this, member)) {
        failure = NativeFailure{
            387, std::string{"'"} + (member == "width" ? "Width" : "Height") +
                     "' property can't be set on this control"};
        return true;
    }
    if (member == "align" && is_number(value) &&
        (as_double(value) < 0.0 || as_double(value) > 4.0)) {
        failure = NativeFailure{380, "Invalid property value"};
        return true;
    }
    if (member == "align" && !is_form && as_double(value) == 0.0) {
        // Everything on an MDI form is aligned: 0 changes nothing.
        const auto owner = form.lock();
        const ControlObject* holder =
            owner != nullptr ? control_of(*owner) : nullptr;
        if (holder != nullptr && holder->class_key == "mdiform") {
            return true;
        }
    }
    if (FormSupport::is_geometry_member(*this, member)) {
        // The program writes these in its container's scale; store twips.
        static thread_local bool converting = false;
        double sx = 1.0;
        double sy = 1.0;
        double ox = 0.0;
        double oy = 0.0;
        if (!converting && FormSupport::geometry_scale(*this, sx, sy, ox, oy)) {
            const double given = as_double(value);
            const bool horizontal = member == "left" || member == "x1" ||
                                    member == "x2" || member == "width";
            const bool is_size = member == "width" || member == "height";
            const double origin = is_size ? 0.0 : (horizontal ? ox : oy);
            double twips = (given - origin) / (horizontal ? sx : sy);
            twips = std::round(twips * 100.0) / 100.0;  // 5 px is 75 twips
            converting = true;
            const bool done = put(in, member, arguments,
                                  Value{static_cast<float>(twips)}, failure);
            converting = false;
            return done;
        }
    }
    if (member == "font") {
        // `Set a.Font = b.Font`: copy the font properties.
        const auto* source = std::get_if<ObjectInstance>(&value);
        const auto* view =
            source != nullptr && source->data != nullptr
                ? dynamic_cast<FontObject*>(source->data->native.get())
                : nullptr;
        const ControlObject* from =
            view != nullptr ? control_of(*view->owner) : nullptr;
        if (from == nullptr) {
            failure = NativeFailure{13, "Type mismatch"};
            return true;
        }
        for (const char* key :
             {"fontname", "fontsize", "fontbold", "fontitalic", "fontunderline",
              "fontstrikethru", "fontweight", "fontcharset"}) {
            const auto found = from->values.find(key);
            if (found != from->values.end()) {
                values[key] = found->second;
            } else {
                values.erase(key);  // the default of a font
            }
        }
        if (window != ui::kNoWindow && FormSupport::takes_host_font(*this)) {
            FormSupport::runtime(in).host->set_font(
                window, FormSupport::font_of(*this));
        }
        if (!FormSupport::notify_ambient_of(in, *this, "Font")) {
            failure = FormSupport::reported();
        }
        return true;
    }
    std::string wanted = member;
    if (member == "_default") {
        wanted = default_property_of(class_key);
    }
    if (wanted == "pattern" && class_key == "filelistbox" &&
        FormSupport::text_of(value).empty()) {
        // An empty pattern lists every file (control-probe-5).
        return put(in, member, arguments, Value{std::string{"*.*"}}, failure);
    }
    if (FormSupport::is_surface(*this)) {
        const double mode_before =
            values.contains("scalemode")
                ? FormSupport::number_of(*this, "scalemode")
                : 1.0;  // twips
        if (FormSupport::surface_put(*this, wanted, value, failure)) {
            if (failure.number == 0 &&
                (wanted != "scalemode" ||
                 FormSupport::number_of(*this, "scalemode") != mode_before) &&
                !FormSupport::notify_ambient_of(in, *this, "ScaleUnits")) {
                failure = FormSupport::reported();
            }
            return true;
        }
    }
    if (is_list() &&
        FormSupport::list_put(in, *this, wanted, arguments, value, failure)) {
        return true;
    }
    const auto* setter = ui::find_member(*cls, wanted, 'l');
    if (setter == nullptr) {
        setter = ui::find_member(*cls, wanted, 's');
    }
    if (setter == nullptr) {
        if (ui::find_member(*cls, wanted, 'g') != nullptr) {
            failure = NativeFailure{383, "Property is read-only"};
            return true;
        }
        return false;
    }
    Value converted = value;
    const std::string setter_type = setter->type;
    const bool object_type = setter_type == "Picture" ||
                             setter_type == "DataSource" ||
                             setter_type == "Font" || setter_type == "Object" ||
                             setter_type == "Control" ||
                             setter_type == "Form" || setter_type == "Variant";
    if (is_object_reference(converted) && !object_type &&
        !FormSupport::resolve(in, converted)) {
        failure = FormSupport::reported();
        return true;
    }
    if (setter_type == "Picture") {
        if (const ControlObject* source = control_of(converted);
            source != nullptr && picture_of(converted) == nullptr) {
            // `a.Picture = b` (no Set): b stands for its default property.
            const auto from = default_property_of(source->class_key);
            if (const auto held = source->values.find(from);
                !from.empty() && held != source->values.end()) {
                converted = held->second;
            } else if (!from.empty()) {
                converted = make_empty_picture_value();
            }
        }
        if (std::holds_alternative<Nothing>(converted)) {
            converted = make_empty_picture_value();
        } else if (picture_of(converted) == nullptr) {
            failure = NativeFailure{13, "Type mismatch"};
            return true;
        }
    } else {
        if (std::holds_alternative<Empty>(converted) && !object_type) {
            // An undeclared name (`vbgray`) reads as Empty: 0, or "".
            converted = setter_type == "String" ? Value{std::string{}}
                                                : Value{Integer{0}};
        }
        if (!coerce_property(
                in, converted, setter_type, failure,
                ui::find_comctl_class(cls->name) != nullptr &&
                    ui::find_control_class(cls->name) == nullptr)) {
            return true;
        }
    }
    if (ui::find_control_class(cls->name) != nullptr && is_number(converted)) {
        if (const auto range = intrinsic_range(class_key, wanted)) {
            const double number = as_double(converted);
            const bool custom = wanted == "mousepointer" && number == 99.0;
            if (!custom && (number < static_cast<double>(range->first) ||
                            number > static_cast<double>(range->second))) {
                failure = NativeFailure{380, "Invalid property value"};
                return true;
            }
        }
    }
    if (ui::find_control_class(cls->name) != nullptr && is_number(converted) &&
        put_intrinsic_geometry(wanted, converted, failure)) {
        return true;
    }
    if (ui::find_control_class(cls->name) != nullptr &&
        put_intrinsic_text(wanted, converted, failure)) {
        if (failure.number == 0 &&
            (wanted == "selstart" || wanted == "sellength" ||
             wanted == "seltext")) {
            static_cast<void>(FormSupport::push_edit_selection(
                in, *this, wanted == "seltext", failure));
        }
        return true;
    }
    if (is_scroll() && wanted == "value") {
        wfc::mscomctl2::ScrollBarModel model = FormSupport::scroll_model(*this);
        if (!model.set_value(static_cast<long>(as_double(converted))).valid) {
            failure = NativeFailure{380, "Invalid property value"};
            return true;
        }
    }
    if (is_user_control_host() && (wanted == "width" || wanted == "height")) {
        const double number = as_double(converted);
        if (number < 0.0) {
            failure = NativeFailure{380, "Invalid property value"};
            return true;
        }
        if (number < 30.0) {
            converted = Value{30.0F};  // the least VB6 gives it
        }
    }
    if (class_key == "usercontrol" &&
        (wanted == "width" || wanted == "height")) {
        const double number = as_double(converted);
        if (!FormSupport::size_user_control(
                in, *this,
                wanted == "width" ? number
                                  : FormSupport::number_of(*this, "width"),
                wanted == "height" ? number
                                   : FormSupport::number_of(*this, "height"))) {
            failure = FormSupport::reported();
        }
        return true;
    }
    Value previous = default_for_type(setter->type);
    if (const auto found = values.find(wanted); found != values.end()) {
        previous = found->second;
    } else if (const auto fallback = property_default(class_key, wanted)) {
        previous = *fallback;
    }
    values[wanted] = std::move(converted);
    static_cast<void>(
        FormSupport::property_changed(in, *this, wanted, previous, failure));
    return true;
}

// ---------------------------------------------------------------------------
// Interpreter members

bool Interpreter::native_owns(InstanceData& instance,
                              const std::string& member) {
    if (instance.native == nullptr) {
        return false;
    }
    if (instance.class_name == "wfcnative") {
        return true;
    }
    // Compiled code draws on a form with `form.Print`, `form.Line`, ...
    if (member == "print" || member == "line" || member == "circle" ||
        member == "pset" || member == "scale") {
        const ControlObject* surface = control_of(instance);
        if (surface != nullptr && FormSupport::is_surface(*surface)) {
            return true;
        }
    }
    const auto class_iterator = class_definitions_.find(instance.class_name);
    if (class_iterator != class_definitions_.end()) {
        const auto& definition = class_iterator->second;
        if (definition.methods.contains(member) ||
            definition.property_get.contains(member) ||
            definition.property_let.contains(member) ||
            definition.property_set.contains(member) ||
            definition.fields.contains(member)) {
            return false;
        }
    }
    return instance.native->has_member(member);
}

std::optional<Value> Interpreter::native_get_member(
    InstanceData& instance, const std::string& name,
    const std::size_t member_offset) {
    auto arguments = parse_call_argument_list();
    if (!arguments.has_value()) {
        return std::nullopt;
    }
    return native_get_member_with(instance, name, *arguments, member_offset);
}

std::optional<Value> Interpreter::native_get_member_with(
    InstanceData& instance, const std::string& name,
    std::vector<CallArgument>& arguments, const std::size_t member_offset) {
    if (!execute_) {
        return Value{Empty{}};
    }
    const auto keep = instance.shared_from_this();
    Value result{Empty{}};
    NativeFailure failure;
    const std::size_t saved_offset = offset_;
    offset_ = member_offset;
    const bool known =
        keep->native->get(*this, name, arguments, result, failure);
    offset_ = saved_offset;
    if (!known) {
        static_cast<void>(
            raise_runtime(438, "Object doesn't support this property or method",
                          member_offset));
        return std::nullopt;
    }
    if (failure.number == kErrorAlreadyReported) {
        return std::nullopt;
    }
    if (failure.number != 0) {
        static_cast<void>(raise_failure(failure, member_offset));
        return std::nullopt;
    }
    return result;
}

bool Interpreter::native_member_statement(const Value& base,
                                          const std::string& name,
                                          const std::size_t member_offset) {
    InstanceData& instance = *std::get<ObjectInstance>(base).data;
    if (name == "line" || name == "circle" || name == "pset" ||
        name == "scale") {
        const ControlObject* surface = control_of(instance);
        if (surface != nullptr && FormSupport::is_surface(*surface)) {
            return parse_surface_statement(instance, name, member_offset);
        }
    }
    if (name == "print") {
        const ControlObject* surface = control_of(instance);
        if (surface != nullptr && FormSupport::is_surface(*surface)) {
            print_surface_ = &instance;
            return parse_print_statement();
        }
    }
    skip_horizontal_whitespace();
    std::vector<CallArgument> arguments;
    bool parenthesized = false;
    if (!at_end() && current() == '(' && !paren_opens_argument(offset_, true)) {
        auto parsed = parse_call_argument_list();
        if (!parsed.has_value()) {
            return false;
        }
        arguments = std::move(*parsed);
        parenthesized = true;
        skip_horizontal_whitespace();
    }
    // `form.Control(i).Prop = x` / `form.Child.Prop = x`: read, then go on.
    if (!at_end() && current() == '.') {
        Value child{Nothing{}};
        if (execute_) {
            auto read = native_get_member_with(instance, name, arguments,
                                               member_offset);
            if (!read.has_value()) {
                return false;
            }
            child = std::move(*read);
        }
        const std::string temp_name =
            "wfcchain" + std::to_string(chain_counter_++);
        current_scope().variables.insert_or_assign(
            temp_name, std::holds_alternative<ObjectInstance>(child)
                           ? child
                           : Value{Nothing{}});
        const bool chained_ok =
            parse_assignment_or_array_element(temp_name, '\0');
        current_scope().variables.erase(temp_name);
        return chained_ok;
    }
    if (!at_end() && current() == '=') {
        advance();
        skip_horizontal_whitespace();
        auto value = parse_expression();
        if (!value.has_value()) {
            return false;
        }
        if (!execute_) {
            return true;
        }
        const auto keep = instance.shared_from_this();
        NativeFailure failure;
        const std::size_t saved_offset = offset_;
        offset_ = member_offset;
        const bool known =
            keep->native->put(*this, name, arguments, *value, failure);
        offset_ = saved_offset;
        if (!known) {
            static_cast<void>(raise_runtime(
                438, "Object doesn't support this property or method",
                member_offset));
            return false;
        }
        if (failure.number == kErrorAlreadyReported) {
            return false;
        }
        if (failure.number != 0) {
            static_cast<void>(raise_failure(failure, member_offset));
            return false;
        }
        return true;
    }
    // A method call statement.
    if (!parenthesized && !at_statement_end()) {
        bare_call_arguments_ = true;
        auto parsed = parse_call_argument_list();
        bare_call_arguments_ = false;
        if (!parsed.has_value()) {
            return false;
        }
        arguments = std::move(*parsed);
    }
    return native_get_member_with(instance, name, arguments, member_offset)
        .has_value();
}

bool Interpreter::native_set_member(const Value& base, const std::string& name,
                                    const std::size_t member_offset) {
    InstanceData& instance = *std::get<ObjectInstance>(base).data;
    skip_horizontal_whitespace();
    std::vector<CallArgument> arguments;
    if (!at_end() && current() == '(') {
        auto parsed = parse_call_argument_list();
        if (!parsed.has_value()) {
            return false;
        }
        arguments = std::move(*parsed);
        skip_horizontal_whitespace();
    }
    if (!at_end() && current() == '.') {
        // `Set Control.object.BuddyControl = x`: the member of what the
        // property holds.
        advance();
        Value holder{Nothing{}};
        if (execute_) {
            const auto keep = instance.shared_from_this();
            NativeFailure failure;
            if (!keep->native->get(*this, name, arguments, holder, failure)) {
                failure = NativeFailure{
                    438, "Object doesn't support this property or method"};
            }
            if (failure.number == kErrorAlreadyReported) {
                return false;
            }
            if (failure.number != 0) {
                return raise_failure(failure, member_offset);
            }
            if (!std::holds_alternative<ObjectInstance>(holder)) {
                return raise_runtime(424, vb_error_description(424),
                                     member_offset);
            }
        }
        return parse_member_set_assignment(holder, member_offset);
    }
    if (!consume('=')) {
        set_error("WFC0014", "expected assignment operator", offset_);
        return false;
    }
    skip_horizontal_whitespace();
    auto value = parse_expression();
    if (!value.has_value()) {
        return false;
    }
    if (!execute_) {
        return true;
    }
    const auto keep = instance.shared_from_this();
    NativeFailure failure;
    const std::size_t saved_offset = offset_;
    offset_ = member_offset;
    const bool known =
        keep->native->put(*this, name, arguments, *value, failure);
    offset_ = saved_offset;
    if (!known) {
        static_cast<void>(
            raise_runtime(438, "Object doesn't support this property or method",
                          member_offset));
        return false;
    }
    if (failure.number == kErrorAlreadyReported) {
        return false;
    }
    if (failure.number != 0) {
        static_cast<void>(raise_failure(failure, member_offset));
        return false;
    }
    return true;
}

bool Interpreter::names_built_in_member(const std::string& name) {
    auto* const instance = current_instance();
    if (instance == nullptr || instance->native == nullptr) {
        return false;
    }
    const ControlObject* const object = control_of(*instance);
    return object != nullptr && object->cls != nullptr &&
           ui::find_member(*object->cls, name, '*') != nullptr;
}

std::optional<Value> Interpreter::native_implicit_member(
    const std::string& name) {
    auto* const instance = current_instance();
    if (instance == nullptr || instance->native == nullptr ||
        instance->class_name == "wfcnative" || means_module(name) ||
        !native_owns(*instance, name)) {
        return std::nullopt;
    }
    return Value{ObjectInstance{instance->shared_from_this()}};
}

bool Interpreter::create_form_instance(
    const std::shared_ptr<InstanceData>& instance, const ClassDef& def,
    const std::size_t offset) {
    const ui::FrmObject& root = def.form->root;
    const std::string root_class =
        root.type.rfind("VB.", 0) == 0 ? root.type.substr(3) : root.type;
    const auto* form_class = ui::find_control_class(root_class);
    if (form_class == nullptr) {
        static_cast<void>(raise_runtime(
            429, "ActiveX component can't create object", offset));
        return false;
    }
    const std::string frx_directory = def.form_directory;
    const auto convert = [&](const ui::FrmProperty& source,
                             const ui::ControlClass& owner,
                             std::string property) -> std::optional<Value> {
        property = lower_text(property);
        std::string raw = source.value;
        if (source.in_resource) {
            std::string bytes;
            const std::string path =
                (frx_directory.empty() ? std::string{} : frx_directory + "/") +
                source.resource_file;
            if (ui::read_frx_record(path, source.resource_offset, bytes)) {
                raw = source.text_resource ? ansi_bytes_to_text(bytes) : bytes;
            } else {
                return std::nullopt;
            }
        }
        if (FormSupport::is_picture_property(property)) {
            PictureInfo info;
            if (!raw.empty() && read_picture_header(raw, info)) {
                return make_picture_value(raw, info);
            }
            return std::nullopt;
        }
        const auto* row = ui::find_member(owner, property, 'l');
        if (row == nullptr) {
            row = ui::find_member(owner, property, 'g');
        }
        const std::string type = row != nullptr ? row->type : "Variant";
        Value value;
        if (source.is_string || source.in_resource) {
            value = Value{raw};
        } else if (!raw.empty() && raw[0] == '&') {
            value = Value{static_cast<Integer>(
                std::strtoul(raw.c_str() + 2, nullptr, 16))};
        } else {
            value = Value{std::strtod(raw.c_str(), nullptr)};
        }
        NativeFailure ignored;
        if (!coerce_property(*this, value, type, ignored)) {
            return std::nullopt;
        }
        return value;
    };
    const auto apply = [&](ControlObject& object, const ui::FrmObject& source) {
        for (const auto& property : source.properties) {
            const std::string key = lower_text(property.name);
            if (!property.nested.empty()) {
                // A Font group: Name, Size, Weight, Italic, ...
                for (const auto& part : property.nested) {
                    const std::string part_key = lower_text(part.name);
                    const std::string target =
                        part_key == "name"            ? "fontname"
                        : part_key == "size"          ? "fontsize"
                        : part_key == "weight"        ? "fontbold"
                        : part_key == "italic"        ? "fontitalic"
                        : part_key == "underline"     ? "fontunderline"
                        : part_key == "strikethrough" ? "fontstrikethru"
                                                      : std::string{};
                    if (target.empty()) {
                        continue;
                    }
                    if (part_key == "weight") {
                        // Weight 700 and up is bold.
                        object.values[target] = Value{
                            std::strtod(part.value.c_str(), nullptr) >= 700.0};
                    } else if (auto value =
                                   convert(part, *object.cls, target)) {
                        object.values[target] = std::move(*value);
                    }
                }
                continue;
            }
            if (key == "shortcut") {
                // A menu's shortcut is written as SendKeys text (^S, {F1}),
                // without quotes: it is kept as that text.
                object.values[key] = Value{property.value};
                continue;
            }
            if (key == "list" && property.in_resource && object.is_list()) {
                // A list record: a 16-bit count, then each item as a 16-bit
                // length and its text.
                std::string bytes;
                const std::string path =
                    (frx_directory.empty() ? std::string{}
                                           : frx_directory + "/") +
                    property.resource_file;
                if (!ui::read_frx_record(path, property.resource_offset,
                                         bytes) ||
                    bytes.size() < 2U) {
                    continue;
                }
                const auto read16 = [&](const std::size_t at) {
                    return static_cast<std::size_t>(
                        static_cast<unsigned char>(bytes[at]) |
                        (static_cast<unsigned char>(bytes[at + 1U]) << 8U));
                };
                const std::size_t count = read16(0);
                std::size_t at = 2;
                for (std::size_t i = 0; i < count && at + 2U <= bytes.size();
                     ++i) {
                    const std::size_t length = read16(at);
                    at += 2U;
                    if (at + length > bytes.size()) {
                        break;
                    }
                    object.items.push_back(bytes.substr(at, length));
                    at += length;
                }
                object.chosen.assign(object.items.size(), false);
                continue;
            }
            if (key == "index") {
                continue;  // consumed by the control-array logic
            }
            if (auto value = convert(property, *object.cls, key)) {
                object.values[key] = std::move(*value);
            }
        }
        // Form size: ClientWidth/ClientHeight stand for Width/Height.
        if (object.is_form) {
            static const std::pair<const char*, const char*> sizes[] = {
                {"clientwidth", "width"}, {"clientheight", "height"}};
            for (const auto& [from, to] : sizes) {
                // (A form or MDI form gets its frame when its windows are
                // made.)
                if (!FormSupport::has_frame(object) &&
                    object.values.contains(from) &&
                    !object.values.contains(to)) {
                    object.values[to] = object.values[from];
                }
            }
        }
        // A design-time scale that differs from the client area makes the
        // scale mode "user".
        if (FormSupport::is_surface(object) &&
            !object.values.contains("scalemode") &&
            (object.values.contains("scalewidth") ||
             object.values.contains("scaleheight"))) {
            const auto width = object.values.find("scalewidth");
            const auto height = object.values.find("scaleheight");
            const bool differs = (width != object.values.end() &&
                                  as_double(width->second) !=
                                      FormSupport::client_width(object)) ||
                                 (height != object.values.end() &&
                                  as_double(height->second) !=
                                      FormSupport::client_height(object));
            if (differs) {
                object.values["scalemode"] = Value{Int16{0}};
            }
        }
        object.design = object.values;
    };

    auto form_object =
        std::make_shared<ControlObject>(form_class, root.name, -1L, true);
    form_object->form = instance;
    form_object->self = instance;
    apply(*form_object, root);
    instance->native = form_object;

    // Controls, in file order; containers contribute their children.
    const auto native_class =
        [&](const std::string& type) -> const ui::ControlClass* {
        std::string leaf = type;
        if (leaf.rfind("VB.", 0) == 0) {
            leaf = leaf.substr(3);
        }
        if (const auto* intrinsic = ui::find_control_class(leaf)) {
            return intrinsic;
        }
        const auto dot = leaf.rfind('.');
        if (dot != std::string::npos) {
            return library_control_class(leaf.substr(0, dot),
                                         leaf.substr(dot + 1U));
        }
        return nullptr;
    };
    long next_order = 0;
    const auto make_control = [&](const ui::FrmObject& source,
                                  const ui::ControlClass& control_class,
                                  const long array_index,
                                  const ui::FrmObject& parent) {
        auto object = std::make_shared<ControlObject>(
            &control_class, source.name, array_index, false);
        object->form = instance;
        ComctlSupport::init(*object);
        object->order = next_order++;
        if (&control_class == &kExtenderClass) {
            const auto proxy = class_definitions_.find(lower_text(source.type));
            if (proxy != class_definitions_.end()) {
                object->activex_clsid = proxy->second.com_clsid;
                object->type_label = proxy->second.display_name;
            } else {
                const auto dot = source.type.rfind('.');
                const auto local = class_definitions_.find(lower_text(
                    dot == std::string::npos ? source.type
                                             : source.type.substr(dot + 1U)));
                if (local != class_definitions_.end()) {
                    object->type_label = local->second.display_name;
                }
            }
        }
        if (&parent != &root) {
            object->container = lower_text(parent.name);
            if (const auto* index = parent.find("Index"); index != nullptr) {
                object->container_index =
                    std::strtol(index->value.c_str(), nullptr, 10);
            }
        }
        apply(*object, source);
        comctl_load_persisted(*this, *object, source, frx_directory);
        ComctlSupport::add_defaults(*object);
        if (object->comctl != nullptr) {
            object->as_designed =
                [this, frx_directory,
                 design = std::make_shared<const ui::FrmObject>(source)](
                    ControlObject& item) {
                    ComctlSupport::init(item);
                    comctl_load_persisted(*this, item, *design, frx_directory);
                    ComctlSupport::add_defaults(item);
                };
        } else if (object->class_key == "listbox" ||
                   object->class_key == "combobox") {
            object->as_designed =
                [items = object->items, data = object->item_data,
                 chosen = object->chosen](ControlObject& item) {
                    item.items = items;
                    item.item_data = data;
                    item.chosen = chosen;
                    item.list_index = -1;
                    item.new_index = -1;
                    item.top_index = 0;
                };
        }
        auto data = std::make_shared<InstanceData>();
        data->class_name = "wfcnative";
        data->native = object;
        object->self = data;
        return Value{ObjectInstance{std::move(data)}};
    };
    std::map<std::string, std::shared_ptr<InstanceData>> arrays;
    const auto add_controls = [&](const auto& self,
                                  const ui::FrmObject& parent) -> void {
        for (const auto& child : parent.children) {
            const auto* control_class = native_class(child.type);
            std::string clsid;
            std::string user_control;
            if (control_class == nullptr) {
                // A UserControl of the project (`Library.Class`), or an
                // ActiveX control of a referenced type library.
                const auto dot = child.type.rfind('.');
                const std::string leaf = lower_text(
                    dot == std::string::npos ? child.type
                                             : child.type.substr(dot + 1U));
                const auto proxy =
                    class_definitions_.find(lower_text(child.type));
                const auto local = class_definitions_.find(leaf);
                if (proxy != class_definitions_.end() &&
                    !proxy->second.com_clsid.empty()) {
                    control_class = &kExtenderClass;
                    clsid = proxy->second.com_clsid;
                } else if (local != class_definitions_.end() &&
                           local->second.form != nullptr &&
                           local->second.form->root.type == "VB.UserControl") {
                    control_class = &kExtenderClass;
                    user_control = leaf;
                } else {
                    continue;
                }
            }
            const std::string key = lower_text(child.name);
            const auto* index_property = child.find("Index");
            if (index_property != nullptr) {
                const long array_index =
                    std::strtol(index_property->value.c_str(), nullptr, 10);
                auto found = arrays.find(key);
                if (found == arrays.end()) {
                    auto data = std::make_shared<InstanceData>();
                    data->class_name = "wfcnative";
                    data->native = std::make_shared<ControlArray>();
                    found = arrays.emplace(key, data).first;
                    instance->fields.variables[key] =
                        Value{ObjectInstance{data}};
                    instance->fields.object_variables.insert(key);
                }
                dynamic_cast<ControlArray*>(found->second->native.get())
                    ->elements[array_index] =
                    make_control(child, *control_class, array_index, parent);
                if (!user_control.empty()) {
                    control_of(
                        dynamic_cast<ControlArray*>(found->second->native.get())
                            ->elements[array_index])
                        ->usercontrol_class = user_control;
                }
            } else {
                instance->fields.variables[key] =
                    make_control(child, *control_class, -1L, parent);
                if (!user_control.empty()) {
                    control_of(instance->fields.variables[key])
                        ->usercontrol_class = user_control;
                }
                instance->fields.object_variables.insert(key);
            }
            self(self, child);
        }
    };
    add_controls(add_controls, root);
    if (current_program().hooks != nullptr) {
        current_program().hooks->form_created(instance);
    }
    // Form_Initialize / UserControl_Initialize: the instance now exists.
    static std::set<const InstanceData*> initializing;
    if (initializing.insert(instance.get()).second) {
        std::vector<Value> none;
        const bool ok = FormSupport::raise(*this, *instance, "", -1,
                                           "initialize", none, offset);
        initializing.erase(instance.get());
        return ok;
    }
    return true;
}

bool Interpreter::terminate_released_form(InstanceData& instance) {
    const ControlObject* object = control_of(instance);
    if (object == nullptr || !object->is_form || object->loaded ||
        object->class_key == "usercontrol") {
        return true;
    }
    std::vector<Value> none;
    return FormSupport::raise(*this, instance, "", -1, "terminate", none,
                              offset_);
}

bool Interpreter::parse_load_unload_statement(const bool unload) {
    skip_horizontal_whitespace();
    const auto offset = offset_;
    auto identifier = parse_identifier(nullptr);
    if (!identifier.has_value()) {
        set_error("WFC0011", "expected a form name", offset);
        return false;
    }
    {
        // `Load Control(index)` / `Unload Control(index)`: a control array
        // element.
        const auto after_name = offset_;
        skip_horizontal_whitespace();
        if (!at_end() && current() == '(') {
            const auto variable = find_variable(*identifier);
            const auto* holder =
                variable.value != nullptr
                    ? std::get_if<ObjectInstance>(variable.value)
                    : nullptr;
            auto* array =
                holder != nullptr && holder->data != nullptr
                    ? dynamic_cast<ControlArray*>(holder->data->native.get())
                    : nullptr;
            if (array != nullptr) {
                advance();
                skip_horizontal_whitespace();
                auto index_value = parse_expression();
                if (!index_value.has_value()) {
                    return false;
                }
                skip_horizontal_whitespace();
                if (!consume(')')) {
                    set_error("WFC0005", "expected closing parenthesis",
                              offset_);
                    return false;
                }
                if (!execute_) {
                    return true;
                }
                const auto wanted = whole_value(*index_value);
                if (!wanted.has_value()) {
                    set_error("WFC0073", "Type mismatch", offset);
                    return false;
                }
                const auto keep = holder->data;
                return FormSupport::array_element(*this, *array, *wanted,
                                                  unload, offset);
            }
        }
        offset_ = after_name;
    }
    Value target{Nothing{}};
    if (*identifier == "me") {
        auto me = me_value(offset);
        if (!me.has_value()) {
            return false;
        }
        target = std::move(*me);
    } else {
        const auto variable = find_variable(*identifier);
        if (variable.value == nullptr) {
            set_error("WFC0015", "undeclared variable", offset);
            return false;
        }
        target = *variable.value;
    }
    if (!execute_) {
        return true;
    }
    const auto* holder = std::get_if<ObjectInstance>(&target);
    if (holder == nullptr || holder->data == nullptr ||
        control_of(*holder->data) == nullptr ||
        !control_of(*holder->data)->is_form) {
        static_cast<void>(raise_runtime(
            91, "Object variable or With block variable not set", offset));
        return false;
    }
    const auto keep = holder->data;
    return unload ? FormSupport::unload(*this, *keep, 1, offset)
                  : FormSupport::ensure_loaded(*this, *keep, offset);
}

namespace {

// The global `Forms` collection.
class FormsCollection final : public NativeObject {
public:
    [[nodiscard]] bool default_is_indexed() const override { return true; }
    [[nodiscard]] std::string type_name() const override { return "Object"; }
    [[nodiscard]] bool has_member(const std::string& member) const override {
        return member == "count" || member == "item" || member == "_default";
    }
    [[nodiscard]] bool get(Interpreter& in, const std::string& member,
                           std::vector<CallArgument>& arguments, Value& result,
                           NativeFailure& failure) override {
        std::vector<Value> forms;
        static_cast<void>(enumerate(in, forms));
        if (member == "count") {
            result = Value{static_cast<Integer>(forms.size())};
            return true;
        }
        if (member == "item" || member == "_default") {
            const auto wanted = arguments.size() == 1U
                                    ? whole_value(arguments[0].value)
                                    : std::nullopt;
            if (!wanted.has_value() || *wanted < 0 ||
                static_cast<std::size_t>(*wanted) >= forms.size()) {
                failure = NativeFailure{9, "Subscript out of range"};
                return true;
            }
            result = forms[static_cast<std::size_t>(*wanted)];
            return true;
        }
        return false;
    }
    [[nodiscard]] bool put(Interpreter&, const std::string&,
                           std::vector<CallArgument>&, const Value&,
                           NativeFailure&) override {
        return false;
    }
    [[nodiscard]] bool enumerate(Interpreter& in,
                                 std::vector<Value>& items) override {
        FormSupport::loaded_forms(in, items);
        return true;
    }
};

}  // namespace

namespace {

// The `Controls` collection of a form.
class ControlsCollection final : public NativeObject {
public:
    [[nodiscard]] bool default_is_indexed() const override { return true; }
    explicit ControlsCollection(std::weak_ptr<InstanceData> owner)
        : form(std::move(owner)) {}
    [[nodiscard]] std::string type_name() const override { return "Controls"; }
    [[nodiscard]] bool has_member(const std::string& member) const override {
        return member == "count" || member == "item" || member == "_default" ||
               member == "add" || member == "remove";
    }
    [[nodiscard]] bool get(Interpreter& in, const std::string& member,
                           std::vector<CallArgument>& arguments, Value& result,
                           NativeFailure& failure) override {
        if (member == "add" || member == "remove") {
            return FormSupport::controls_edit(in, form.lock(), member,
                                              arguments, result, failure);
        }
        std::vector<Value> controls;
        static_cast<void>(enumerate(in, controls));
        if (member == "count") {
            result = Value{static_cast<Integer>(controls.size())};
            return true;
        }
        if (member != "item" && member != "_default") {
            return false;
        }
        if (arguments.size() != 1U) {
            failure = NativeFailure{450, "Wrong number of arguments"};
            return true;
        }
        if (const auto* name = std::get_if<std::string>(&arguments[0].value)) {
            const std::string wanted = lower_text(*name);
            for (const auto& entry : controls) {
                const ControlObject* object = control_of(entry);
                if (object != nullptr && object->name == wanted) {
                    result = entry;
                    return true;
                }
            }
            failure = NativeFailure{343, "Object not found"};
            return true;
        }
        const auto position = whole_value(arguments[0].value);
        if (!position.has_value() || *position < 0 ||
            static_cast<std::size_t>(*position) >= controls.size()) {
            failure = NativeFailure{9, "Subscript out of range"};
            return true;
        }
        result = controls[static_cast<std::size_t>(*position)];
        return true;
    }
    [[nodiscard]] bool put(Interpreter&, const std::string&,
                           std::vector<CallArgument>&, const Value&,
                           NativeFailure&) override {
        return false;
    }
    [[nodiscard]] bool enumerate(Interpreter& in,
                                 std::vector<Value>& items) override {
        static_cast<void>(in);
        const auto owner = form.lock();
        if (owner == nullptr) {
            return true;
        }
        // Creation order; array elements follow their array's position.
        std::vector<std::pair<long, Value>> ordered;
        FormSupport::for_each_control(*owner, [&](ControlObject& object) {
            const Value* held = nullptr;
            const auto direct = owner->fields.variables.find(object.name);
            if (direct != owner->fields.variables.end() && object.index < 0) {
                held = &direct->second;
            } else if (direct != owner->fields.variables.end()) {
                const auto* holder =
                    std::get_if<ObjectInstance>(&direct->second);
                if (holder != nullptr) {
                    if (auto* array = dynamic_cast<ControlArray*>(
                            holder->data->native.get())) {
                        const auto element = array->elements.find(object.index);
                        if (element != array->elements.end()) {
                            held = &element->second;
                        }
                    }
                }
            }
            if (held != nullptr) {
                ordered.emplace_back(object.order * 100000L + object.index + 1,
                                     *held);
            }
        });
        std::sort(ordered.begin(), ordered.end(),
                  [](const auto& left, const auto& right) {
                      return left.first < right.first;
                  });
        for (auto& entry : ordered) {
            items.push_back(std::move(entry.second));
        }
        return true;
    }
    std::weak_ptr<InstanceData> form;
};

}  // namespace

Value FormSupport::control_value(InstanceData& form,
                                 const ControlObject& object) {
    const auto direct = form.fields.variables.find(object.name);
    if (direct == form.fields.variables.end()) {
        return Value{Nothing{}};
    }
    if (object.index < 0) {
        return direct->second;
    }
    if (const auto* holder = std::get_if<ObjectInstance>(&direct->second)) {
        if (auto* array =
                dynamic_cast<ControlArray*>(holder->data->native.get())) {
            const auto element = array->elements.find(object.index);
            if (element != array->elements.end()) {
                return element->second;
            }
        }
    }
    return Value{Nothing{}};
}

bool FormSupport::array_element(Interpreter& in, ControlArray& array,
                                const long index, const bool unload,
                                const std::size_t offset) {
    ControlObject* first = array.elements.empty()
                               ? nullptr
                               : control_of(array.elements.begin()->second);
    const auto fail = [&](const Integer number, const std::string& text) {
        static_cast<void>(in.raise_runtime(number, text, offset));
        return false;
    };
    if (first == nullptr) {
        return fail(340, "Control array element doesn't exist");
    }
    const auto owner = first->form.lock();
    if (owner == nullptr) {
        return fail(340, "Control array element doesn't exist");
    }
    const auto existing = array.elements.find(index);
    if (unload) {
        if (existing == array.elements.end()) {
            return fail(340, "Control array element '" + std::to_string(index) +
                                 "' doesn't exist");
        }
        ControlObject* object = control_of(existing->second);
        if (object == nullptr || !object->dynamic ||
            parent_opens(in, *object)) {
            return fail(361, "Can't load or unload this object");
        }
        auto& state = runtime(in);
        const auto keep = object->self.lock();
        release_user_control(in, *object);
        if (object->window != ui::kNoWindow) {
            state.bindings.erase(object->window);
            state.host->destroy_window(object->window);
        }
        array.elements.erase(index);
        return true;
    }
    if (existing != array.elements.end()) {
        return fail(360, "Object already loaded");
    }
    if (parent_opens(in, *first)) {
        return fail(388, "Can't set Visible property from a parent menu");
    }
    // A menu is loaded as the first one is now, any other control as it was
    // designed and hidden.
    const bool menu = first->class_key == "menu";
    auto object = std::make_shared<ControlObject>(
        first->cls, first->display_name, index, false);
    object->form = first->form;
    object->container = first->container;
    object->container_index = first->container_index;
    object->values = menu ? first->values : first->design;
    object->design = first->design;
    if (!menu) {
        object->values["visible"] = Value{false};
        object->design["visible"] = Value{false};
    }
    object->order = first->order;
    object->activex_clsid = first->activex_clsid;
    object->usercontrol_class = first->usercontrol_class;
    object->type_label = first->type_label;
    object->dynamic = true;
    auto data = std::make_shared<InstanceData>();
    data->class_name = "wfcnative";
    data->native = object;
    object->self = data;
    array.elements[index] = Value{ObjectInstance{std::move(data)}};
    const ControlObject* owner_object = control_of(*owner);
    if (owner_object != nullptr && owner_object->loaded &&
        object->is_user_control_host()) {
        return add_user_control(in, *owner, *object,
                                UserControlOrigin::kElement, first);
    }
    if (owner_object != nullptr && owner_object->loaded) {
        object->window = runtime(in).host->create_window(
            object->is_activex() ? "ActiveX:" + object->activex_clsid
                                 : window_kind(*object),
            parent_window(*owner, *owner_object, *object));
        bind(in, *object);
        mirror_all(in, *object);
        if (object->is_activex() && !attach_activex(in, *object)) {
            return false;
        }
    }
    return true;
}

// Controls.Add(ProgID, Name[, Container]) and Controls.Remove(Name).
bool FormSupport::controls_edit(Interpreter& in,
                                const std::shared_ptr<InstanceData>& form,
                                const std::string& member,
                                std::vector<CallArgument>& arguments,
                                Value& result, NativeFailure& failure) {
    result = Value{Empty{}};
    if (form == nullptr) {
        failure = NativeFailure{91,
                                "Object variable or With block variable "
                                "not set"};
        return true;
    }
    const auto text_of = [&](const std::size_t index) {
        return index < arguments.size() && std::holds_alternative<std::string>(
                                               arguments[index].value)
                   ? std::get<std::string>(arguments[index].value)
                   : std::string{};
    };
    const std::string name = lower_text(text_of(member == "add" ? 1U : 0U));
    auto& runtime_state = runtime(in);
    const ControlObject* owner = control_of(*form);
    if (member == "remove") {
        const auto held = form->fields.variables.find(name);
        ControlObject* object = held == form->fields.variables.end()
                                    ? nullptr
                                    : control_of(held->second);
        if (object == nullptr || !object->dynamic || object->index >= 0) {
            failure = NativeFailure{361, "Can't load or unload this object"};
            return true;
        }
        const auto keep = object->self.lock();
        release_user_control(in, *object);
        if (object->window != ui::kNoWindow) {
            runtime_state.bindings.erase(object->window);
            runtime_state.host->destroy_window(object->window);
        }
        release_activex(*object);
        form->fields.variables.erase(name);
        form->fields.object_variables.erase(name);
        return true;
    }
    if (arguments.size() < 2U || arguments.size() > 3U) {
        failure = NativeFailure{450, "Wrong number of arguments"};
        return true;
    }
    std::string progid = lower_text(text_of(0));
    if (progid.rfind("vb.", 0) == 0) {
        progid = progid.substr(3);
    }
    static const std::set<std::string> addable = {
        "picturebox",    "label",      "textbox",      "frame",
        "commandbutton", "checkbox",   "optionbutton", "combobox",
        "listbox",       "hscrollbar", "vscrollbar",   "timer",
        "drivelistbox",  "dirlistbox", "filelistbox",  "shape",
        "line",          "image"};
    const ui::ControlClass* control_class =
        addable.contains(progid) ? ui::find_control_class(progid) : nullptr;
    if (control_class == nullptr) {
        control_class = common_control_class(progid);
    }
    std::string clsid;
    // A UserControl of the project: `Project.Class`.
    std::string user_control;
    if (control_class == nullptr) {
        const auto dot = progid.rfind('.');
        const auto local =
            dot == std::string::npos
                ? in.class_definitions_.end()
                : in.class_definitions_.find(progid.substr(dot + 1U));
        if (local != in.class_definitions_.end() &&
            local->second.form != nullptr &&
            local->second.form->root.type == "VB.UserControl") {
            user_control = local->first;
            control_class = &kExtenderClass;
        }
    }
    if (control_class == nullptr) {
        // An ActiveX control by ProgID or CLSID.
        clsid = in.com_progid_to_clsid(text_of(0));
        if (!clsid.empty()) {
            control_class = &kExtenderClass;
        }
    }
    if (control_class == nullptr) {
        failure = NativeFailure{711,
                                "Invalid class string. Looking for "
                                "object with ProgID: " +
                                    text_of(0)};
        return true;
    }
    if (name.empty() || form->fields.variables.contains(name)) {
        failure =
            NativeFailure{727, "There is already a control with the name '" +
                                   text_of(1) + "'"};
        return true;
    }
    auto object =
        std::make_shared<ControlObject>(control_class, text_of(1), -1L, false);
    object->form = form;
    object->activex_clsid = clsid;
    ComctlSupport::init(*object);
    if (!user_control.empty()) {
        object->usercontrol_class = user_control;
        object->type_label =
            in.class_definitions_.at(user_control).display_name;
    }
    long order = 0;
    for_each_control(*form, [&](ControlObject& other) {
        order = std::max(order, other.order + 1);
    });
    object->order = order;
    object->dynamic = true;
    if (ui::find_member(*object->cls, "tabindex", 'l') != nullptr ||
        (object->comctl != nullptr && object->class_key != "imagelist" &&
         object->class_key != "commondialog" &&
         object->class_key != "winsock")) {
        // A new control is the last one in the tab order.
        double place = 0.0;
        for_each_control(*form, [&](ControlObject& other) {
            if (other.values.contains("tabindex")) {
                place = std::max(place, number_of(other, "tabindex") + 1.0);
            }
        });
        object->values["tabindex"] = Value{static_cast<Int16>(place)};
    }
    if (arguments.size() == 3U) {
        if (const ControlObject* holder = control_of(arguments[2].value)) {
            object->container = holder->name;
            object->container_index = holder->index;
        }
    }
    object->values["visible"] = Value{false};
    if (object->comctl != nullptr) {
        ComctlSupport::add_defaults(*object);
        // The sizes VB6 gives a new control (Toolbar and StatusBar are as
        // wide as the form).
        const std::string& key = object->class_key;
        const bool bar = key == "toolbar" || key == "statusbar";
        object->values["width"] = Value{
            static_cast<float>(bar && owner != nullptr ? client_width(*owner)
                               : key == "monthview"    ? 2700.0
                               : key == "updown"       ? 255.0
                               : key == "animation"    ? 1140.0
                                                       : 1500.0)};
        if (key == "imagecombo") {
            // Its text is its name.
            object->values["text"] = Value{object->display_name};
        }
        if (bar) {
            object->values["align"] =
                Value{static_cast<Int16>(key == "toolbar" ? 1 : 2)};
        }
        object->values["height"] = Value{key == "toolbar"      ? 660.0F
                                         : key == "statusbar"  ? 375.0F
                                         : key == "imagecombo" ? 330.0F
                                         : key == "monthview"  ? 2370.0F
                                         : key == "animation"  ? 570.0F
                                                               : 750.0F};
    }
    object->design = object->values;
    auto data = std::make_shared<InstanceData>();
    data->class_name = "wfcnative";
    data->native = object;
    object->self = data;
    result = Value{ObjectInstance{data}};
    form->fields.variables[name] = result;
    form->fields.object_variables.insert(name);
    if (owner != nullptr && owner->loaded && object->is_user_control_host()) {
        if (!add_user_control(in, *form, *object, UserControlOrigin::kAdded,
                              nullptr)) {
            failure = reported();
            form->fields.variables.erase(name);
            form->fields.object_variables.erase(name);
        }
        return true;
    }
    if (owner != nullptr && owner->loaded) {
        object->window = runtime_state.host->create_window(
            object->is_activex() ? "ActiveX:" + object->activex_clsid
                                 : window_kind(*object),
            parent_window(*form, *owner, *object));
        bind(in, *object);
        mirror_all(in, *object);
        if (object->is_activex() && !attach_activex(in, *object)) {
            failure = reported();
            runtime_state.bindings.erase(object->window);
            runtime_state.host->destroy_window(object->window);
            form->fields.variables.erase(name);
            form->fields.object_variables.erase(name);
            return true;
        }
    }
    return true;
}

bool FormSupport::form_member(Interpreter& in, ControlObject& self,
                              const std::string& member, Value& result) {
    const auto form = self.form.lock();
    if (form == nullptr) {
        return false;
    }
    if (self.class_key == "usercontrol" && member == "extender") {
        result = self.extender;
        return true;
    }
    if (self.class_key == "usercontrol" && member == "parent") {
        // The form (or UserControl) that the control is on, like
        // Extender.Parent: not a Frame or PictureBox between them.
        const ControlObject* host = control_of(self.extender);
        const auto holder = host != nullptr ? host->form.lock() : nullptr;
        if (holder == nullptr) {
            return false;
        }
        result = Value{ObjectInstance{holder}};
        return true;
    }
    if (self.class_key == "usercontrol" && member == "ambient") {
        // One object for the life of the control, always up to date.
        if (!std::holds_alternative<ObjectInstance>(self.ambient)) {
            if (auto made = in.instantiate_class(
                    built_in_class(in, "wfcambient", "ambientproperties"),
                    in.offset_)) {
                self.ambient = std::move(*made);
            }
        }
        fill_ambient(self);
        result = self.ambient;
        return true;
    }
    if (self.class_key == "usercontrol" && member == "eventsfrozen") {
        // Until the form has been displayed, and while it unloads.
        const ControlObject* host = control_of(self.extender);
        const auto holder = host != nullptr ? host->form.lock() : nullptr;
        const ControlObject* owner =
            holder != nullptr ? control_of(*holder) : nullptr;
        result =
            Value{owner == nullptr || !owner->activated || !host->events_live};
        return true;
    }
    if (self.class_key == "usercontrol" && member == "propertychanged") {
        result = Value{Empty{}};  // a form has no designer to notify
        return true;
    }
    if (self.is_form && member == "controls") {
        auto data = std::make_shared<InstanceData>();
        data->class_name = "wfcnative";
        data->native = std::make_shared<ControlsCollection>(form);
        result = Value{ObjectInstance{std::move(data)}};
        return true;
    }
    if (self.is_form && member == "count") {
        // What Controls.Count gives, as an Integer.
        std::vector<Value> controls;
        static_cast<void>(ControlsCollection(form).enumerate(in, controls));
        result = Value{static_cast<Int16>(controls.size())};
        return true;
    }
    if (self.is_form && self.class_key == "mdiform" && member == "activeform") {
        result = Value{Nothing{}};
        const auto children = mdi_children(in);
        const auto& state = runtime(in);
        const auto binding = state.bindings.find(state.host->focus());
        std::shared_ptr<InstanceData> active;
        if (binding != state.bindings.end()) {
            const auto owner = binding->second.form.lock();
            const ControlObject* owner_object =
                owner ? control_of(*owner) : nullptr;
            if (owner_object != nullptr && is_mdi_child(*owner_object)) {
                active = owner;
            }
        }
        if (active == nullptr) {
            for (auto it = children.rbegin(); it != children.rend(); ++it) {
                const ControlObject* child = control_of(**it);
                if (child != nullptr && child->shown) {
                    active = *it;
                    break;
                }
            }
        }
        if (active != nullptr) {
            result = Value{ObjectInstance{active}};
        }
        return true;
    }
    if (self.is_form && member == "activecontrol") {
        result = Value{Nothing{}};
        if (const ControlObject* focused = focused_on(in, *form)) {
            result = control_value(*form, *focused);
        }
        return true;
    }
    if (!self.is_form && member == "parent") {
        result = Value{ObjectInstance{form}};
        return true;
    }
    if (!self.is_form && member == "container") {
        result = Value{ObjectInstance{form}};
        if (!self.container.empty()) {
            if (const ControlObject* holder = control_named(
                    *form, self.container, self.container_index)) {
                result = control_value(*form, *holder);
            }
        }
        return true;
    }
    return false;
}

std::string lower_native_type(const InstanceData& instance) {
    return instance.native != nullptr ? lower_text(instance.native->type_name())
                                      : std::string{};
}

void Interpreter::register_native_types() {
    std::set<std::string> mentioned;
    const auto collect = [&](const std::string_view text) {
        std::string word;
        for (const char c : text) {
            if (is_identifier_part(c)) {
                word.push_back(ascii_lower(c));
            } else if (!word.empty()) {
                mentioned.insert(std::move(word));
                word.clear();
            }
        }
        if (!word.empty()) {
            mentioned.insert(std::move(word));
        }
    };
    collect(source_);
    std::set<std::string> user_classes;
    for (const auto& module : class_sources_) {
        collect(module.source);
        user_classes.insert(lower_text(module.name));
    }
    std::vector<std::string> names = {
        "control",           "form",    "mdiform", "stdpicture",   "picture",
        "vbcontrolextender", "stdfont", "font",    "ipicturedisp", "ifontdisp",
        "ipicture",          "ifont"};
    for (const auto& control_class : ui::control_classes()) {
        names.push_back(lower_text(control_class.name));
    }
    // The MSComctlLib controls, collections and value objects accept any
    // control or item object in an `As` clause.
    std::set<std::string> common_types;
    for (auto& name : comctl_type_names()) {
        common_types.insert(name);
        names.push_back(name);
    }
    for (const auto& name : names) {
        if (!mentioned.contains(name) || user_classes.contains(name) ||
            class_definitions_.contains(name)) {
            continue;
        }
        ClassDef proxy;
        proxy.display_name = name;
        proxy.native_type = common_types.contains(name) ? "control" : name;
        if (common_types.contains(name)) {
            const std::string library =
                name == "winsock"        ? "mswinsocklib."
                : name == "commondialog" ? "mscomdlg."
                : name == "updown" || name == "animation" ||
                        name == "monthview" || name == "dtpicker" ||
                        name == "flatscrollbar"
                    ? "mscomctl2."
                    : "mscomctllib.";
            class_definitions_.emplace(library + name, proxy);
        }
        class_definitions_.emplace(name, std::move(proxy));
    }
}

void Interpreter::form_refresh_surfaces() {
    if (forms_ && forms_->host) {
        forms_->host->refresh_surfaces();
    }
}

std::uint64_t Interpreter::form_paints_raised() const {
    return forms_ && forms_->host ? forms_->host->paints_raised() : 0U;
}

bool Interpreter::form_paint_after_call(const std::uint64_t before) {
    return form_paints_raised() == before ||
           FormSupport::paint_waiting(*this, ui::kNoWindow);
}

bool Interpreter::form_screen_metric(const long index, long& value) {
    if (!fit_screen_ || ui_mode_ != "win32") {
        return false;
    }
    return FormSupport::runtime(*this).host->screen_metric(index, value);
}

void Interpreter::form_screen_pointer(const long pointer) {
    if (forms_ && forms_->host) {
        forms_->host->set_screen_pointer(pointer);
    }
}

Value Interpreter::form_active(const int what) {
    if (!forms_) {
        return Value{Nothing{}};
    }
    const auto& state = *forms_;
    std::shared_ptr<InstanceData> form;
    const ControlObject* control = nullptr;
    const auto path = FormSupport::focus_path(state);
    if (path.leaf != nullptr) {
        form = path.root();
        control = path.at(0)->is_form ? nullptr : path.at(0);
    }
    if (form == nullptr) {
        for (auto it = state.loaded.rbegin(); it != state.loaded.rend(); ++it) {
            const auto candidate = it->lock();
            const ControlObject* object =
                candidate ? control_of(*candidate) : nullptr;
            if (object != nullptr && object->shown) {
                form = candidate;
                break;
            }
        }
    }
    if (form == nullptr) {
        return Value{Nothing{}};
    }
    if (what == 0) {
        return Value{ObjectInstance{form}};
    }
    return control != nullptr ? FormSupport::control_value(*form, *control)
                              : Value{Nothing{}};
}

std::shared_ptr<NativeObject> make_forms_collection() {
    return std::make_shared<FormsCollection>();
}

namespace {

// The printers `Printers` lists.
[[nodiscard]] std::vector<ui::PrinterInfo> printer_list(Interpreter& in) {
    if (FormSupport::system_printing(in)) {
        return ui::system_printers();
    }
    return {ui::make_virtual_printer()->info()};
}

// A Printer object printing on `info` (the virtual printer when the system
// cannot open it).
[[nodiscard]] Value make_printer_object(Interpreter& in,
                                        const ui::PrinterInfo& info) {
    std::shared_ptr<ui::PrinterDevice> device;
    if (FormSupport::system_printing(in)) {
        device = ui::make_system_printer(info, FormSupport::printer_output());
    }
    if (device == nullptr) {
        device = ui::make_virtual_printer();
    }
    device->set_document_name(FormSupport::document_name(in));
    auto holder = std::make_shared<InstanceData>();
    holder->class_name = "wfcnative";
    auto object = std::make_shared<ControlObject>(
        ui::find_control_class("Printer"), "Printer", -1L, false);
    object->self = holder;
    object->printer = std::move(device);
    object->values["fontname"] = Value{std::string{"Arial"}};
    object->values["fontsize"] = Value{8.25F};
    object->values["fonttransparent"] = Value{true};
    object->values["scalemode"] = Value{Int16{1}};
    object->values["drawwidth"] = Value{Int16{1}};
    object->values["drawmode"] = Value{Int16{13}};
    object->values["fillstyle"] = Value{Int16{1}};
    object->values["forecolor"] = Value{Integer{0}};
    object->values["fillcolor"] = Value{Integer{0}};
    object->values["currentx"] = Value{0.0F};
    object->values["currenty"] = Value{0.0F};
    object->values["trackdefault"] = Value{true};
    holder->native = std::move(object);
    return Value{ObjectInstance{std::move(holder)}};
}

// The `Printers` collection: a Printer object for each installed printer.
class PrintersCollection final : public NativeObject {
public:
    [[nodiscard]] bool default_is_indexed() const override { return true; }
    [[nodiscard]] std::string type_name() const override { return "Printers"; }
    [[nodiscard]] bool has_member(const std::string& member) const override {
        return member == "count" || member == "item" || member == "_default";
    }
    [[nodiscard]] bool get(Interpreter& in, const std::string& member,
                           std::vector<CallArgument>& arguments, Value& result,
                           NativeFailure& failure) override {
        fill(in);
        if (member == "count") {
            result = Value{static_cast<Integer>(printers_.size())};
            return true;
        }
        if (member == "item" || member == "_default") {
            const auto wanted = arguments.size() == 1U
                                    ? whole_value(arguments[0].value)
                                    : std::nullopt;
            if (!wanted.has_value() || *wanted < 0 ||
                static_cast<std::size_t>(*wanted) >= printers_.size()) {
                failure = NativeFailure{9, "Subscript out of range"};
                return true;
            }
            result = printers_[static_cast<std::size_t>(*wanted)];
            return true;
        }
        return false;
    }
    [[nodiscard]] bool put(Interpreter&, const std::string&,
                           std::vector<CallArgument>&, const Value&,
                           NativeFailure&) override {
        return false;
    }
    [[nodiscard]] bool enumerate(Interpreter& in,
                                 std::vector<Value>& items) override {
        fill(in);
        items = printers_;
        return true;
    }

private:
    void fill(Interpreter& in) {
        if (filled_) {
            return;
        }
        filled_ = true;
        for (const auto& info : printer_list(in)) {
            printers_.push_back(make_printer_object(in, info));
        }
    }

    bool filled_{false};
    std::vector<Value> printers_;
};

}  // namespace

Value make_default_printer(Interpreter& in) {
    ui::PrinterInfo info = ui::make_virtual_printer()->info();
    if (FormSupport::system_printing(in)) {
        info = ui::PrinterInfo{ui::system_default_printer(), {}, {}};
        for (const auto& known : ui::system_printers()) {
            if (known.name == info.name) {
                info = known;
            }
        }
    }
    return make_printer_object(in, info);
}

std::shared_ptr<NativeObject> make_printers_collection() {
    return std::make_shared<PrintersCollection>();
}

namespace {

// The host window a dialog belongs to: the focused form, else the first.
ui::WindowId dialog_owner(Interpreter& in, FormRuntime& state) {
    static_cast<void>(in);
    if (const auto form = FormSupport::focus_path(state).root()) {
        if (const ControlObject* object = control_of(*form)) {
            return object->window;
        }
    }
    for (const auto& weak : state.loaded) {
        if (const auto form = weak.lock()) {
            if (const ControlObject* object = control_of(*form)) {
                return object->window;
            }
        }
    }
    return ui::kNoWindow;
}

}  // namespace

bool Interpreter::parse_sendkeys_statement(const std::size_t offset) {
    skip_horizontal_whitespace();
    auto keys = parse_expression();
    if (!keys.has_value()) {
        return false;
    }
    skip_horizontal_whitespace();
    bool wait = false;
    if (consume(',')) {
        skip_horizontal_whitespace();
        auto flag = parse_expression();
        if (!flag.has_value()) {
            return false;
        }
        wait = std::holds_alternative<bool>(*flag)
                   ? std::get<bool>(*flag)
                   : (is_number(*flag) && as_double(*flag) != 0.0);
    }
    if (!execute_) {
        return true;
    }
    const auto* text = std::get_if<std::string>(&*keys);
    if (text == nullptr) {
        set_error("WFC0073", "Type mismatch", offset);
        return false;
    }
    std::vector<FormSupport::Keystroke> strokes;
    if (!FormSupport::parse_sendkeys(*text, strokes)) {
        static_cast<void>(
            raise_runtime(5, "Invalid procedure call or argument", offset));
        return false;
    }
    if (!forms_ && ui_mode_ != "win32") {
        return true;  // no forms: nothing receives the keys
    }
    if (!FormSupport::send_keys(*this, strokes)) {
        return false;
    }
    if (wait) {
        return pump_forms();
    }
    return true;
}

std::optional<long> Interpreter::ui_message_box(const std::string& text,
                                                const std::string& title,
                                                const long style) {
    if ((ui_mode_ != "win32" && ui_mode_ != "text") || !ui_script_.empty()) {
        return std::nullopt;
    }
    auto& state = FormSupport::runtime(*this);
    if (state.headless != nullptr) {
        return std::nullopt;
    }
    const auto found = app_properties_.find("title");
    return state.host->message_box(
        dialog_owner(*this, state), text,
        !title.empty() ? title
                       : (found != app_properties_.end() ? found->second
                                                         : std::string{"WFC"}),
        style);
}

std::optional<std::string> Interpreter::ui_input_box(const std::string& prompt,
                                                     const std::string& title,
                                                     const std::string& initial,
                                                     bool& handled) {
    handled = false;
    if ((ui_mode_ != "win32" && ui_mode_ != "text") || !ui_script_.empty()) {
        return std::nullopt;
    }
    auto& state = FormSupport::runtime(*this);
    if (state.headless != nullptr) {
        return std::nullopt;
    }
    const auto found = app_properties_.find("title");
    bool supported = false;
    auto answer = state.host->input_box(
        dialog_owner(*this, state), prompt,
        !title.empty() ? title
                       : (found != app_properties_.end() ? found->second
                                                         : std::string{"WFC"}),
        initial, supported);
    handled = supported;
    return answer;
}

std::optional<std::string> Interpreter::form_dialog_answer(
    const std::string& kind) {
    if (!forms_ || forms_->answers.empty() ||
        forms_->answers.front().first != kind) {
        return std::nullopt;
    }
    std::string text = std::move(forms_->answers.front().second);
    forms_->answers.pop_front();
    return text;
}

InstanceData* Interpreter::implicit_form_surface() {
    auto* const instance = current_instance();
    if (instance == nullptr || instance->native == nullptr ||
        instance->class_name == "wfcnative") {
        return nullptr;
    }
    const ControlObject* object = control_of(*instance);
    return object != nullptr && object->is_form ? instance : nullptr;
}

bool Interpreter::form_print(InstanceData& surface, const std::string& text,
                             const bool newline) {
    ControlObject* object = control_of(surface);
    if (object == nullptr || !FormSupport::is_surface(*object)) {
        static_cast<void>(raise_runtime(
            438, "Object doesn't support this property or method", offset_));
        return false;
    }
    return FormSupport::surface_print(*this, *object, text, newline);
}

bool Interpreter::parse_graphics_point(double& x, double& y) {
    skip_horizontal_whitespace();
    if (!consume('(')) {
        set_error("WFC0005", "expected '('", offset_);
        return false;
    }
    const auto read = [&](double& out) {
        skip_horizontal_whitespace();
        auto value = parse_expression();
        if (!value.has_value()) {
            return false;
        }
        if (!resolve_default_value(*value, offset_)) {
            return false;
        }
        if (!execute_) {
            out = 0.0;
            return true;
        }
        if (!is_number(*value)) {
            set_error("WFC0073", "Type mismatch", offset_);
            return false;
        }
        out = as_double(*value);
        return true;
    };
    if (!read(x)) {
        return false;
    }
    skip_horizontal_whitespace();
    if (!consume(',')) {
        set_error("WFC0005", "expected ','", offset_);
        return false;
    }
    if (!read(y)) {
        return false;
    }
    skip_horizontal_whitespace();
    if (!consume(')')) {
        set_error("WFC0005", "expected closing parenthesis", offset_);
        return false;
    }
    return true;
}

bool Interpreter::parse_surface_statement(InstanceData& surface_instance,
                                          const std::string& keyword,
                                          const std::size_t offset) {
    ControlObject* surface = control_of(surface_instance);
    if (surface == nullptr || !FormSupport::is_surface(*surface)) {
        static_cast<void>(raise_runtime(
            438, "Object doesn't support this property or method", offset));
        return false;
    }
    const auto keep = surface_instance.shared_from_this();
    skip_horizontal_whitespace();
    const auto numeric = [&](double& out, const bool required) {
        skip_horizontal_whitespace();
        if (!required && (at_statement_end() || current() == ',')) {
            return true;  // omitted
        }
        auto value = parse_expression();
        if (!value.has_value() || !resolve_default_value(*value, offset_)) {
            return false;
        }
        if (!execute_) {
            return true;
        }
        if (!is_number(*value)) {
            set_error("WFC0073", "Type mismatch", offset_);
            return false;
        }
        out = as_double(*value);
        return true;
    };
    double current_x = FormSupport::number_of(*surface, "currentx");
    double current_y = FormSupport::number_of(*surface, "currenty");
    if (keyword == "cls") {
        if (!execute_) {
            return true;
        }
        std::vector<CallArgument> none;
        Value ignored;
        NativeFailure failure;
        return FormSupport::surface_method(*this, *surface, "cls", none,
                                           ignored, failure);
    }
    if (keyword == "scale") {
        if (at_statement_end()) {
            if (execute_) {
                surface->values["scalemode"] = Value{Int16{1}};
                surface->values["scaleleft"] = Value{0.0F};
                surface->values["scaletop"] = Value{0.0F};
                return FormSupport::notify_ambient_of(*this, *surface,
                                                      "ScaleUnits");
            }
            return true;
        }
        double x1 = 0.0;
        double y1 = 0.0;
        double x2 = 0.0;
        double y2 = 0.0;
        if (!parse_graphics_point(x1, y1)) {
            return false;
        }
        skip_horizontal_whitespace();
        if (!consume('-')) {
            set_error("WFC0005", "expected '-'", offset_);
            return false;
        }
        if (!parse_graphics_point(x2, y2)) {
            return false;
        }
        if (execute_) {
            if (x2 == x1 || y2 == y1) {
                static_cast<void>(
                    raise_runtime(380, "Invalid property value", offset));
                return false;
            }
            surface->values["scalemode"] = Value{Int16{0}};
            surface->values["scaleleft"] = Value{static_cast<float>(x1)};
            surface->values["scaletop"] = Value{static_cast<float>(y1)};
            surface->values["scalewidth"] = Value{static_cast<float>(x2 - x1)};
            surface->values["scaleheight"] = Value{static_cast<float>(y2 - y1)};
            return FormSupport::notify_ambient_of(*this, *surface,
                                                  "ScaleUnits");
        }
        return true;
    }
    if (keyword == "pset") {
        const bool step = consume_keyword("step");
        double x = 0.0;
        double y = 0.0;
        if (!parse_graphics_point(x, y)) {
            return false;
        }
        double color = FormSupport::number_of(*surface, "forecolor");
        skip_horizontal_whitespace();
        if (consume(',') && !numeric(color, false)) {
            return false;
        }
        if (!execute_) {
            return true;
        }
        if (step) {
            x += current_x;
            y += current_y;
        }
        ui::DrawOp operation = FormSupport::base_op(*surface, "pset");
        operation.x1 = FormSupport::to_twips_x(*surface, x);
        operation.y1 = FormSupport::to_twips_y(*surface, y);
        operation.color = FormSupport::resolve_color(static_cast<long>(color));
        FormSupport::program_draw(*this, *surface, operation);
        surface->values["currentx"] = Value{static_cast<float>(x)};
        surface->values["currenty"] = Value{static_cast<float>(y)};
        return true;
    }
    if (keyword == "line") {
        bool step_start = consume_keyword("step");
        double x1 = current_x;
        double y1 = current_y;
        skip_horizontal_whitespace();
        if (!at_end() && current() == '(') {
            if (!parse_graphics_point(x1, y1)) {
                return false;
            }
            if (step_start) {
                x1 += current_x;
                y1 += current_y;
            }
        }
        skip_horizontal_whitespace();
        if (!consume('-')) {
            set_error("WFC0005", "expected '-'", offset_);
            return false;
        }
        skip_horizontal_whitespace();
        const bool step_end = consume_keyword("step");
        double x2 = 0.0;
        double y2 = 0.0;
        if (!parse_graphics_point(x2, y2)) {
            return false;
        }
        if (step_end) {
            x2 += x1;
            y2 += y1;
        }
        double color = FormSupport::number_of(*surface, "forecolor");
        bool box = false;
        bool filled = false;
        skip_horizontal_whitespace();
        if (consume(',')) {
            if (!numeric(color, false)) {
                return false;
            }
            skip_horizontal_whitespace();
            if (consume(',')) {
                skip_horizontal_whitespace();
                const auto style = parse_identifier(nullptr);
                if (!style.has_value() || (*style != "b" && *style != "bf")) {
                    set_error("WFC0011", "expected B or BF", offset_);
                    return false;
                }
                box = true;
                filled = *style == "bf";
            }
        }
        if (!execute_) {
            return true;
        }
        ui::DrawOp operation = FormSupport::base_op(*surface, "line");
        operation.x1 = FormSupport::to_twips_x(*surface, x1);
        operation.y1 = FormSupport::to_twips_y(*surface, y1);
        operation.x2 = FormSupport::to_twips_x(*surface, x2);
        operation.y2 = FormSupport::to_twips_y(*surface, y2);
        operation.color = FormSupport::resolve_color(static_cast<long>(color));
        operation.box = box;
        operation.filled = filled;
        FormSupport::program_draw(*this, *surface, operation);
        surface->values["currentx"] = Value{static_cast<float>(x2)};
        surface->values["currenty"] = Value{static_cast<float>(y2)};
        return true;
    }
    if (keyword == "circle") {
        const bool step = consume_keyword("step");
        double x = 0.0;
        double y = 0.0;
        if (!parse_graphics_point(x, y)) {
            return false;
        }
        if (step) {
            x += current_x;
            y += current_y;
        }
        skip_horizontal_whitespace();
        if (!consume(',')) {
            set_error("WFC0005", "expected ','", offset_);
            return false;
        }
        double radius = 0.0;
        if (!numeric(radius, true)) {
            return false;
        }
        double color = FormSupport::number_of(*surface, "forecolor");
        double start = 0.0;
        double end = 0.0;
        double aspect = 1.0;
        bool has_start = false;
        bool has_end = false;
        skip_horizontal_whitespace();
        if (consume(',')) {
            if (!numeric(color, false)) {
                return false;
            }
            skip_horizontal_whitespace();
            if (consume(',')) {
                skip_horizontal_whitespace();
                has_start = !(at_statement_end() || current() == ',');
                if (!numeric(start, false)) {
                    return false;
                }
                skip_horizontal_whitespace();
                if (consume(',')) {
                    skip_horizontal_whitespace();
                    has_end = !(at_statement_end() || current() == ',');
                    if (!numeric(end, false)) {
                        return false;
                    }
                    skip_horizontal_whitespace();
                    if (consume(',') && !numeric(aspect, false)) {
                        return false;
                    }
                }
            }
        }
        if (!execute_) {
            return true;
        }
        if (radius < 0.0) {
            static_cast<void>(
                raise_runtime(5, "Invalid procedure call or argument", offset));
            return false;
        }
        ui::DrawOp operation = FormSupport::base_op(*surface, "circle");
        operation.x1 = FormSupport::to_twips_x(*surface, x);
        operation.y1 = FormSupport::to_twips_y(*surface, y);
        const auto scale = FormSupport::scale_of(*surface);
        operation.radius =
            radius * FormSupport::client_width(*surface) / scale.width;
        operation.color = FormSupport::resolve_color(static_cast<long>(color));
        operation.arc = has_start || has_end;
        operation.start = start;
        operation.end = end;
        operation.aspect = aspect;
        FormSupport::program_draw(*this, *surface, operation);
        surface->values["currentx"] = Value{static_cast<float>(x)};
        surface->values["currenty"] = Value{static_cast<float>(y)};
        return true;
    }
    static_cast<void>(keep);
    set_error("WFC0010", "expected statement", offset);
    return false;
}

bool Interpreter::pump_forms() {
    if (!forms_ || !execute_) {
        return true;
    }
    if (!ocx_poll_sockets(*this)) {
        return false;
    }
    for (;;) {
        FormSupport::flush_repaints(*this);
        if (!FormSupport::flush_shows(*this)) {
            return false;
        }
        if (const auto event = forms_->host->next_event(false)) {
            if (!FormSupport::dispatch(*this, *event)) {
                return false;
            }
        } else if (!FormSupport::deliver_pending_key(*this)) {
            break;
        }
    }
    return true;
}

bool Interpreter::run_forms_at_exit() {
    if (!startup_form_.empty() && !forms_) {
        const auto variable = find_variable(lower_text(startup_form_));
        if (variable.value != nullptr) {
            if (const auto* holder =
                    std::get_if<ObjectInstance>(variable.value)) {
                if (!FormSupport::show(*this, *holder->data, offset_)) {
                    return false;
                }
            }
        }
    }
    if (!forms_) {
        return true;
    }
    if (end_requested_ && !forms_->ended) {
        return true;  // End in the main program: nothing is unloaded
    }
    return FormSupport::run_loop(*this);
}

// The order matters: the control libraries share ocx_support.inc, and the
// dispatch comes last.
// clang-format off
// The library's header defines helpers that not every user of it calls, and
// binds references to entries of static tables that GCC 13 takes for
// temporaries (GCC bug 107532).
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#if __GNUC__ >= 13
#pragma GCC diagnostic ignored "-Wdangling-reference"
#endif
#endif
#include <wfc/mscomctl/mscomctl.inc>
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
#include "ocx_support.inc"
#include <wfc/comdlg32/comdlg32.inc>
#include <wfc/mswinsck/mswinsck.inc>
#include <wfc/mscomctl2/mscomctl2.inc>
#include "ocx_dispatch.inc"
#include "control_site.inc"
// clang-format on

}  // namespace wfc::detail
