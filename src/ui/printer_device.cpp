// The devices behind the VB `Printer` and `Printers` objects (REQ-0321).
// Internal to the WFC runtime; not part of the public API.

#include "printer_device.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#if defined(_WIN32) && !defined(__WINE__)
#include "gdi_draw.hpp"

#include <winspool.h>

#ifdef _MSC_VER
#pragma comment(lib, "winspool.lib")
#endif
#endif

namespace wfc::ui {
namespace {

// Paper sizes of the virtual printer, in twips (portrait).
struct PaperSize {
    long id;
    double width;
    double height;
};
constexpr PaperSize kPapers[] = {
    {1, 12240.0, 15840.0},  // vbPRPSLetter
    {5, 12240.0, 20160.0},  // vbPRPSLegal
    {8, 16838.0, 23811.0},  // vbPRPSA3
    {9, 11906.0, 16838.0},  // vbPRPSA4
    {11, 8391.0, 11906.0},  // vbPRPSA5
};

// Whether `value` is one `which` takes (the ranges of the VB constants).
[[nodiscard]] bool valid_setting(const PrinterSetting which, const long value) {
    switch (which) {
        case PrinterSetting::orientation:
            return value == 1 || value == 2;
        case PrinterSetting::color_mode:
            return value == 1 || value == 2;
        case PrinterSetting::duplex:
            return value >= 1 && value <= 3;
        case PrinterSetting::print_quality:
            return value != 0 && value >= -4;
        case PrinterSetting::copies:
        case PrinterSetting::paper_size:
        case PrinterSetting::paper_bin:
        case PrinterSetting::zoom:
            return value >= 1 && value <= 32767;
    }
    return false;
}

class VirtualPrinter final : public PrinterDevice {
public:
    [[nodiscard]] const PrinterInfo& info() const override { return info_; }
    [[nodiscard]] double paper_width() override {
        return orientation_ == 2 ? height_ : width_;
    }
    [[nodiscard]] double paper_height() override {
        return orientation_ == 2 ? width_ : height_;
    }
    [[nodiscard]] double page_width() override { return paper_width(); }
    [[nodiscard]] double page_height() override { return paper_height(); }
    [[nodiscard]] double dpi_x() override { return 600.0; }
    [[nodiscard]] double dpi_y() override { return 600.0; }
    [[nodiscard]] long setting(const PrinterSetting which) override {
        switch (which) {
            case PrinterSetting::copies:
                return copies_;
            case PrinterSetting::orientation:
                return orientation_;
            case PrinterSetting::paper_size:
                return paper_size_;
            case PrinterSetting::paper_bin:
                return paper_bin_;
            case PrinterSetting::color_mode:
                return color_mode_;
            case PrinterSetting::duplex:
                return duplex_;
            case PrinterSetting::print_quality:
                return print_quality_;
            case PrinterSetting::zoom:
                return zoom_;
        }
        return 0;
    }
    [[nodiscard]] bool set_setting(const PrinterSetting which,
                                   const long value) override {
        if (!valid_setting(which, value)) {
            return false;
        }
        switch (which) {
            case PrinterSetting::copies:
                copies_ = value;
                break;
            case PrinterSetting::orientation:
                orientation_ = value;
                break;
            case PrinterSetting::paper_size:
                paper_size_ = value;
                for (const auto& paper : kPapers) {
                    if (paper.id == value) {
                        width_ = paper.width;
                        height_ = paper.height;
                    }
                }
                break;
            case PrinterSetting::paper_bin:
                paper_bin_ = value;
                break;
            case PrinterSetting::color_mode:
                color_mode_ = value;
                break;
            case PrinterSetting::duplex:
                duplex_ = value;
                break;
            case PrinterSetting::print_quality:
                print_quality_ = value;
                break;
            case PrinterSetting::zoom:
                zoom_ = value;
                break;
        }
        return true;
    }
    [[nodiscard]] bool set_paper(const double width,
                                 const double height) override {
        if (width <= 0.0 || height <= 0.0) {
            return false;
        }
        width_ = orientation_ == 2 ? height : width;
        height_ = orientation_ == 2 ? width : height;
        paper_size_ = 256;  // vbPRPSUser
        return true;
    }
    [[nodiscard]] TextMetrics measure_text(const std::string& text,
                                           const FontSpec& font) override {
        // A fixed pitch: ten twips a point per character, 24 twips a point
        // per line.
        std::size_t widest = 0;
        std::size_t lines = 1;
        std::size_t current = 0;
        for (const char c : text) {
            if (c == '\n') {
                ++lines;
                current = 0;
            } else if ((static_cast<unsigned char>(c) & 0xC0U) != 0x80U) {
                widest = std::max(widest, ++current);
            }
        }
        return TextMetrics{static_cast<double>(widest) * font.size * 10.0,
                           static_cast<double>(lines) * font.size * 24.0};
    }
    [[nodiscard]] std::vector<std::string> fonts() override { return {}; }
    [[nodiscard]] bool draw(const DrawOp& operation) override {
        static_cast<void>(operation);
        return true;
    }
    [[nodiscard]] bool draw_picture(const std::string& bytes,
                                    const DrawOp& operation) override {
        static_cast<void>(bytes);
        static_cast<void>(operation);
        return true;
    }
    void print_text(const std::string& text, const bool newline) override {
        document_ += text;
        if (newline) {
            document_.push_back('\n');
        }
    }
    [[nodiscard]] bool new_page() override {
        ++page_;
        document_ += "\f\n";
        return true;
    }
    [[nodiscard]] bool end_doc(std::vector<std::string>& echo) override {
        std::size_t start = 0;
        while (start < document_.size()) {
            auto end = document_.find('\n', start);
            if (end == std::string::npos) {
                end = document_.size();
            }
            const std::string line = document_.substr(start, end - start);
            echo.push_back(line.starts_with('\f') ? "-- new page --" : line);
            start = end + 1U;
        }
        document_.clear();
        page_ = 1;
        return true;
    }
    void kill_doc() override {
        document_.clear();
        page_ = 1;
    }
    [[nodiscard]] std::intptr_t hdc() override { return 0; }

private:
    PrinterInfo info_{"WFC Virtual Printer", "WFCPRN", "FILE:"};
    std::string document_;
    long copies_{1};
    long orientation_{1};
    long paper_size_{1};
    long paper_bin_{1};
    long color_mode_{1};
    long duplex_{1};
    long print_quality_{-4};
    long zoom_{100};
    double width_{12240.0};
    double height_{15840.0};
};

#if defined(_WIN32) && !defined(__WINE__)

[[nodiscard]] std::wstring widen(const std::string& text) {
    if (text.empty()) {
        return {};
    }
    const int length = MultiByteToWideChar(
        CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring wide(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                        wide.data(), length);
    return wide;
}

[[nodiscard]] std::string narrow(const wchar_t* text) {
    if (text == nullptr || *text == L'\0') {
        return {};
    }
    const int length =
        WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
    std::string result(static_cast<std::size_t>(std::max(length, 1)), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, -1, result.data(), length, nullptr,
                        nullptr);
    result.resize(static_cast<std::size_t>(std::max(length - 1, 0)));
    return result;
}

int CALLBACK collect_font(const LOGFONTW* font, const TEXTMETRICW* metrics,
                          const DWORD type, const LPARAM context) {
    static_cast<void>(metrics);
    static_cast<void>(type);
    auto& names = *reinterpret_cast<std::vector<std::string>*>(context);
    if (font->lfFaceName[0] != L'@') {  // vertical variants
        auto name = narrow(font->lfFaceName);
        if (std::find(names.begin(), names.end(), name) == names.end()) {
            names.push_back(std::move(name));
        }
    }
    return 1;
}

// A printer of the system: a printer device context created from the
// printer's DEVMODE, which the job settings change.
class SystemPrinter final : public PrinterDevice {
public:
    SystemPrinter(PrinterInfo printer, std::string output)
        : info_(std::move(printer)),
          name_(widen(info_.name)),
          output_(std::move(output)) {}
    ~SystemPrinter() override {
        // A document the program left open is printed when it ends, as in
        // VB6.
        std::vector<std::string> ignored;
        static_cast<void>(end_doc(ignored));
        if (dc_ != nullptr) {
            DeleteDC(dc_);
        }
    }

    // The printer's settings, read on first use: opening some printers (a
    // network or a OneNote printer) takes seconds, and listing `Printers`
    // must not.
    void load_settings() {
        if (loaded_) {
            return;
        }
        loaded_ = true;
        HANDLE handle = nullptr;
        if (OpenPrinterW(name_.data(), &handle, nullptr) == FALSE) {
            return;
        }
        const LONG size = DocumentPropertiesW(nullptr, handle, name_.data(),
                                              nullptr, nullptr, 0);
        if (size > 0) {
            devmode_.assign(static_cast<std::size_t>(size), 0);
            if (DocumentPropertiesW(nullptr, handle, name_.data(), mode(),
                                    nullptr, DM_OUT_BUFFER) != IDOK) {
                devmode_.clear();
            }
        }
        ClosePrinter(handle);
    }

    [[nodiscard]] const PrinterInfo& info() const override { return info_; }
    [[nodiscard]] double paper_width() override {
        return twips_x(caps(PHYSICALWIDTH));
    }
    [[nodiscard]] double paper_height() override {
        return twips_y(caps(PHYSICALHEIGHT));
    }
    [[nodiscard]] double page_width() override {
        return twips_x(caps(HORZRES));
    }
    [[nodiscard]] double page_height() override {
        return twips_y(caps(VERTRES));
    }
    [[nodiscard]] double dpi_x() override {
        const int dpi = caps(LOGPIXELSX);
        return dpi > 0 ? dpi : 600.0;
    }
    [[nodiscard]] double dpi_y() override {
        const int dpi = caps(LOGPIXELSY);
        return dpi > 0 ? dpi : 600.0;
    }
    [[nodiscard]] long setting(const PrinterSetting which) override {
        const DEVMODEW* settings = mode();
        const auto field = [&](const DWORD flag, const long value,
                               const long fallback) {
            return settings != nullptr && (settings->dmFields & flag) != 0
                       ? value
                       : fallback;
        };
        if (settings == nullptr) {
            return which == PrinterSetting::zoom            ? 100
                   : which == PrinterSetting::print_quality ? -4
                                                            : 1;
        }
        switch (which) {
            case PrinterSetting::copies:
                return field(DM_COPIES, settings->dmCopies, 1);
            case PrinterSetting::orientation:
                return field(DM_ORIENTATION, settings->dmOrientation, 1);
            case PrinterSetting::paper_size:
                return field(DM_PAPERSIZE, settings->dmPaperSize, 1);
            case PrinterSetting::paper_bin:
                return field(DM_DEFAULTSOURCE, settings->dmDefaultSource, 7);
            case PrinterSetting::color_mode:
                return field(DM_COLOR, settings->dmColor, 1);
            case PrinterSetting::duplex:
                return field(DM_DUPLEX, settings->dmDuplex, 1);
            case PrinterSetting::print_quality:
                return field(DM_PRINTQUALITY, settings->dmPrintQuality, -4);
            case PrinterSetting::zoom:
                return field(DM_SCALE, settings->dmScale, 100);
        }
        return 0;
    }
    [[nodiscard]] bool set_setting(const PrinterSetting which,
                                   const long value) override {
        if (!valid_setting(which, value)) {
            return false;
        }
        DEVMODEW* settings = mode();
        if (settings == nullptr) {
            return true;  // the driver keeps its own settings
        }
        const auto short_value = static_cast<short>(value);
        switch (which) {
            case PrinterSetting::copies:
                settings->dmCopies = short_value;
                settings->dmFields |= DM_COPIES;
                break;
            case PrinterSetting::orientation:
                settings->dmOrientation = short_value;
                settings->dmFields |= DM_ORIENTATION;
                break;
            case PrinterSetting::paper_size:
                settings->dmPaperSize = short_value;
                settings->dmFields |= DM_PAPERSIZE;
                settings->dmFields &= ~(DM_PAPERWIDTH | DM_PAPERLENGTH);
                break;
            case PrinterSetting::paper_bin:
                settings->dmDefaultSource = short_value;
                settings->dmFields |= DM_DEFAULTSOURCE;
                break;
            case PrinterSetting::color_mode:
                settings->dmColor = short_value;
                settings->dmFields |= DM_COLOR;
                break;
            case PrinterSetting::duplex:
                settings->dmDuplex = short_value;
                settings->dmFields |= DM_DUPLEX;
                break;
            case PrinterSetting::print_quality:
                settings->dmPrintQuality = short_value;
                settings->dmFields |= DM_PRINTQUALITY;
                break;
            case PrinterSetting::zoom:
                settings->dmScale = short_value;
                settings->dmFields |= DM_SCALE;
                break;
        }
        apply();
        return true;
    }
    [[nodiscard]] bool set_paper(const double width,
                                 const double height) override {
        DEVMODEW* settings = mode();
        if (width <= 0.0 || height <= 0.0) {
            return false;
        }
        if (settings == nullptr) {
            return true;
        }
        const bool landscape = (settings->dmFields & DM_ORIENTATION) != 0 &&
                               settings->dmOrientation == DMORIENT_LANDSCAPE;
        // DEVMODE sizes are in tenths of a millimetre, in portrait.
        const auto tenths = [](const double twips) {
            return static_cast<short>(std::lround(twips * 254.0 / 1440.0));
        };
        settings->dmPaperSize = DMPAPER_USER;
        settings->dmPaperWidth = tenths(landscape ? height : width);
        settings->dmPaperLength = tenths(landscape ? width : height);
        settings->dmFields |= DM_PAPERSIZE | DM_PAPERWIDTH | DM_PAPERLENGTH;
        apply();
        return true;
    }
    [[nodiscard]] TextMetrics measure_text(const std::string& text,
                                           const FontSpec& font) override {
        if (!ensure_dc()) {
            return TextMetrics{};
        }
        const int vertical = caps(LOGPIXELSY);
        HFONT handle = gdi_font(font, vertical);
        HGDIOBJ old_font = SelectObject(dc_, handle);
        double widest = 0.0;
        double total_height = 0.0;
        std::size_t start = 0;
        while (start <= text.size()) {
            auto end = text.find('\n', start);
            if (end == std::string::npos) {
                end = text.size();
            }
            const auto line = widen(text.substr(start, end - start));
            SIZE extent{};
            GetTextExtentPoint32W(dc_, line.c_str(),
                                  static_cast<int>(line.size()), &extent);
            widest = std::max(widest, static_cast<double>(extent.cx));
            total_height += static_cast<double>(extent.cy);
            if (end == text.size()) {
                break;
            }
            start = end + 1U;
        }
        SelectObject(dc_, old_font);
        DeleteObject(handle);
        return TextMetrics{twips_x(widest), twips_y(total_height)};
    }
    [[nodiscard]] std::vector<std::string> fonts() override {
        std::vector<std::string> names;
        if (ensure_dc()) {
            LOGFONTW wanted{};
            wanted.lfCharSet = DEFAULT_CHARSET;
            EnumFontFamiliesExW(dc_, &wanted, collect_font,
                                reinterpret_cast<LPARAM>(&names), 0);
        }
        return names;
    }
    [[nodiscard]] bool draw(const DrawOp& operation) override {
        if (operation.kind == "cls") {
            return true;
        }
        if (!ensure_page()) {
            return false;
        }
        gdi_draw(dc_, operation, caps(LOGPIXELSX), caps(LOGPIXELSY), nullptr);
        return true;
    }
    [[nodiscard]] bool draw_picture(const std::string& bytes,
                                    const DrawOp& operation) override {
        if (!ensure_page()) {
            return false;
        }
        IPicture* picture = gdi_load_picture(bytes);
        if (picture != nullptr) {
            gdi_draw(dc_, operation, caps(LOGPIXELSX), caps(LOGPIXELSY),
                     picture);
            picture->Release();
        }
        return true;
    }
    void print_text(const std::string& text, const bool newline) override {
        static_cast<void>(text);
        static_cast<void>(newline);
    }
    [[nodiscard]] bool new_page() override {
        if (!ensure_page() || EndPage(dc_) <= 0) {
            return false;
        }
        page_open_ = false;
        ++page_;
        return true;
    }
    [[nodiscard]] bool end_doc(std::vector<std::string>& echo) override {
        static_cast<void>(echo);
        page_ = 1;
        if (!job_) {
            return !std::exchange(failed_, false);
        }
        bool done = true;
        if (page_open_) {
            done = EndPage(dc_) > 0;
        }
        done = EndDoc(dc_) > 0 && done;
        job_ = false;
        page_open_ = false;
        return done;
    }
    void kill_doc() override {
        page_ = 1;
        failed_ = false;
        if (job_) {
            AbortDoc(dc_);
        }
        job_ = false;
        page_open_ = false;
    }
    [[nodiscard]] std::intptr_t hdc() override {
        return ensure_dc() ? reinterpret_cast<std::intptr_t>(dc_) : 0;
    }

private:
    [[nodiscard]] DEVMODEW* mode() {
        load_settings();
        return devmode_.empty() ? nullptr
                                : reinterpret_cast<DEVMODEW*>(devmode_.data());
    }
    [[nodiscard]] bool ensure_dc() {
        if (dc_ == nullptr) {
            dc_ = CreateDCW(L"WINSPOOL", name_.c_str(), nullptr, mode());
        }
        return dc_ != nullptr;
    }
    [[nodiscard]] int caps(const int index) {
        return ensure_dc() ? GetDeviceCaps(dc_, index) : 0;
    }
    [[nodiscard]] double twips_x(const double pixels) {
        return pixels * 1440.0 / dpi_x();
    }
    [[nodiscard]] double twips_y(const double pixels) {
        return pixels * 1440.0 / dpi_y();
    }
    // Changed settings take effect now, or from the next page while a page
    // is being drawn.
    void apply() {
        if (page_open_) {
            reset_pending_ = true;
        } else if (dc_ != nullptr && mode() != nullptr) {
            ResetDCW(dc_, mode());
        }
    }
    [[nodiscard]] bool ensure_page() {
        if (failed_ || !ensure_dc()) {
            return false;
        }
        if (!job_) {
            const std::wstring document = widen(document_name_);
            const std::wstring output = widen(output_);
            DOCINFOW job{};
            job.cbSize = sizeof(job);
            job.lpszDocName = document.c_str();
            job.lpszOutput = output.empty() ? nullptr : output.c_str();
            if (StartDocW(dc_, &job) <= 0) {
                // Not again for each item drawn (a cancelled prompt for the
                // output file would come back): until EndDoc or KillDoc.
                failed_ = true;
                return false;
            }
            job_ = true;
        }
        if (!page_open_) {
            if (reset_pending_ && mode() != nullptr) {
                ResetDCW(dc_, mode());
            }
            reset_pending_ = false;
            if (StartPage(dc_) <= 0) {
                return false;
            }
            page_open_ = true;
        }
        return true;
    }

    PrinterInfo info_;
    std::wstring name_;
    std::string output_;
    std::vector<unsigned char> devmode_;
    HDC dc_{nullptr};
    bool job_{false};
    bool page_open_{false};
    bool reset_pending_{false};
    bool failed_{false};
    bool loaded_{false};
};

#endif

}  // namespace

std::shared_ptr<PrinterDevice> make_virtual_printer() {
    return std::make_shared<VirtualPrinter>();
}

#if defined(_WIN32) && !defined(__WINE__)

std::vector<PrinterInfo> system_printers() {
    std::vector<PrinterInfo> printers;
    const DWORD flags = PRINTER_ENUM_LOCAL | PRINTER_ENUM_CONNECTIONS;
    DWORD needed = 0;
    DWORD count = 0;
    EnumPrintersW(flags, nullptr, 2, nullptr, 0, &needed, &count);
    if (needed == 0) {
        return printers;
    }
    std::vector<unsigned char> buffer(needed);
    if (EnumPrintersW(flags, nullptr, 2, buffer.data(), needed, &needed,
                      &count) == FALSE) {
        return printers;
    }
    const auto* entries = reinterpret_cast<const PRINTER_INFO_2W*>(
        static_cast<const void*>(buffer.data()));
    for (DWORD i = 0; i < count; ++i) {
        printers.push_back(PrinterInfo{narrow(entries[i].pPrinterName),
                                       narrow(entries[i].pDriverName),
                                       narrow(entries[i].pPortName)});
    }
    return printers;
}

std::string system_default_printer() {
    DWORD size = 0;
    GetDefaultPrinterW(nullptr, &size);
    if (size == 0) {
        return {};
    }
    std::wstring name(size, L'\0');
    if (GetDefaultPrinterW(name.data(), &size) == FALSE) {
        return {};
    }
    return narrow(name.c_str());
}

std::shared_ptr<PrinterDevice> make_system_printer(const PrinterInfo& printer,
                                                   const std::string& output) {
    if (printer.name.empty()) {
        return nullptr;
    }
    return std::make_shared<SystemPrinter>(printer, output);
}

#else

std::vector<PrinterInfo> system_printers() {
    return {};
}

std::string system_default_printer() {
    return {};
}

std::shared_ptr<PrinterDevice> make_system_printer(const PrinterInfo& printer,
                                                   const std::string& output) {
    static_cast<void>(printer);
    static_cast<void>(output);
    return nullptr;
}

#endif

}  // namespace wfc::ui
