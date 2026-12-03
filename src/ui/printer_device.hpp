// The devices behind the VB `Printer` and `Printers` objects (REQ-0321): a
// Windows printer reached through the spooler and GDI, and a virtual printer
// that keeps the printed text for tests. Internal to the WFC runtime; not
// part of the public API.

#ifndef WFC_UI_PRINTER_DEVICE_HPP
#define WFC_UI_PRINTER_DEVICE_HPP

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "ui_host.hpp"

namespace wfc::ui {

// A printer as the spooler lists it.
struct PrinterInfo {
    std::string name;
    std::string driver;
    std::string port;
};

// The job settings of the VB Printer object; the values are VB's, which are
// also the DEVMODE values (vbPRORPortrait is DMORIENT_PORTRAIT, ...).
enum class PrinterSetting {
    copies,
    orientation,
    paper_size,
    paper_bin,
    color_mode,
    duplex,
    print_quality,
    zoom
};

// One printer and the document being printed on it. The document starts
// with the first output and ends with `end_doc`; a page is started only when
// something is drawn on it, so `new_page` and then `end_doc` adds no blank
// page.
class PrinterDevice {
public:
    PrinterDevice() = default;
    PrinterDevice(const PrinterDevice&) = delete;
    PrinterDevice& operator=(const PrinterDevice&) = delete;
    virtual ~PrinterDevice() = default;

    [[nodiscard]] virtual const PrinterInfo& info() const = 0;
    // The paper, in twips.
    [[nodiscard]] virtual double paper_width() = 0;
    [[nodiscard]] virtual double paper_height() = 0;
    // The printable area, in twips; drawing coordinates start at its top-left
    // corner.
    [[nodiscard]] virtual double page_width() = 0;
    [[nodiscard]] virtual double page_height() = 0;
    // Device pixels per inch.
    [[nodiscard]] virtual double dpi_x() = 0;
    [[nodiscard]] virtual double dpi_y() = 0;
    [[nodiscard]] virtual long setting(PrinterSetting which) = 0;
    // False when `value` is not one the setting takes.
    [[nodiscard]] virtual bool set_setting(PrinterSetting which,
                                           long value) = 0;
    // A paper of the given size in twips (the Width and Height properties).
    [[nodiscard]] virtual bool set_paper(double width, double height) = 0;
    [[nodiscard]] virtual TextMetrics measure_text(const std::string& text,
                                                   const FontSpec& font) = 0;
    // The names of the fonts the printer has.
    [[nodiscard]] virtual std::vector<std::string> fonts() = 0;
    // Draws on the current page ("cls" is ignored). False when the document
    // cannot be started or drawn on.
    [[nodiscard]] virtual bool draw(const DrawOp& operation) = 0;
    // A "picture" operation whose picture is the bytes of an image file.
    [[nodiscard]] virtual bool draw_picture(const std::string& bytes,
                                            const DrawOp& operation) = 0;
    // The text of a `Print` (the virtual printer keeps it).
    virtual void print_text(const std::string& text, bool newline) = 0;
    [[nodiscard]] virtual bool new_page() = 0;
    // Ends the document and sends it to the printer. `echo` receives the
    // lines the virtual printer printed.
    [[nodiscard]] virtual bool end_doc(std::vector<std::string>& echo) = 0;
    // Abandons the document.
    virtual void kill_doc() = 0;
    // The device context (0 for the virtual printer).
    [[nodiscard]] virtual std::intptr_t hdc() = 0;
    // The name the document has in the print queue.
    void set_document_name(std::string name) {
        document_name_ = std::move(name);
    }
    [[nodiscard]] long page() const { return page_; }

protected:
    long page_{1};
    std::string document_name_{"WFC"};
};

// The printers installed on the system, and the name of the default one
// (empty when there is none). Empty off Windows.
[[nodiscard]] std::vector<PrinterInfo> system_printers();
[[nodiscard]] std::string system_default_printer();

// The virtual printer: Letter paper at 600 dots per inch; it prints nothing
// and gives back the text of each document from `end_doc`.
[[nodiscard]] std::shared_ptr<PrinterDevice> make_virtual_printer();

// A system printer, opened when it is first used; `output` is the file a
// document is written to instead of the printer's port (DOCINFO.lpszOutput),
// or empty. Nullptr without a printer name, and off Windows.
[[nodiscard]] std::shared_ptr<PrinterDevice> make_system_printer(
    const PrinterInfo& printer, const std::string& output);

}  // namespace wfc::ui

#endif
