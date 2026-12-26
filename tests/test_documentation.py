# SPDX-License-Identifier: GPL-2.0-or-later
"""Checks that every function and data structure of the C and JavaScript files is documented.

Ruff does the same for Python (rules D1, see pyproject.toml).
"""

import re
import unittest

from tools.common.paths import KEYMAP, ROOT

# A definition starts in the first column of C, and may be indented in JavaScript classes.
C_DEFINITION = re.compile(r"^(?:static |inline |extern )*(?:const )?\w+ \**(\w+)\([^;]*\)\s*\{", re.M)
C_DECLARATION = re.compile(r"^(?:const )?\w+ \**(\w+)\([^{};]*\);", re.M)
C_TYPE = re.compile(r"^(?:typedef )?(?:struct|enum)\b[^;(]*\{", re.M)
JS_FUNCTION = re.compile(r"^(?:export )?(?:async )?function (\w+)|^(?:export )?const (\w+) = (?:async )?\(.*=>", re.M)
JS_METHOD = re.compile(r"^    (?:static )?(?:async )?(?:get |set )?(\w+)\([^;\n]*\) \{$", re.M)

NOT_METHODS = {"constructor", "for", "if", "while", "switch"}


def has_comment_above(text, position):
    """Tells whether the line above a definition ends a documentation comment."""
    above = text[:position].rstrip("\n").rsplit("\n", 1)[-1].strip()
    return above.endswith("*/") or above.startswith("//")


class DocumentationTest(unittest.TestCase):
    """The reader should never have to guess what something is for."""

    def test_c_files(self):
        """Every function is described where it is declared, or where it is defined if it is private."""
        for path in sorted(KEYMAP.rglob("*.[ch]")):
            text = path.read_text()
            header = path.with_suffix(".h")
            declared = set(C_DECLARATION.findall(header.read_text())) if header.exists() else set()
            for match in C_DEFINITION.finditer(text):
                with self.subTest(file=path.name, function=match[1]):
                    self.assertTrue(match[1] in declared or has_comment_above(text, match.start()))
            for pattern in (C_TYPE, C_DECLARATION) if path.suffix == ".h" else (C_TYPE,):
                for match in pattern.finditer(text):
                    with self.subTest(file=path.name, definition=match[0].splitlines()[0]):
                        self.assertTrue(has_comment_above(text, match.start()))

    def test_javascript_files(self):
        """Functions, methods and classes of the site."""
        for path in sorted((ROOT / "docs/js").rglob("*.js")):
            text = path.read_text()
            self.assertTrue(text.startswith("// SPDX-License-Identifier"), path)
            self.assertRegex(text.splitlines()[1], r"^// \w", f"{path} does not say what it is for")
            for pattern in (JS_FUNCTION, JS_METHOD):
                for match in pattern.finditer(text):
                    name = next(filter(None, match.groups()))
                    if name in NOT_METHODS:
                        continue
                    with self.subTest(file=path.name, function=name):
                        self.assertTrue(has_comment_above(text, match.start()))


if __name__ == "__main__":
    unittest.main()
