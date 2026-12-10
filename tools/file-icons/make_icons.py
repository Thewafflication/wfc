"""Draws the icons of the Visual Basic file types (the .ico files here).

Run it after changing a drawing: python tools/file-icons/make_icons.py
(needs Pillow). The installer and the packages use the .ico files as they are.
"""

import io
import pathlib
import struct

from PIL import Image, ImageDraw

SIZES = (16, 20, 24, 32, 48, 64, 256)
SCALE = 8  # each size is drawn larger and reduced
EDGE = "#6b7f83"
PAPER = "#ffffff"
FOLD = "#d4dfe0"
TEAL = "#1d7b80"
BLUE = "#2f6fb5"
ORANGE = "#d9822b"
PURPLE = "#7a4fa3"
GREEN = "#3d8b4f"
GRAY = "#6a6f78"


class Page:
    """A sheet of paper with a folded corner; units are 1/16 of the icon."""

    def __init__(self, size):
        self.size = size
        self.unit = size * SCALE / 16
        edge = size * SCALE
        self.image = Image.new("RGBA", (edge, edge), (0, 0, 0, 0))
        self.pen = ImageDraw.Draw(self.image)
        self.line = max(SCALE, round(self.unit * 0.6))
        outline = [(1.5, 0.5), (10.5, 0.5), (14.5, 4.5), (14.5, 15.5), (1.5, 15.5)]
        self.polygon(outline, PAPER)
        self.polygon([(10.5, 0.5), (10.5, 4.5), (14.5, 4.5)], FOLD)
        self.path(outline + outline[:2], EDGE)
        self.path([(10.5, 0.5), (10.5, 4.5), (14.5, 4.5)], EDGE)

    def at(self, points):
        return [(x * self.unit, y * self.unit) for x, y in points]

    def polygon(self, points, fill):
        self.pen.polygon(self.at(points), fill=fill)

    def path(self, points, color, width=None):
        self.pen.line(self.at(points), fill=color, width=width or self.line, joint="curve")

    def box(self, x, y, right, bottom, fill):
        edges = self.at([(x, y), (right, bottom)])
        self.pen.rectangle([edges[0], (edges[1][0] - 1, edges[1][1] - 1)], fill=fill)

    def window(self, x, y, right, bottom, color, inside="#eef4fb"):
        self.box(x, y, right, bottom, color)
        self.box(x + 1, y + 2, right - 1, bottom - 1, inside)

    def done(self):
        return self.image.resize((self.size, self.size), Image.LANCZOS)


def project(page):
    page.box(4, 5, 7, 8, TEAL)
    page.path([(5.5, 8), (5.5, 13), (9, 13)], EDGE)
    page.path([(5.5, 10), (9, 10)], EDGE)
    page.box(9, 9, 12, 11, ORANGE)
    page.box(9, 12, 12, 14, BLUE)


def group(page):
    page.box(3, 5, 8, 9, TEAL)
    page.box(8, 10, 13, 14, TEAL)
    page.path([(5.5, 9), (5.5, 12), (8, 12)], EDGE)


def form(page):
    page.window(3, 6, 13, 14, BLUE)
    page.box(8, 11, 11, 12, BLUE)


def module(page):
    for y, right, color in ((6, 9, GREEN), (8, 12, GRAY), (10, 10, GRAY), (12, 12, GREEN)):
        page.box(4, y, right, y + 1, color)


def class_module(page):
    page.polygon([(8, 5), (12.5, 7.5), (8, 10), (3.5, 7.5)], "#b795d6")
    page.polygon([(3.5, 7.5), (8, 10), (8, 14.5), (3.5, 12)], PURPLE)
    page.polygon([(12.5, 7.5), (8, 10), (8, 14.5), (12.5, 12)], "#5d3a80")


def user_control(page):
    page.box(5, 7, 11, 12, "#f6c898")
    for x in (4, 7, 10):
        for y in (6, 11):
            page.box(x, y, x + 2, y + 2, ORANGE)


def property_page(page):
    page.box(3, 6, 7, 9, ORANGE)
    page.box(8, 6, 12, 8, "#f6c898")
    page.box(3, 8, 13, 14, ORANGE)
    page.box(4, 9, 12, 13, "#fdf3e8")
    page.box(5, 10, 10, 11, ORANGE)


def designer(page):
    page.window(3, 6, 13, 14, PURPLE, "#f4eefa")
    for x in (5, 7, 9):
        for y in (9, 11):
            page.box(x, y, x + 1, y + 1, PURPLE)


def user_document(page):
    page.window(3, 6, 13, 14, GREEN, "#eef8f0")
    page.box(5, 9, 11, 10, GREEN)
    page.box(5, 11, 9, 12, GREEN)


def form_data(page):
    page.window(3, 5, 13, 10, GRAY, "#f0f1f3")
    for x in (3, 5, 8, 10, 12):
        page.box(x, 11, x + 1, 14, GRAY)


ICONS = {
    "vbp": project,
    "vbg": group,
    "frm": form,
    "bas": module,
    "cls": class_module,
    "ctl": user_control,
    "pag": property_page,
    "dsr": designer,
    "dob": user_document,
    "frx": form_data,
}


def icon_file(draw):
    """The .ico bytes: one PNG for each size."""
    pictures = []
    for size in SIZES:
        page = Page(size)
        draw(page)
        data = io.BytesIO()
        page.done().save(data, "PNG", optimize=True)
        pictures.append(data.getvalue())
    header = struct.pack("<HHH", 0, 1, len(SIZES))
    offset = len(header) + 16 * len(SIZES)
    for size, picture in zip(SIZES, pictures):
        header += struct.pack(
            "<BBBBHHII", size % 256, size % 256, 0, 0, 1, 32, len(picture), offset
        )
        offset += len(picture)
    return header + b"".join(pictures)


def main():
    folder = pathlib.Path(__file__).resolve().parent
    for name, draw in ICONS.items():
        (folder / f"{name}.ico").write_bytes(icon_file(draw))


if __name__ == "__main__":
    main()
