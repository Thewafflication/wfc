// Runtime state behind forms and intrinsic controls (REQ-0289): the UI host,
// the window-to-object bindings, and the scripted input of the headless host.
// Internal to the WFC evaluator; not part of the public API.

#ifndef WFC_INTERPRETER_FORMS_HPP
#define WFC_INTERPRETER_FORMS_HPP

#include <deque>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "../ui/headless_host.hpp"
#include "../ui/text_host.hpp"
#include "control_site.hpp"
#include "interpreter.hpp"

namespace wfc::detail {

// A StdFont that belongs to no control (`New StdFont`, `Font.Clone`).
[[nodiscard]] Value make_standalone_font();

// Which form, and which control of it, a host window stands for.
struct WindowBinding {
    std::weak_ptr<InstanceData> form;
    std::string control;  // lower-cased; empty for the form itself
    long index{-1};       // control-array index, or -1
};

// A SendKeys keystroke waiting to be delivered to whatever has the focus.
struct PendingKey {
    long code{0};
    long shift{0};
    long ascii{0};
};

// A UserControl in a container of another program (control_site.hpp): the form
// that stands for the container.
struct ControlSite {
    std::shared_ptr<InstanceData> form;
    bool focused{false};
};

// The focus came to a window of such a control, or left the control from it.
struct FocusMove {
    const InstanceData* control{};
    ui::WindowId window{ui::kNoWindow};
    bool inside{};
};

struct FormRuntime {
    std::unique_ptr<ui::UiHost> host;
    ui::HeadlessHost* headless{nullptr};
    std::unordered_map<ui::WindowId, WindowBinding> bindings;
    // Forms in the order they were loaded.
    std::vector<std::weak_ptr<InstanceData>> loaded;
    std::vector<std::string> script;
    std::size_t script_next{0};
    bool script_loaded{false};
    // What KeyPress left of a scripted keystroke, for the ScriptType after it.
    std::optional<long> script_typed;
    // `--exit-after <ms>` with a real host: the host's exit wake-up armed, and
    // whether it has fired.
    bool exit_armed{false};
    bool exit_requested{false};
    // `End` ran: no more events are delivered and no forms are unloaded.
    bool ended{false};
    // Where the mouse event that runs happened, in twips of the control.
    std::array<double, 2> mouse_at{};
    // The control being dragged with `Drag vbBeginDrag`, if any.
    ui::WindowId drag_source{ui::kNoWindow};
    std::deque<PendingKey> keys;
    // OLE drag and drop (REQ-0114): what the host calls, the data under the
    // pointer while a handler of the target runs, and the DataObjects of the
    // target and of the drag this program started.
    std::unique_ptr<ui::OleDragSite> ole_site;
    ui::OleReader* ole_reader{nullptr};
    Value ole_target{Nothing{}};
    Value ole_source{Nothing{}};
    WindowBinding ole_from;
    bool ole_failed{false};   // a handler of a drag failed
    bool ole_to_self{false};  // dropped on the text box it came from
    // Surfaces whose lightweight controls changed: repainted once, when the
    // program next returns to the event loop, instead of per assignment.
    std::vector<std::pair<std::weak_ptr<InstanceData>, ui::WindowId>> dirty;
    // Answers the script queued for MsgBox / InputBox: (kind, text).
    std::deque<std::pair<std::string, std::string>> answers;
    // The forms shown with `Show vbModal` whose loop is running, the
    // innermost last: input to any other form is ignored, as in VB6.
    std::vector<const InstanceData*> modal;
    // PopupMenu runs, up to the end of the chosen item's Click: another one
    // meanwhile does nothing, as in VB6.
    bool popup_open{false};
    int in_menu{0};  // handlers that run while a menu is open: likewise
    // The menus whose Click runs because they open (REQ-0127): their items
    // cannot be shown, hidden, loaded or unloaded meanwhile.
    std::vector<WindowBinding> opening;
    bool menu_failed{false};  // a handler that ran while a menu was open
    // The active form, and the forms in the order they were last activated
    // (the most recent last): hiding or unloading the active form activates
    // the most recent other form that is shown.
    std::weak_ptr<InstanceData> active;
    std::vector<std::weak_ptr<InstanceData>> activations;
    // The active child of the MDI form: the MDI form stays active while its
    // children activate among themselves (REQ-0110).
    std::weak_ptr<InstanceData> active_child;
    // Hosts of UserControls that became visible: Show is raised when the
    // program next returns to the event loop (REQ-0294).
    std::vector<std::weak_ptr<InstanceData>> pending_shows;
    // The controls in containers of other programs, by the UserControl; who
    // hears of them; and where the focus went since the last drain.
    std::map<const InstanceData*, ControlSite> sites;
    ControlEvents* control_events{nullptr};
    std::vector<FocusMove> focus_moves;
};

// Whether the data dragged over the program has `format`, or with `get` that
// data: a string, a picture, a Byte array or (15) the file names.
[[nodiscard]] Value ole_data(Interpreter& in, bool get, long format);

// A hosted UserControl given to a variable of its own class is the control
// itself, not the extender that holds it.
void unwrap_user_control(Value& value, const std::string& class_name);

// An event of an OCX on a form goes to the form (forms.cpp), with the index
// of a control array element; any other object is left alone.
[[nodiscard]] bool raise_hosted_ocx_event(
    Interpreter& in, InstanceData& ocx, const std::string& event,
    const std::vector<std::string>& names,
    const std::vector<CallArgument>& arguments, std::size_t offset);

// An event a UserControl raises goes to the form that holds it (forms.cpp);
// any other object is left alone. False: a handler failed.
[[nodiscard]] bool raise_user_control_event(
    Interpreter& in, InstanceData& uc, const std::string& event,
    const std::vector<CallArgument>& arguments, std::size_t offset);

// A UserControl of the project in a container of another program: created
// (Initialize), started (InitProperties, or ReadProperties from `store`),
// saved, sized (twips), shown, told of ambient values, and released. False: a
// handler failed.
[[nodiscard]] bool create_control(Interpreter& in, const std::string& name,
                                  ControlEvents& events, Value& control);
[[nodiscard]] bool start_control(Interpreter& in, const InstanceData& control,
                                 PropertyStore* store);
[[nodiscard]] bool save_control(Interpreter& in, const InstanceData& control,
                                PropertyStore& store);
[[nodiscard]] bool size_control(Interpreter& in, const InstanceData& control,
                                double width, double height);
[[nodiscard]] bool show_control(Interpreter& in, const InstanceData& control,
                                bool visible);
[[nodiscard]] bool change_ambient(Interpreter& in, const InstanceData& control,
                                  const AmbientProperties& given,
                                  const std::optional<std::string>& changed);
// Moves the focus to the next or previous control inside; false when there is
// none, and the container has its turn.
[[nodiscard]] bool tab_in_control(Interpreter& in, const InstanceData& control,
                                  bool forward);
void focus_user_control(Interpreter& in, const InstanceData& control);
[[nodiscard]] bool drain_controls(Interpreter& in);
// Raises the Paint events of the control and the surfaces in it, for a
// picture of it (IViewObject::Draw).
[[nodiscard]] bool paint_control(Interpreter& in, const InstanceData& control);
// The window of the control (`inner`), or of the site around it.
[[nodiscard]] std::intptr_t control_window(Interpreter& in,
                                           const InstanceData& control,
                                           bool inner);
[[nodiscard]] std::pair<double, double> control_size(
    Interpreter& in, const InstanceData& control);
void release_control(Interpreter& in, const InstanceData& control);

}  // namespace wfc::detail

#endif
