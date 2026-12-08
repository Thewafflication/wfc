"""Exercise positive and negative semantic dependency checks."""

import importlib.util
import unittest
from pathlib import Path

SCRIPT = (
    Path(__file__).resolve().parents[2]
    / "scripts/check_frontend_boundaries.py"
)
SPEC = importlib.util.spec_from_file_location("frontend_boundaries", SCRIPT)
assert SPEC is not None and SPEC.loader is not None
CHECKER = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(CHECKER)

CORE = "src/compiler/lexer.cpp"
SHARED = "src/interpreter/vb_date.hpp"


def check(text, path=CORE):
    return list(CHECKER.violations(path, text))


class FrontendBoundariesTest(unittest.TestCase):
    def test_pure_dependencies_pass(self):
        self.assertEqual(check('#include <string>\n#include "lexer.hpp"\n'), [])
        self.assertEqual(check('#include "../interpreter/vb_date.hpp"'), [])

    def test_win32_import_is_rejected(self):
        self.assertIn("non-semantic include", check("# include <Windows.h>")[0])

    def test_ui_and_runtime_imports_are_rejected(self):
        for include in ("../ui/control_tables.hpp",
                        "../interpreter/vb_local_date.hpp"):
            with self.subTest(include=include):
                self.assertTrue(check(f'#include "{include}"'))

    def test_direct_effect_is_rejected_in_shared_code(self):
        for effect in ("std::time(nullptr)", "_dupenv_s(a, b, c)",
                       "std::filesystem::exists(path)", "fopen(path, mode)"):
            with self.subTest(effect=effect):
                self.assertIn("direct platform use", check(effect, SHARED)[0])

    def test_effect_words_in_comments_or_strings_are_not_calls(self):
        self.assertEqual(check('const char* s = "std::time(nullptr)";'), [])
        self.assertEqual(check('// std::filesystem::exists("text")'), [])
        self.assertEqual(check('auto s = R"x(_dupenv_s(a, b, c))x";'), [])

    def test_unresolved_include_is_rejected(self):
        self.assertTrue(check('#include "new_unreviewed_header.hpp"'))
