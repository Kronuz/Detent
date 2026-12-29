"""The import list's source reader by value (docs/mechanisms/operator-input-freeze.md, "Import
list"): each spelling of a /proc or /dev/fd path a source can write, as `file` lines read it
(`spells`), each initializer spelling rule 4 reads (`initializers`), and the `defines` line each
defined symbol falls under (`defines_line`).

test_path_pattern.py IMPORTS_PY
"""

from __future__ import annotations

import importlib.util
import sys

# (the list's path, a source, whether its literals spell the path). P3's fourteen ordinary spellings
# (paths_o3.cc, which GCC at -O3 writes into instruction immediates) first: each is spelled in the
# source as written, but case 12 (characters one at a time, C2) and case 14 (another name).
SPELLINGS = [
    ("/proc", 'std::fopen("/proc/self/environ", "r");', True),  # 1
    ("/proc", 'std::ifstream file(std::string("/proc/self/environ"));', True),  # 2
    ("/proc", 'std::string path = "/proc/self/cmdline";', True),  # 3
    ("/proc", 'char path[] = "/proc/self/cmdline";', True),  # 4
    (
        "/proc",
        'char directory[] = "/proc"; ::openat(::open(directory, O_RDONLY), "self/environ", 0);',
        True,
    ),  # 5
    (
        "/proc",
        'std::ifstream file(std::filesystem::path("/proc") / "self" / "environ");',
        True,
    ),  # 6
    (
        "/proc",
        '::open(("/proc/" + std::to_string(::getpid()) + "/environ").c_str(), O_RDONLY);',
        True,
    ),  # 7
    (
        "/proc",
        'std::ifstream file(std::filesystem::path("/") / "proc" / "self" / "environ");',
        True,
    ),  # 8
    ("/proc", 'constexpr std::string_view known = "/proc/self/environ";', True),  # 9
    (
        "/proc",
        'std::snprintf(path, sizeof path, "/proc/%d/cmdline", ::getpid());',
        True,
    ),  # 10
    (
        "/proc",
        'static const char words[] = "--proc/self/environ"; ::openat(root, words + 2, 0);',
        True,
    ),  # 11
    (
        "/proc",
        "std::array<char, 6> path{'/', 'p', 'r', 'o', 'c', '\\0'};",
        False,
    ),  # 12, C2
    ("/proc", 'std::string path = "/proc"; path += "/self/environ";', True),  # 13
    ("/proc", 'std::string variable = "XDG_STATE_HOME";', False),  # 14
    # Literals as the compiler reads them: joined, raw, escaped, prefixed, in a macro.
    ("/proc", 'const char* p = "/pr" "oc/self/environ";', True),
    ("/proc", 'const char* p = "/pr"\n  /* joined */ "oc";', True),
    ("/proc", 'const char* p = R"x(/proc/self/environ)x";', True),
    ("/proc", 'const char* p = "\\x2fproc\\057self";', True),
    ("/proc", 'const char* p = "\\160roc/self";', True),
    ("/proc", 'auto p = u8"/proc/self/auxv";', True),
    ("/proc", 'auto p = L"/proc";', True),
    ("/proc", '#define PROC_DIR "/proc"', True),
    ("/proc", 'const char* p = "/dev/../proc/self/environ";', True),
    ("/proc", 'const char* p = "//proc/1/environ";', True),
    ("/proc", 'const char* p = "proc/self/environ";', True),
    # Design r3 D17: a literal after any token, a path at an offset after an identifier character, a
    # NUL that ends the C string, and separators the kernel collapses.
    ("/proc", 'static const char* path() { return"/proc/self/environ"; }', True),  # s1
    ("/proc", '#define EMPTY\nstd::puts(EMPTY"/proc/self/cmdline");', True),  # s2
    (
        "/proc",
        'static const char kWords[] = "xproc/self/environ"; std::puts(kWords + 1);',
        True,
    ),  # s3
    ("/proc", 'char directory[] = "/proc\\0"; std::puts(directory);', True),  # s4
    ("/proc", 'const char* p = "x\\0/proc/self/environ";', True),
    ("/proc", 'const char* p = "xproc/thread-self/environ";', True),
    ("/proc", 'const char* p = "xproc/%d/environ";', True),
    ("/proc", 'const char* p = "/proc/./self//environ";', True),
    ("/dev/fd", 'const char* path = "/dev/./fd/0";', True),  # s9
    ("/dev/stdin", 'const char* path = "/dev//stdin";', True),  # s10
    ("/dev/fd", 'const char* path = "/dev/x/../fd/0";', True),
    ("/dev/stdin", 'const char* path = "xdev/stdin";', True),
    # C6 (freeze.md, "Limits"): what only the preprocessor makes. The reader reads tokens as written,
    # so a literal made by `#`, or joined from a macro's, is not read.
    ("/proc", "#define STR(x) #x\nstd::puts(STR(/proc/self/auxv));", False),  # s5, C6
    ("/proc", '#define ROOT "/pr"\nstd::puts(ROOT "oc/self/stat");', False),  # s6, C6
    # Not the path: another word, inside a word, not a literal.
    ("/proc", 'const char* p = "myproc/selfie";', False),
    ("/proc", 'const char* p = "/process";', False),
    ("/proc", 'const char* p = "/procfs/x";', False),
    ("/proc", 'const char* p = "sys/proc.h";', False),
    ("/proc", '// std::fopen("/proc/self/environ", "r");', False),
    ("/proc", '/* "/proc/self/environ" */', False),
    ("/proc", '#include "proc/self.h"', False),
    ("/proc", "int proc = 1; char c = '\"'; auto n = 1'000;", False),
    ("/proc", 'char c = \'"\'; const char* p = "x"; // "/proc"', False),
    ("/dev/fd", 'const char* p = "/dev/fd/../environ";', True),
    ("/dev/fd", 'const char* p = "/dev/fd";', True),
    ("/dev/fd", 'const char* p = "dev/fd/0";', True),
    ("/dev/fd", 'const char* p = "/dev/fd0";', False),
    ("/dev/fd", 'const char* p = "/dev/fdx/y";', False),
    ("/dev/fd", 'const char* p = "xdev/fd";', True),  # read from its second character
    ("/dev/stdin", 'std::ifstream in("/dev/stdin");', True),
    ("/dev/tty", 'int fd = ::open("/dev/tty", O_RDONLY);', True),
    ("/dev/tty", 'int fd = ::open("/dev/ttys000", O_RDONLY);', False),
]
# (a source, the initializers rule 4 reads in it)
INITIALIZERS = [
    (
        "__attribute__((constructor)) static void spy(int, char**, char**) {}",
        {"constructor"},
    ),
    (
        "__attribute__((constructor(200))) void spy(int, char**, char**) {}",
        {"constructor"},
    ),
    ("__attribute__((used, __constructor__)) void spy() {}", {"constructor"}),
    (
        "#define DETENT_INIT __attribute__((constructor))\nDETENT_INIT void spy() {}",
        {"constructor"},
    ),
    (
        "#define ATTRIBUTE(x) __attribute__((x))\nATTRIBUTE(constructor) void spy() {}",
        {"constructor"},
    ),
    ("[[gnu::constructor]] void spy(int, char**, char**) {}", {"constructor"}),
    (
        '__attribute__((section("__DATA,__mod_init_func"), used)) static void* placed = (void*)&spy;',
        {"__mod_init_func"},
    ),
    (
        '__attribute__((section(".init_array"))) static void (*placed)() = spy;',
        {".init_array"},
    ),
    (
        '__attribute__((section(".init_array.200"))) static void (*placed)() = spy;',
        {".init_array"},
    ),
    ('asm(".section .preinit_array");', {".preinit_array"}),
    ('asm(".section .ctors");', {".ctors"}),
    ("// __attribute__((constructor)) in a comment\nvoid spy() {}", set()),
    ("/* [[gnu::constructor]] */ void spy() {}", set()),
    ("int my_constructor = 0; void constructor_calls();", set()),
    ('const char* s = "the constructor runs";', set()),
    ('const char* s = "config.init_arrays";', set()),
    ("struct S { S(); }; S s;", set()),
    # Design r3 D16: Mach-O's section type makes a section of any name an initializer list.
    (
        '__attribute__((used, section("__DATA,__spy,mod_init_funcs"))) static void (*placed)(int, char**, char**) = spy;',
        {"mod_init_funcs"},
    ),
    (
        '__attribute__((section("__DATA,__x,__mod_init_funcs"))) static void* placed;',
        {"__mod_init_funcs"},
    ),
    # C6: an attribute pasted by `##` spells no `constructor` token.
    (
        "#define CAT(a, b) a##b\n__attribute__((CAT(constr, uctor))) static void spy() {}",
        set(),
    ),  # s8
]

# (a defined symbol's list name, the `defines` line it falls under)
DEFINES = [
    ("main", "main"),
    ("detent_cli::exec", "detent_cli::exec"),
    ("detent_cli::testing::text", "detent_cli::testing::"),
    ("detent_cli::testing::args", "detent_cli::testing::"),
    ("detent_cli::testing", None),
    ("detent_cli::executable", None),
    ("my::main", None),
]


def main(argv: list[str]) -> int:
    if len(argv) != 1:
        raise SystemExit("usage: test_path_pattern.py IMPORTS_PY")
    spec = importlib.util.spec_from_file_location("imports", argv[0])
    assert spec and spec.loader
    imports = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(imports)
    status = 0
    for path, source, expected in SPELLINGS:
        found = imports.spells(path, source)
        verdict = "PASS" if found == expected else "FAIL"
        status |= verdict == "FAIL"
        print(
            f"{verdict} file {path} in {source!r}: {'spelled' if found else 'not spelled'}"
        )
    lines = {"main": set(), "detent_cli::exec": set(), "detent_cli::testing::": set()}
    for name, expected in DEFINES:
        found = imports.defines_line(lines, name)
        verdict = "PASS" if found == expected else "FAIL"
        status |= verdict == "FAIL"
        print(f"{verdict} defines {name}: {found or 'no line'}")
    for source, expected in INITIALIZERS:
        found = imports.initializers(source)
        verdict = "PASS" if found == expected else "FAIL"
        status |= verdict == "FAIL"
        print(f"{verdict} init in {source!r}: {sorted(found) or 'none'}")
    return status


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
