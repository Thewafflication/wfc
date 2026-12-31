// The parts of an AppImage (ADR-0016): checksum, icon, desktop entry and the
// layout of the picture. build_test.sh has a real reader unpack one.

#include <cstdint>
#include <string>

#include "appimage.hpp"
#include "check.hpp"

namespace {

using namespace wfc::appimage;

std::uint64_t number(const std::string& bytes, const std::size_t at,
                     const int count) {
    std::uint64_t value = 0;
    for (int i = count - 1; i >= 0; --i) {
        value = value << 8U | static_cast<unsigned char>(
                                  bytes.at(at + static_cast<std::size_t>(i)));
    }
    return value;
}

void checksum() {
    CHECK(sha256("") ==
          "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    CHECK(sha256("abc") ==
          "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    // 56 bytes: the length no longer fits the first block.
    CHECK(sha256("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq") ==
          "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
}

void icon() {
    CHECK(icon_png("").empty());
    CHECK(icon_png("not an icon").empty());
    // One image of 2 by 2 pixels and 24 bits: red, green / blue, hidden.
    std::string ico("\0\0\1\0\1\0\2\2\0\0\1\0\x18\0\x40\0\0\0\x16\0\0\0", 22);
    ico += std::string("\x28\0\0\0\2\0\0\0\4\0\0\0\1\0\x18\0", 16);
    ico += std::string(24, '\0');
    ico += std::string("\xFF\0\0\0\0\0\0\0", 8);    // the lower row
    ico += std::string("\0\0\xFF\0\xFF\0\0\0", 8);  // the upper row
    ico += std::string("\x40\0\0\0\0\0\0\0", 8);    // the mask, lower first
    const std::string png = icon_png(ico);
    CHECK(png.rfind("\x89PNG", 0) == 0);
    CHECK(png.find(std::string("\0\xFF\0\0\xFF\0\xFF\0\xFF"
                               "\0\0\0\xFF\xFF\0\0\0\0",
                               18)) != std::string::npos);
    // A cut file gives no icon.
    CHECK(icon_png(ico.substr(0, 70)).empty());
}

void entry() {
    Program program;
    program.name = "My $App";
    program.title = "Line\nbreak";
    program.terminal = true;
    CHECK(desktop_entry(program) ==
          "[Desktop Entry]\nType=Application\nName=Linebreak\n"
          "Exec=\"My \\\\$App\" %F\nIcon=My__App\nTerminal=true\n"
          "Categories=Utility;\n");
}

void picture() {
    const std::string image = squashfs({
        {Entry::Kind::folder, "d", {}, false},
        {Entry::Kind::file, "d/big", std::string(200000, 'x'), true},
        {Entry::Kind::link, "l", "d/big", false},
    });
    CHECK(image.size() % 4096U == 0U);
    CHECK(image.compare(0, 4, "hsqs") == 0);
    CHECK(number(image, 4, 4) == 4U);  // inodes, with the root
    CHECK(number(image, 12, 4) == 131072U);
    CHECK(number(image, 28, 2) == 4U);
    CHECK(number(image, 40, 8) <= image.size());
    CHECK(image.find(std::string(200000, 'x')) == 96U);
    CHECK(squashfs({}).compare(0, 4, "hsqs") == 0);
}

}  // namespace

int main() {
    checksum();
    icon();
    entry();
    picture();
    CHECK(runtime_pin("x64") != nullptr);
    CHECK(runtime_pin("x86") == nullptr);
    return finish();
}
