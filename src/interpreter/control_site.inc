// A UserControl in a container of another program (control_site.hpp). Part of
// forms.cpp, whose FormSupport it uses.

// The PropertyBag such a control gets: it reads from the container when the
// program asks, since a container does not list what it has.
class StoredProperties final : public NativeObject {
public:
    explicit StoredProperties(PropertyStore& store) : store_(&store) {}
    // The container's bag is gone; the program may have kept this object.
    void close() { store_ = nullptr; }

    [[nodiscard]] std::string type_name() const override {
        return "PropertyBag";
    }
    [[nodiscard]] bool has_member(const std::string& member) const override {
        return member == "readproperty" || member == "writeproperty";
    }
    [[nodiscard]] bool get(Interpreter& in, const std::string& member,
                           std::vector<CallArgument>& arguments, Value& result,
                           NativeFailure& failure) override {
        if (!has_member(member)) {
            return false;
        }
        const bool writes = member == "writeproperty";
        if (store_ == nullptr || arguments.size() < (writes ? 2U : 1U) ||
            arguments.size() > (writes ? 3U : 2U)) {
            failure = NativeFailure{store_ == nullptr ? 5 : 450,
                                    store_ == nullptr
                                        ? "Invalid procedure call or argument"
                                        : "Wrong number of arguments or "
                                          "invalid property assignment"};
            return true;
        }
        const std::string name = FormSupport::render_value(arguments[0].value);
        const auto given = [&](const std::size_t at) -> const Value* {
            return arguments.size() > at && !arguments[at].omitted
                       ? &arguments[at].value
                       : nullptr;
        };
        result = Value{Empty{}};
        if (!writes) {
            if (!store_->read(name, result)) {
                const Value* fallback = given(1U);
                result = fallback != nullptr ? *fallback : Value{Empty{}};
            }
            return true;
        }
        const Value& value = arguments[1].value;
        const Value* fallback = given(2U);
        if (fallback != nullptr && same(in, value, *fallback)) {
            return true;
        }
        if (!store_->write(name, value)) {
            failure = NativeFailure{5, "Invalid procedure call or argument"};
        }
        return true;
    }
    [[nodiscard]] bool put(Interpreter& /*in*/, const std::string& /*member*/,
                           std::vector<CallArgument>& /*arguments*/,
                           const Value& /*value*/,
                           NativeFailure& /*failure*/) override {
        return false;
    }

private:
    // Whether the value is the default one, which is not saved.
    [[nodiscard]] static bool same(Interpreter& /*in*/, const Value& value,
                                   const Value& fallback) {
        const bool text = std::holds_alternative<std::string>(value);
        if (text != std::holds_alternative<std::string>(fallback) ||
            std::holds_alternative<ObjectInstance>(value) ||
            std::holds_alternative<ObjectInstance>(fallback)) {
            return false;
        }
        if (text) {
            return std::get<std::string>(value) ==
                   std::get<std::string>(fallback);
        }
        const auto number = [](const Value& item) -> std::optional<double> {
            if (const auto* flag = std::get_if<bool>(&item)) {
                return *flag ? -1.0 : 0.0;
            }
            return is_number(item) ? std::optional<double>{as_double(item)}
                                   : std::nullopt;
        };
        const auto left = number(value);
        const auto right = number(fallback);
        return left.has_value() && right.has_value() && *left == *right;
    }

    PropertyStore* store_;
};

namespace {

// What `create` makes.
struct ControlParts {
    ControlObject* form{};  // the site
    ControlObject* extender{};
    ControlObject* control{};  // the UserControl itself
};

}  // namespace

struct ControlSiteSupport {
    // The parts of a control made by `create`; none for anything else.
    [[nodiscard]] static std::optional<ControlParts> parts_of(
        Interpreter& in, const InstanceData& uc) {
        auto& sites = FormSupport::runtime(in).sites;
        const auto found = sites.find(&uc);
        if (found == sites.end()) {
            return std::nullopt;
        }
        ControlParts parts;
        parts.form = control_of(*found->second.form);
        parts.control = dynamic_cast<ControlObject*>(uc.native.get());
        parts.extender = parts.control != nullptr
                             ? control_of(parts.control->extender)
                             : nullptr;
        return parts.form != nullptr && parts.extender != nullptr
                   ? std::optional<ControlParts>{parts}
                   : std::nullopt;
    }

    [[nodiscard]] static bool create(Interpreter& in, const std::string& name,
                                     ControlEvents& events, Value& result) {
        auto& state = FormSupport::runtime(in);
        if (state.control_events == nullptr) {
            state.control_events = &events;
            state.host->set_guest(ui::GuestCalls{
                [&events] { events.events_wait(); },
                [&in](const ui::WindowId form, const ui::WindowId source,
                      const bool inside) {
                    focus_moved(in, form, source, inside);
                }});
        }
        auto made = in.instantiate_class(lower_text(kSiteFormPrefix + name),
                                         in.offset_);
        if (!made.has_value()) {
            return false;
        }
        const auto form = std::get<ObjectInstance>(*made).data;
        ControlObject* site = control_of(*form);
        ControlObject* extender =
            site != nullptr ? FormSupport::control_named(*form, "control1", -1)
                            : nullptr;
        if (extender == nullptr) {
            static_cast<void>(in.raise_runtime(
                429, "ActiveX component can't create object", in.offset_));
            return false;
        }
        site->loaded = true;  // its windows are made here
        const auto uc = FormSupport::make_hosted(in, *form, *extender);
        if (uc == nullptr) {
            return false;
        }
        ControlObject* control = control_of(*uc);
        site->window = state.host->create_window("Form", ui::kNoWindow);
        FormSupport::bind(in, *site);
        FormSupport::mirror_all(in, *site);
        state.sites[uc.get()] = ControlSite{form};
        if (!FormSupport::create_windows(in, *uc, *control, site->window)) {
            return false;
        }
        extender->window = control->window;
        FormSupport::mirror_all(in, *extender);
        FormSupport::mark_dirty(in, uc, *control);  // labels and the like
        result = extender->inner;
        return true;
    }

    // InitProperties, or ReadProperties with what the container kept.
    [[nodiscard]] static bool start(Interpreter& in, const InstanceData& uc,
                                    PropertyStore* const store) {
        const auto parts = parts_of(in, uc);
        if (!parts) {
            return true;
        }
        const bool ready =
            store == nullptr
                ? FormSupport::raise_hosted(in, *parts->extender,
                                            "initproperties")
                : with_bag(in, *parts->extender, *store, "readproperties");
        parts->extender->events_live = true;
        return ready;
    }

    [[nodiscard]] static bool save(Interpreter& in, const InstanceData& uc,
                                   PropertyStore& store) {
        const auto parts = parts_of(in, uc);
        return !parts ||
               with_bag(in, *parts->extender, store, "writeproperties");
    }

    // The size the control has on its container, in twips; its first one
    // raises Resize even when it was designed with that size.
    [[nodiscard]] static bool size(Interpreter& in, const InstanceData& uc,
                                   const double width, const double height) {
        const auto parts = parts_of(in, uc);
        if (!parts) {
            return true;
        }
        auto& values = parts->extender->values;
        values["width"] = Value{static_cast<float>(width)};
        values["height"] = Value{static_cast<float>(height)};
        FormSupport::mirror_all(in, *parts->extender);
        return FormSupport::first_resize(in, *parts->extender);
    }

    // Show comes with the events that wait, Hide at once.
    [[nodiscard]] static bool show(Interpreter& in, const InstanceData& uc,
                                   const bool visible) {
        const auto parts = parts_of(in, uc);
        if (!parts) {
            return true;
        }
        parts->form->shown = visible;
        ControlObject& extender = *parts->extender;
        if (visible) {
            parts->form->activated = true;
            extender.events_live = true;
            if (!extender.control_shown) {
                FormSupport::runtime(in).pending_shows.push_back(extender.self);
                FormSupport::runtime(in).host->something_waits();
            }
            return true;
        }
        if (!extender.control_shown) {
            return true;
        }
        extender.control_shown = false;
        return FormSupport::raise_hosted(in, extender, "hide");
    }

    // The container's values; `changed` names the one that is new (none: the
    // control is not told; "": several).
    [[nodiscard]] static bool ambient(
        Interpreter& in, const InstanceData& uc, const AmbientProperties& given,
        const std::optional<std::string>& changed) {
        const auto parts = parts_of(in, uc);
        if (!parts) {
            return true;
        }
        parts->extender->user_mode = given.user_mode;
        parts->extender->display_name = given.display_name;
        auto& values = parts->form->values;
        const auto color = [&values](const char* key,
                                     const std::optional<std::int32_t>& value) {
            if (value) {
                values[key] = Value{static_cast<Integer>(*value)};
            }
        };
        color("backcolor", given.back_color);
        color("forecolor", given.fore_color);
        return !changed.has_value() ||
               FormSupport::notify_host(in, *parts->extender, *changed);
    }

    // The control takes the keyboard focus: its first tab stop.
    static void take_focus(Interpreter& in, const InstanceData& uc) {
        const auto parts = parts_of(in, uc);
        if (!parts) {
            return;
        }
        auto& state = FormSupport::runtime(in);
        if (const auto path = FormSupport::focus_path(state);
            path.leaf != nullptr && path.root() == state.sites.at(&uc).form) {
            return;  // it has the focus already
        }
        const ControlObject* leaf = FormSupport::focus_leaf(parts->extender);
        if (leaf != nullptr && leaf->window != ui::kNoWindow) {
            FormSupport::runtime(in).host->set_focus(leaf->window);
        }
    }

    [[nodiscard]] static bool tab(Interpreter& in, const InstanceData& uc,
                                  const bool forward) {
        const auto path = FormSupport::focus_path(FormSupport::runtime(in));
        const ControlObject* from = path.leaf;
        for (std::size_t level = path.hosts.size(); from != nullptr;) {
            const auto form = from->form.lock();
            if (form == nullptr) {
                return false;
            }
            const auto stops = FormSupport::tab_sequence(*form);
            if (stops.empty()) {
                return false;
            }
            if (from != (forward ? stops.back() : stops.front())) {
                return FormSupport::move_focus(in, *form, from, forward);
            }
            if (form.get() == &uc || level == 0U) {
                return false;
            }
            from = path.hosts[--level];
        }
        return false;
    }

    // The windows told that the focus came or went.
    static void focus_moved(Interpreter& in, const ui::WindowId window,
                            const ui::WindowId source, const bool inside) {
        auto& state = FormSupport::runtime(in);
        for (const auto& [uc, site] : state.sites) {
            const ControlObject* form = control_of(*site.form);
            if (form != nullptr && form->window == window) {
                state.focus_moves.push_back(FocusMove{uc, source, inside});
                state.host->something_waits();
                state.control_events->focus_moved(*uc, inside);
                return;
            }
        }
    }

    // EnterFocus and ExitFocus, with GotFocus and LostFocus inside.
    [[nodiscard]] static bool flush_focus(Interpreter& in) {
        auto& state = FormSupport::runtime(in);
        while (!state.focus_moves.empty()) {
            const auto [uc, source, inside] = state.focus_moves.front();
            state.focus_moves.erase(state.focus_moves.begin());
            const auto parts = parts_of(in, *uc);
            if (!parts) {
                continue;
            }
            auto& site = state.sites[uc];
            if (site.focused == inside) {
                continue;
            }
            site.focused = inside;
            FormSupport::FocusPath path;
            if (const auto at = state.bindings.find(source);
                at != state.bindings.end()) {
                if (const auto form = at->second.form.lock()) {
                    path = FormSupport::path_to(FormSupport::control_named(
                        *form, at->second.control, at->second.index));
                }
            }
            if (path.leaf == nullptr || path.root() != site.form) {
                path = FormSupport::path_to(
                    FormSupport::focus_leaf(parts->extender));
            }
            if (path.leaf == nullptr) {
                continue;
            }
            const bool done =
                inside ? FormSupport::enter_focus(in, path, 0) &&
                             FormSupport::got_focus(in, path, 0, in.offset_)
                       : FormSupport::leave_focus(in, path, 0, in.offset_);
            if (!done) {
                return false;
            }
        }
        return true;
    }

    // What waits: repaints, Shows, and the events of the windows.
    [[nodiscard]] static bool drain(Interpreter& in) {
        auto& state = FormSupport::runtime(in);
        if (!ocx_poll_sockets(in)) {
            return false;
        }
        for (;;) {
            FormSupport::flush_repaints(in);
            if (!FormSupport::flush_shows(in)) {
                return false;
            }
            if (const auto event = state.host->queued_event()) {
                if (!FormSupport::dispatch(in, *event)) {
                    return false;
                }
            } else if (!state.focus_moves.empty()) {
                if (!flush_focus(in)) {
                    return false;
                }
            } else if (!FormSupport::deliver_pending_key(in)) {
                return true;
            }
        }
    }

    [[nodiscard]] static bool paint(Interpreter& in, const InstanceData& uc) {
        const auto parts = parts_of(in, uc);
        const auto form = parts ? parts->control->form.lock() : nullptr;
        if (form == nullptr) {
            return true;
        }
        auto& host = *FormSupport::runtime(in).host;
        static_cast<void>(host.take_paint(parts->control->window));
        if (!FormSupport::paint_now(in, *form, *parts->control, true)) {
            return false;
        }
        std::vector<std::shared_ptr<InstanceData>> boxes;
        FormSupport::for_each_control(*form, [&](ControlObject& object) {
            if (FormSupport::wants_paint(in, object)) {
                boxes.push_back(object.self.lock());
            }
        });
        for (const auto& box : boxes) {
            ControlObject* object = box != nullptr ? control_of(*box) : nullptr;
            if (object == nullptr || object->window == ui::kNoWindow) {
                continue;
            }
            static_cast<void>(host.take_paint(object->window));
            if (!FormSupport::paint_now(in, *form, *object, true)) {
                return false;
            }
        }
        return true;
    }

    // The window of the control, or of the site around it.
    [[nodiscard]] static std::intptr_t window(Interpreter& in,
                                              const InstanceData& uc,
                                              const bool inner) {
        const auto parts = parts_of(in, uc);
        return parts ? FormSupport::runtime(in).host->native_handle(
                           inner ? parts->control->window : parts->form->window)
                     : 0;
    }

    [[nodiscard]] static std::pair<double, double> size_of(
        Interpreter& in, const InstanceData& uc) {
        const auto parts = parts_of(in, uc);
        return parts
                   ? std::pair{FormSupport::number_of(*parts->control, "width"),
                               FormSupport::number_of(*parts->control,
                                                      "height")}
                   : std::pair{0.0, 0.0};
    }

    // The control leaves its container for good: Terminate.
    static void release(Interpreter& in, const InstanceData& uc) {
        const auto parts = parts_of(in, uc);
        if (!parts) {
            return;
        }
        auto& state = FormSupport::runtime(in);
        const auto form = state.sites[&uc].form;
        parts->extender->events_live = false;
        const ui::WindowId window = parts->form->window;
        FormSupport::release_user_control(in, *parts->extender);
        std::erase_if(state.focus_moves,
                      [&](const auto& move) { return move.control == &uc; });
        state.sites.erase(&uc);
        state.bindings.erase(window);
        parts->form->loaded = false;
        parts->form->window = ui::kNoWindow;
        parts->extender->window = ui::kNoWindow;
        state.host->destroy_window(window);
    }

private:
    [[nodiscard]] static bool with_bag(Interpreter& in,
                                       const ControlObject& extender,
                                       PropertyStore& store,
                                       const std::string& event) {
        const auto uc = FormSupport::hosted_instance(extender);
        if (uc == nullptr) {
            return true;
        }
        const auto properties = std::make_shared<StoredProperties>(store);
        auto data = std::make_shared<InstanceData>();
        data->class_name = "wfcnative";
        data->native = properties;
        std::vector<Value> arguments{Value{ObjectInstance{std::move(data)}}};
        const bool done =
            FormSupport::raise(in, *uc, "", -1, event, arguments, in.offset_);
        properties->close();
        return done;
    }
};

bool create_control(Interpreter& in, const std::string& name,
                    ControlEvents& events, Value& control) {
    return ControlSiteSupport::create(in, name, events, control);
}
bool start_control(Interpreter& in, const InstanceData& control,
                   PropertyStore* const store) {
    return ControlSiteSupport::start(in, control, store);
}
bool save_control(Interpreter& in, const InstanceData& control,
                  PropertyStore& store) {
    return ControlSiteSupport::save(in, control, store);
}
bool size_control(Interpreter& in, const InstanceData& control,
                  const double width, const double height) {
    return ControlSiteSupport::size(in, control, width, height);
}
bool show_control(Interpreter& in, const InstanceData& control,
                  const bool visible) {
    return ControlSiteSupport::show(in, control, visible);
}
bool change_ambient(Interpreter& in, const InstanceData& control,
                    const AmbientProperties& given,
                    const std::optional<std::string>& changed) {
    return ControlSiteSupport::ambient(in, control, given, changed);
}
bool tab_in_control(Interpreter& in, const InstanceData& control,
                    const bool forward) {
    return ControlSiteSupport::tab(in, control, forward);
}
void focus_user_control(Interpreter& in, const InstanceData& control) {
    ControlSiteSupport::take_focus(in, control);
}
bool drain_controls(Interpreter& in) {
    return ControlSiteSupport::drain(in);
}
bool paint_control(Interpreter& in, const InstanceData& control) {
    return ControlSiteSupport::paint(in, control);
}
std::intptr_t control_window(Interpreter& in, const InstanceData& control,
                             const bool inner) {
    return ControlSiteSupport::window(in, control, inner);
}
std::pair<double, double> control_size(Interpreter& in,
                                       const InstanceData& control) {
    return ControlSiteSupport::size_of(in, control);
}
void release_control(Interpreter& in, const InstanceData& control) {
    ControlSiteSupport::release(in, control);
}
