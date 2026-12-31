"""Writes src/interpreter/vb_sort_table.hpp from what Windows answers.

WFC compares texts with CompareStringW and converts to code page 1252 with
WideCharToMultiByte. A Linux program has neither (ADR-0016), so it carries
their answers for the characters of the Latin, Greek and Cyrillic scripts:
run on Windows, `python scripts/New-SortTable.py`.
"""

import ctypes
import pathlib

KERNEL = ctypes.WinDLL("kernel32")
ENGLISH_US = 0x0409
SORT_KEY = 0x400
IGNORE_CASE = 1


def sort_key(text):
    raw = text.encode("utf-16-le")
    given = ctypes.create_string_buffer(raw + b"\0\0")
    flags = SORT_KEY | IGNORE_CASE
    count = len(raw) // 2
    size = KERNEL.LCMapStringW(ENGLISH_US, flags, given, count, None, 0)
    key = ctypes.create_string_buffer(size)
    KERNEL.LCMapStringW(ENGLISH_US, flags, given, count, key, size)
    return key.raw[: size - 1]


def levels(key):
    """The weights of one character: letters, marks, widths, special."""
    letters = []
    at = 0
    while key[at] != 1:
        letters.append(key[at] << 8 | key[at + 1])
        at += 2
    at += 1
    rest = []
    for _ in range(3):
        end = key.index(1, at)
        rest.append(key[at:end])
        at = end + 1
    special = key[at:]
    return letters, rest[0], rest[1], special


def pair(weights):
    """Two weights of one byte; an absent one is 2."""
    full = bytes(weights) + b"\2\2"
    return full[0] << 8 | full[1]


def best_fit(code):
    wide = ctypes.create_string_buffer(chr(code).encode("utf-16-le"))
    narrow = ctypes.create_string_buffer(4)
    defaulted = ctypes.c_int(0)
    count = KERNEL.WideCharToMultiByte(
        1252, 0, wide, 1, narrow, 4, None, ctypes.byref(defaulted)
    )
    return narrow.raw[0] if count == 1 and not defaulted.value else 0


def main():
    codes = set(range(1, 0x250)) | set(range(0x370, 0x530))
    codes |= {ord(bytes([b]).decode("cp1252", "ignore") or " ")
              for b in range(0x80, 0xA0)}
    rows = []
    for code in sorted(codes):
        letters, marks, widths, special = levels(sort_key(chr(code)))
        weight = special[2] << 8 | special[3] if len(special) == 4 else 0
        letters = (letters + [0, 0])[:2]
        rows.append((code, *letters, pair(marks), pair(widths), weight))
    fits = [
        (code, best_fit(code))
        for code in range(0x80, 0x10000)
        if not 0xD800 <= code < 0xE000 and best_fit(code)
    ]
    out = [
        "#pragma once",
        "",
        "// How Windows orders characters (CompareStringW, English, ignoring",
        "// case) and what it makes of them in code page 1252, measured by",
        "// scripts/New-SortTable.py, for systems that have neither call",
        "// (ADR-0016). Generated: do not edit.",
        "",
        "#include <cstdint>",
        "",
        "namespace wfc::detail {",
        "",
        "struct SortWeight final {",
        "    std::uint16_t code;",
        "    std::uint16_t first;    // the weight of the letter",
        "    std::uint16_t second;   // of its second letter (0: none)",
        "    std::uint16_t marks;    // of the accents, a byte per letter",
        "    std::uint16_t widths;   // of the variant, a byte per letter",
        "    std::uint16_t special;  // a hyphen, an apostrophe, a control",
        "};",
        "",
        "// clang-format off",
        "inline constexpr SortWeight kSortWeights[] = {",
    ]
    for row in rows:
        out.append("    {" + ", ".join(f"0x{n:04X}" for n in row) + "},")
    out += [
        "};",
        "",
        "struct BestFit final {",
        "    std::uint16_t code;",
        "    std::uint8_t byte;",
        "};",
        "",
        "inline constexpr BestFit kBestFits[] = {",
    ]
    for at in range(0, len(fits), 4):
        cells = [f"{{0x{c:04X}, 0x{b:02X}}}," for c, b in fits[at : at + 4]]
        out.append("    " + " ".join(cells))
    out += ["};", "// clang-format on", "", "}  // namespace wfc::detail", ""]
    root = pathlib.Path(__file__).resolve().parent.parent
    target = root / "src" / "interpreter" / "vb_sort_table.hpp"
    target.write_text("\n".join(out), encoding="utf-8", newline="\n")
    print(target, len(rows), "weights,", len(fits), "best fits")


if __name__ == "__main__":
    main()
