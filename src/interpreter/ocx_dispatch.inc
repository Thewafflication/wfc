// The entry points of the OCX controls, called from the common control code
// (mscomctl.inc). Included once by forms.cpp after the OCX libraries.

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
        return updown_get(self, member, result);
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
    if (self.class_key == "commondialog" && member == "fontname") {
        // The name of a font Windows does not have changes nothing.
        Value converted = value;
        if (coerce_property(in, converted, "String", failure)) {
            const auto units = to_utf16_units(std::get<std::string>(converted));
            if (wfc::comdlg32::font_name_accepted(
                    std::wstring(units.begin(), units.end()))) {
                self.values["fontname"] = converted;
            }
        }
        return true;
    }
    if (self.class_key == "commondialog" &&
        (member == "action" || member == "_action")) {
        static const char* const kActions[] = {
            "",         "showopen",    "showsave", "showcolor",
            "showfont", "showprinter", "showhelp"};
        const long action = static_cast<long>(as_double(value));
        if (action < 1 || action > 6) {
            failure = NativeFailure{380, "Invalid property value"};
        } else {
            static_cast<void>(show_dialog(in, self, kActions[action], failure));
        }
        return true;
    }
    if (self.class_key == "winsock") {
        return winsock_put(in, self, member, value, failure);
    }
    if (self.class_key == "updown") {
        return updown_put(in, self, member, value, failure);
    }
    if (self.class_key == "monthview") {
        return monthview_put(in, self, member, arguments, value, failure);
    }
    if (self.class_key == "dtpicker") {
        return dtpicker_put(in, self, member, value, failure);
    }
    if (self.class_key == "animation") {
        return animation_put(in, self, member, value, failure);
    }
    return false;
}
