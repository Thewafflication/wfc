#if defined(_WIN32) && !defined(__WINE__)
#define NOMINMAX
#include <windows.h>
// The order matters: windows.h comes first.
#include "com_support.hpp"
#endif

#include <cctype>
#include <fstream>
#include <sstream>

#include "../interpreter/control_site.hpp"
#include "component_build.hpp"
#include "interface_model.hpp"
#include "type_library.hpp"

namespace wfc::activex {

namespace {

namespace fs = std::filesystem;

[[nodiscard]] std::string lower_text(std::string text) {
    for (auto& c : text) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return text;
}

// How the program names the member: the key of its thunk.
[[nodiscard]] std::string key_of(const std::string& type,
                                 const MemberInfo& member) {
    const char* const kind = member.kind == MemberKind::get   ? "get:"
                             : member.kind == MemberKind::let ? "let:"
                             : member.kind == MemberKind::set ? "set:"
                                                              : "call:";
    return lower_text(type) + "." + kind + lower_text(member.name);
}

}  // namespace

std::string component_type_library(const ComponentProject& request,
                                   std::string& problem) {
    const auto& project = request.project;
    std::vector<ClassText> classes;
    for (std::size_t i = 0; i < project.class_names.size(); ++i) {
        ClassText item;
        item.name = project.class_names[i];
        item.source = i < request.class_texts.size() ? request.class_texts[i]
                                                     : project.class_sources[i];
        item.file = project.class_files[i];
        item.is_form = !project.class_form_texts[i].empty();
        item.is_control =
            request.is_control &&
            wfc::detail::is_control_design(project.class_form_texts[i]);
        const fs::path file = item.file;
        std::ifstream stream(
            file.is_absolute() ? file : request.file.parent_path() / file,
            std::ios::binary);
        std::ostringstream raw;
        raw << stream.rdbuf();
        item.raw = raw.str();
        classes.push_back(std::move(item));
    }
    const auto place = [](const std::string& file, const std::size_t line) {
        return file.empty() ? std::string{}
               : line == 0  ? file + ": "
                            : file + ":" + std::to_string(line) + ": ";
    };
    ModelError wrong;
    const auto library = read_library(project.project_name, request.description,
                                      classes, request.constants, wrong);
    bool has_control = false;
    for (const auto& item : library.classes) {
        has_control = has_control || item.is_control;
    }
    if (request.is_control && !has_control &&
        (wrong.text.empty() || wrong.file.empty())) {
        problem =
            "an ActiveX control project needs a public UserControl (its "
            "Public property)";
        return {};
    }
    if (!wrong.text.empty()) {
        problem = place(wrong.file, wrong.line) + wrong.text;
        return {};
    }
    // What the type library promises, the program must be able to run.
    const auto check = [&](const ClassInfo& owner, const std::string& prefix,
                           const ClassInfo& shape) {
        for (const auto& member : shape.members) {
            auto wanted = member;
            wanted.name = prefix + member.name;
            if (request.callable.count(key_of(owner.name, wanted)) != 0U) {
                continue;
            }
            std::string file;
            for (const auto& item : classes) {
                if (lower_text(item.name) == lower_text(owner.name)) {
                    file = item.file;
                }
            }
            problem = place(file, prefix.empty() ? member.line : 0U) +
                      "the member " + wanted.name + " of the class " +
                      owner.name +
                      " cannot be called from outside an ActiveX DLL yet";
            return false;
        }
        return true;
    };
    for (const auto& item : library.classes) {
        if (!check(item, {}, item)) {
            return {};
        }
        for (const auto& name : item.implements) {
            for (const auto& shape : library.classes) {
                if (lower_text(shape.name) == lower_text(name) &&
                    !check(item, shape.name + "_", shape)) {
                    return {};
                }
            }
        }
    }
    TypeLibraryRequest wanted;
    wanted.is_64_bit = request.is_64_bit;
    if (!request.compatible_file.empty() &&
        (request.compatible_mode == "1" || request.compatible_mode == "2")) {
        std::string name = request.compatible_file;
        for (auto& c : name) {
            c = c == '\\' ? '/' : c;
        }
        const fs::path file = request.file.parent_path() / name;
        std::error_code ignored;
        if (fs::exists(file, ignored)) {
            wanted.reference = file.string();
            wanted.compatibility = request.compatible_mode == "2"
                                       ? Compatibility::binary
                                       : Compatibility::project;
        } else if (request.compatible_mode == "2") {
            problem = request.file.filename().string() +
                      ": the project asks for binary compatibility with " +
                      request.compatible_file + ", which does not exist";
            return {};
        }
    }
    return write_type_library(library, wanted, problem);
}

#if defined(_WIN32) && !defined(__WINE__)

namespace {

[[nodiscard]] std::string escaped(const std::string& text) {
    std::string result;
    for (const char c : text) {
        switch (c) {
            case '&':
                result += "&amp;";
                break;
            case '<':
                result += "&lt;";
                break;
            case '"':
                result += "&quot;";
                break;
            default:
                result.push_back(c);
                break;
        }
    }
    return result;
}

}  // namespace

std::string component_manifest(const fs::path& dll,
                               const std::string_view architecture,
                               std::string& problem) {
    ComPointer<ITypeLib> library;
    if (FAILED(LoadTypeLibEx(dll.c_str(), REGKIND_NONE, library.put()))) {
        problem = "cannot read the type library of " + dll.string();
        return {};
    }
    GUID library_id{};
    TLIBATTR* attributes = nullptr;
    if (SUCCEEDED(library->GetLibAttr(&attributes))) {
        library_id = attributes->guid;
        library->ReleaseTLibAttr(attributes);
    }
    BSTR name = nullptr;
    library->GetDocumentation(MEMBERID_NIL, &name, nullptr, nullptr, nullptr);
    const std::string project = narrow(name);
    SysFreeString(name);
    const std::string type_library = narrow(guid_text(library_id).c_str());
    std::string classes;
    std::string interfaces;
    for (UINT i = 0; i < library->GetTypeInfoCount(); ++i) {
        ComPointer<ITypeInfo> info;
        if (FAILED(library->GetTypeInfo(i, info.put()))) {
            continue;
        }
        const TypeAttributes type(info.get());
        const std::string id = narrow(guid_text(type->guid).c_str());
        if (type->typekind == TKIND_COCLASS &&
            (type->wTypeFlags & (TYPEFLAG_FCANCREATE | TYPEFLAG_FCONTROL)) !=
                0) {
            classes += "    <comClass clsid=\"" + id + "\" progid=\"" +
                       escaped(project + "." + name_of(info.get())) +
                       "\" tlbid=\"" + type_library + "\"" +
                       ((type->wTypeFlags & TYPEFLAG_FCONTROL) != 0
                            ? " miscStatusContent=\"recomposeonresize,"
                              "cantlinkinside,insideout,activatewhenvisible,"
                              "setclientsitefirst\""
                            : "") +
                       "/>\n";
        } else if (type->typekind == TKIND_DISPATCH &&
                   (type->wTypeFlags & TYPEFLAG_FDUAL) != 0) {
            // Automation's own marshaller carries the interface.
            interfaces +=
                "  <comInterfaceExternalProxyStub name=\"" +
                escaped(name_of(info.get())) + "\" iid=\"" + id +
                "\" proxyStubClsid32=\"{00020424-0000-0000-C000-000000000046}"
                "\" baseInterface=\"{00020400-0000-0000-C000-000000000046}\" "
                "tlbid=\"" +
                type_library + "\"/>\n";
        }
    }
    const std::string_view processor =
        architecture == "x64" ? "amd64" : architecture;
    std::string result =
        "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
        "<assembly xmlns=\"urn:schemas-microsoft-com:asm.v1\" "
        "manifestVersion=\"1.0\">\n"
        "  <assemblyIdentity type=\"win32\" name=\"" +
        escaped(dll.stem().string()) +
        ".assembly\" version=\"1.0.0.0\" "
        "processorArchitecture=\"" +
        std::string(processor) + "\"/>\n  <file name=\"" +
        escaped(dll.filename().string()) + "\">\n" + classes +
        "    <typelib tlbid=\"" + type_library +
        "\" version=\"1.0\" helpdir=\"\"/>\n  </file>\n" + interfaces +
        "</assembly>\n";
    return result;
}

#else

std::string component_manifest(const fs::path& /*dll*/,
                               const std::string_view /*architecture*/,
                               std::string& problem) {
    problem = "ActiveX DLLs are made on Windows only";
    return {};
}

#endif

}  // namespace wfc::activex
