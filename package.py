#!/usr/bin/env python3
"""Build the Kotlin frontend archive using this compiler's exact shared headers."""

from pathlib import Path

ROOT = Path(__file__).resolve().parent
COMPILER = ROOT.parents[1]
NAME = "kotlin"
DISPLAY_NAME = "Kotlin"
SOURCE_ENDINGS = (".kt", ".kts")
MULTI_FILE = True
CORE_CONTRACT = 2
MAKE_PREFIX = "KOTLIN_FRONTEND"
ARCHIVE = "libziran-kotlin.a"
UNITS = ("parser.c", "script.c")
GUEST_SOURCES = ()
EXPORTS = ("kotlin_language", "kotlin_package_parse", "kotlin_parse")
REQUIRES = ("typescript",)
PORTABLE_REQUIRES = REQUIRES
USES_TREE = True
USES_JVM = True
RECORD_PROVIDERS = (
    COMPILER / "shared/jvm/library_records.py",
)
FIXTURES = (
    ("kotlin-text-conversions", "tests/TextConversions.kt",
     lambda p, o: "42\n42\n42\n42\n-128\nnull\nnull\n-2147483648\nnull\n35\nnull\n"
                  "true\nfalse\n0|-1|-1|3\nabc|def|g\nZX!\n"),
    ("kotlin-lines", "tests/Lines.kt", lambda p, o: "first\n\nraw\\n\n九\nfirst\n"),
    ("kotlin-shared-jvm", "tests/SharedJvm.kt",
     lambda p, o: "true\n2024-03-01\nwaozi.xyz\nandroid.view.View$MeasureSpec\n3\n"),
    ("kotlin-frontend", "tests/Division.kt",
     lambda p, o: "2h 5m\n0h 59m\n2\n-3 -3 3 0\n8\n-3\n3\n-2147483648\n2500000000\n"
                  "3.5 -3.5 3.5 3.5\nzero\n"),
    ("kotlin-script", "tests/Hours.kts", lambda p, o: "420\n"),
)


if __name__ == "__main__":
    tools = COMPILER / "tools/frontend_package.py"
    loader = {"__name__": "frontend_package", "__file__": str(tools)}
    exec(compile(tools.read_bytes(), str(tools), "exec"), loader)
    loader["package_main"](ROOT, __doc__)
