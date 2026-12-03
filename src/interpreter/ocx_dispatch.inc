// The entry points of the OCX controls, called from the common control code
// (mscomctl.inc). Included once by forms.cpp after the OCX libraries.

namespace {

// `ShowPrinter` (REQ-0321): the Print dialog, with the program's Printer
// selected. The choice goes back into Copies, FromPage, ToPage, Flags,
// Orientation and hDC; with PrinterDefault (the default) the chosen printer
// becomes the program's `Printer`, with that orientation and number of
// copies (VB6 makes it the system's default printer too; WFC leaves the
// system alone). Without dialogs a scripted `answer printer <name>[,copies[,
// orientation]]` stands for the user.
[[nodiscard]] bool show_printer_dialog(Interpreter& in, ControlObject& self,
                                       NativeFailure& failure) {
    const auto number = [&](const char* name, const long fallback) {
        const auto found = self.values.find(name);
        return found != self.values.end() && is_number(found->second)
                   ? static_cast<long>(as_double(found->second))
                   : fallback;
    };
    ui::PrinterDialogRequest request;
    request.flags = number("flags", 0);
    request.copies = number("copies", 1);
    request.from_page = number("frompage", 0);
    request.to_page = number("topage", 0);
    request.min_page = number("min", 0);
    request.max_page = number("max", 0);
    request.orientation = number("orientation", 1);
    const auto current = in.find_variable("printer");
    ControlObject* program_printer =
        current.value != nullptr ? control_of(*current.value) : nullptr;
    if (program_printer != nullptr && program_printer->printer != nullptr) {
        request.device = program_printer->printer->info().name;
    }
    bool supported = true;
    auto chosen = FormSupport::runtime(in).host->printer_dialog(
        owner_window(self), request, supported);
    if (!supported) {
        const auto answer = FormSupport::dialog_answer(in, "printer");
        if (answer.has_value() && !wfc::comdlg32::answer_cancels(*answer)) {
            ui::PrinterDialogResult scripted;
            scripted.flags = request.flags;
            scripted.copies = request.copies;
            scripted.from_page = request.from_page;
            scripted.to_page = request.to_page;
            scripted.orientation = request.orientation;
            std::stringstream fields(*answer);
            std::string field;
            for (int i = 0; std::getline(fields, field, ','); ++i) {
                if (i == 0) {
                    scripted.device = field;
                } else if (i == 1) {
                    scripted.copies = parse_number(field);
                } else if (i == 2) {
                    scripted.orientation = parse_number(field);
                }
            }
            chosen = scripted;
        }
    }
    if (!chosen.has_value()) {
        if (property_flag(self, "cancelerror")) {
            failure = NativeFailure{wfc::comdlg32::kCancelled,
                                    "Cancel was selected"};
        }
        return true;
    }
    self.values["copies"] = Value{static_cast<Int16>(chosen->copies)};
    self.values["frompage"] = Value{static_cast<Int16>(chosen->from_page)};
    self.values["topage"] = Value{static_cast<Int16>(chosen->to_page)};
    self.values["flags"] = Value{static_cast<Integer>(chosen->flags)};
    self.values["orientation"] = Value{static_cast<Int16>(chosen->orientation)};
    self.values["hdc"] = Value{static_cast<Integer>(chosen->hdc)};
    const auto keep = self.values.find("printerdefault");
    const bool printer_default =
        keep == self.values.end() || !std::holds_alternative<bool>(keep->second) ||
        std::get<bool>(keep->second);
    if (!printer_default || current.value == nullptr) {
        return true;
    }
    for (const auto& info : printer_list(in)) {
        if (lower_text(info.name) != lower_text(chosen->device)) {
            continue;
        }
        Value printer = make_printer_object(in, info);
        ControlObject* object = control_of(printer);
        static_cast<void>(object->printer->set_setting(
            ui::PrinterSetting::copies, chosen->copies));
        static_cast<void>(object->printer->set_setting(
            ui::PrinterSetting::orientation, chosen->orientation));
        *current.value = std::move(printer);
        break;
    }
    return true;
}

}  // namespace

bool ocx_get(Interpreter& in, ControlObject& self, const std::string& member,
             std::vector<CallArgument>& arguments, Value& result,
             NativeFailure& failure) {
    if (self.class_key == "commondialog") {
        if (member == "object") {
            // The control itself: its own members, without the extender's.
            if (const auto holder = self.self.lock()) {
                result = Value{ObjectInstance{holder}};
            }
            return true;
        }
        if (member == "action" || member == "_action") {
            // Measured with VB6: Action can only be set.
            failure = NativeFailure{394, "Property is write-only"};
            return true;
        }
        if (member == "showprinter") {
            result = Value{Empty{}};
            static_cast<void>(show_printer_dialog(in, self, failure));
            return true;
        }
        if (member.rfind("show", 0) == 0 && member != "show") {
            result = Value{Empty{}};
            static_cast<void>(show_dialog(in, self, member, failure));
            return true;
        }
        return false;
    }
    if (self.class_key == "winsock") {
        return winsock_get(in, self, member, arguments, result, failure);
    }
    if (self.class_key == "updown") {
        return updown_get(in, self, member);
    }
    if (self.class_key == "monthview") {
        return monthview_get(in, self, member, arguments, result, failure);
    }
    if (self.class_key == "dtpicker") {
        return dtpicker_get(in, self, member, result);
    }
    if (self.class_key == "animation") {
        return animation_get(in, self, member, arguments, result, failure);
    }
    return false;
}

bool ocx_put(Interpreter& in, ControlObject& self, const std::string& member,
             std::vector<CallArgument>& arguments, const Value& value,
             NativeFailure& failure) {
    if (self.class_key == "commondialog" &&
        (member == "filetitle" || member == "hdc")) {
        // The type library lists a Let for both; the control refuses it
        // (measured with VB6).
        failure = NativeFailure{383, "Property is read-only"};
        return true;
    }
    if (self.class_key == "commondialog" &&
        (member == "action" || member == "_action")) {
        static const char* const kActions[] = {"",          "showopen",
                                               "showsave",  "showcolor",
                                               "showfont",  "showprinter",
                                               "showhelp"};
        const long action = static_cast<long>(as_double(value));
        if (action < 1 || action > 6) {
            failure = NativeFailure{380, "Invalid property value"};
        } else if (action == 5) {
            static_cast<void>(show_printer_dialog(in, self, failure));
        } else if (action >= 1 && action <= 6) {
            static_cast<void>(show_dialog(in, self, kActions[action], failure));
        }
        return true;
    }
    if (self.class_key == "winsock") {
        return winsock_put(in, self, member, value, failure);
    }
    if (self.class_key == "updown") {
        return updown_put(in, self, member, value);
    }
    if (self.class_key == "monthview") {
        return monthview_put(in, self, member, arguments, value, failure);
    }
    if (self.class_key == "dtpicker") {
        return dtpicker_put(in, self, member, value, failure);
    }
    return false;
}
