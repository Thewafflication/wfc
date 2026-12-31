// OLE drag and drop inside a program in the drawn host. Drags from and to
// other programs are not there yet.

#include "drawn_host.hpp"
#include "drawn_look.hpp"

namespace wfc::ui {

using namespace drawn;

namespace {

// The data of the program's own drag, for the control it is over.
class OwnData final : public OleReader {
public:
    OwnData(const OleData& data, OleDragSite& site)
        : data_(data), site_(site) {}
    [[nodiscard]] bool has(const long format) override {
        return item(format) != nullptr;
    }
    [[nodiscard]] std::optional<std::string> get(const long format) override {
        const OleItem* const found = item(format);
        if (found == nullptr) {
            return std::nullopt;
        }
        return found->late ? site_.late_data(format) : found->data;
    }

private:
    [[nodiscard]] const OleItem* item(const long format) const {
        for (const OleItem& entry : data_) {
            if (entry.format == format) {
                return &entry;
            }
        }
        return nullptr;
    }
    const OleData& data_;
    OleDragSite& site_;
};

}  // namespace

void DrawnHost::accept_ole_drops(const WindowId window) {
    if (Window* entry = find(window)) {
        entry->ole_target = true;
    }
}

void DrawnHost::set_ole_source(const WindowId window, const bool automatic) {
    if (Window* entry = find(window)) {
        entry->ole_source = automatic;
    }
}

long DrawnHost::ole_drag(const WindowId window, const OleData& data,
                         const long allowed) {
    using Kind = DisplayEvent::Kind;
    const WindowId source_form = form_of(window);
    if (ole_site_ == nullptr || display_ == nullptr ||
        find(source_form) == nullptr || find(source_form)->native == 0) {
        return 0;
    }
    OwnData reader(data, *ole_site_);
    captured_ = kNoWindow;
    dragging_ = kNoWindow;
    WindowId over = kNoWindow;
    long effect = 0;
    long buttons = 1;
    const auto leave = [&] {
        if (over != kNoWindow && find(over) != nullptr) {
            static_cast<void>(ole_site_->drag_over(over, reader, allowed,
                                                   buttons, 0, 0, 0, 1));
        }
        over = kNoWindow;
        effect = 0;
    };
    long result = 0;
    bool done = false;
    while (!done && !ole_site_->failed() && find(source_form) != nullptr) {
        repaint();
        const auto event = display_->next();
        if (!event) {
            display_->wait(50);
            continue;
        }
        if (event->kind == Kind::key && event->code == 27) {
            leave();
            break;
        }
        if (event->kind != Kind::move && event->kind != Kind::release) {
            if (event->kind == Kind::paint || event->kind == Kind::moved ||
                event->kind == Kind::resize) {
                window_event(*event);
            }
            continue;
        }
        // The control under the pointer that takes drops. While a button is
        // held all events name the window it was pressed in.
        WindowId target = kNoWindow;
        double x = 0;
        double y = 0;
        const auto [left, top] = display_->origin(event->window);
        for (auto form = forms_.rbegin();
             form != forms_.rend() && target == kNoWindow; ++form) {
            const Window& shown = *find(*form);
            if (shown.native == 0) {
                continue;
            }
            const auto [form_left, form_top] = display_->origin(shown.native);
            const int at_x = left + event->x - form_left;
            const int at_y = top + event->y - form_top;
            bool inside = false;
            for (const Hit& hit : layout(*form)) {
                if (hit.area.holds(at_x, at_y)) {
                    inside = true;
                    target =
                        find(hit.window)->ole_target ? hit.window : kNoWindow;
                    x = (at_x - hit.inside.left) * 15.0;
                    y = (at_y - hit.inside.top) * 15.0;
                }
            }
            if (inside) {
                break;
            }
        }
        const NativeId native = find(source_form)->native;
        if (event->kind == Kind::release) {
            if (target == over && target != kNoWindow && effect != 0) {
                result = ole_site_->drag_drop(target, reader, allowed, buttons,
                                              event->shift, x, y);
            } else {
                leave();
            }
            done = true;
            continue;
        }
        buttons = event->buttons;
        const int state = target != over ? 0 : 2;
        if (target != over) {
            leave();
            over = target;
        }
        effect = target == kNoWindow
                     ? 0
                     : ole_site_->drag_over(target, reader, allowed, buttons,
                                            event->shift, x, y, state);
        if (ole_site_->give_feedback(effect) && find(source_form) != nullptr) {
            const long shape = effect == 0 ? 12 : 1;
            if (pointers_[native] != shape) {
                pointers_[native] = shape;
                display_->pointer(native, shape);
            }
        }
    }
    if (const Window* form = find(source_form); form != nullptr) {
        pointers_[form->native] = 0;
        display_->pointer(form->native, 0);
    }
    return result;
}

}  // namespace wfc::ui
