"""Check the WFC semantic core for direct platform dependencies."""

import posixpath
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CORE = {
    "src/compiler/ast.hpp",
    "src/compiler/ir.hpp",
    "src/compiler/lexer.cpp",
    "src/compiler/lexer.hpp",
    "src/compiler/library.hpp",
    "src/compiler/lower.cpp",
    "src/compiler/lower.hpp",
    "src/compiler/parser.cpp",
    "src/compiler/parser.hpp",
}
SHARED = {
    f"src/interpreter/{name}.hpp" for name in (
        "library_constants", "vb_case_table", "vb_date", "vb_numeric",
        "vb_text", "vb_value",
    )
} | {
    # The table behind library_constants.hpp: data of the type libraries.
    "src/interpreter/library_constants.cpp",
}
# These are the standard headers used directly by the semantic core. Adding
# a new direct dependency requires reviewing whether it belongs in the core.
STANDARD = set("""
    algorithm cctype cmath cstddef cstdint cstdio cstdlib cstring map memory
    optional set string string_view utility vector
""".split())
# vb_numeric is also the interpreter's legacy umbrella header. Check the
# shared header implementations for effects, but grandfather its imports.
SHARED_STANDARD = STANDARD | set("""
    array bit charconv chrono ctime deque exception filesystem functional
    limits regex thread unordered_map unordered_set variant
""".split())
INCLUDE = re.compile(r"^[ \t]*#[ \t]*include\b[ \t]*(.*)$", re.MULTILINE)
TOKENS = re.compile(
    r"""//[^\n]*|/\*.*?\*/|R"([^\s()\\]{0,16})\(.*?\)\1"|"""
    r""""(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*'""",
    re.DOTALL,
)
EFFECTS = re.compile(
    r"\b(?:std\s*::\s*(?:(?:filesystem\s*::)|"
    r"(?:chrono\s*::\s*(?:system_clock|steady_clock)))|"
    r"(?:_dupenv_s|_wgetenv|GetEnvironmentVariable[AW]?|getenv|"
    r"localtime(?:_[rs])?|gmtime(?:_[rs])?|time|clock|"
    r"fopen(?:_s)?|_wfopen(?:_s)?|freopen|fwrite|fread|"
    r"system|popen|_popen|CreateFile[AW]?|CreateProcess[AW]?|"
    r"RegOpenKeyEx[AW]?|CoCreateInstance|LoadLibrary[AW]?)\s*\()"
)


def violations(path, text):
    for include in INCLUDE.finditer(text):
        operand = TOKEN_COMMENT.sub("", include[1]).strip()
        if operand.startswith('"') and operand.endswith('"'):
            candidate = posixpath.normpath(
                posixpath.join(posixpath.dirname(path), operand[1:-1])
            )
            allowed = candidate in CORE | SHARED
        elif operand.startswith("<") and operand.endswith(">"):
            headers = SHARED_STANDARD if path in SHARED else STANDARD
            allowed = operand[1:-1] in headers
        else:
            allowed = False
        if not allowed:
            line = text.count("\n", 0, include.start()) + 1
            yield f"{path}:{line}: non-semantic include {operand}"

    code = TOKENS.sub(lambda match: "\n" * match[0].count("\n"), text)
    for match in EFFECTS.finditer(code):
        line = code.count("\n", 0, match.start()) + 1
        yield f"{path}:{line}: direct platform use {match[0].strip()}"


TOKEN_COMMENT = re.compile(r"/\*.*?\*/|//.*$")


def main():
    problems = []
    for path in sorted(CORE | SHARED):
        try:
            text = (ROOT / path).read_text(encoding="utf-8")
        except OSError as error:
            problems.append(f"{path}: {error}")
            continue
        problems.extend(violations(path, text))
    if problems:
        print("\n".join(problems), file=sys.stderr)
        return 1
    print("[PASS] semantic core dependency boundaries")
    return 0


if __name__ == "__main__":
    sys.exit(main())
