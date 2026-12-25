"""Every check of tools/ci.py finds its mistake: each test breaks a small repository in one way."""
import os
import re
import shutil
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import ci  # noqa: E402
import progress  # noqa: E402

GOOD = {
    "analysis/functions.csv": "entry,size,name\n0x401000,16,A\n0x401010,16,B\n0x4c0000,16,LibraryFunction\n",
    "analysis/functions_extra.csv": "entry,size,note\n0x401020,8,C\n",
    "analysis/globals.csv": "address,name,type,evidence\n0x500000,g_one,int,x\n0x500004,Game::two,int,x\n",
    "analysis/modules.csv": 'name,start,end,description\nAll,0x401000,0x402000,"one, two"\n',
    "analysis/fields.csv": "class,offset,slot,old,new,evidence\nGame,0x4,,unk4,two,x\n",
    "analysis/names.csv": "old,new,kind,evidence\nDAT_00500000,g_one,int,x\n",
    "analysis/api_callsites.csv": "site,form,redirect_slot,api\n0x401004,call,0x59b2f8,winmm.dll!timeGetTime\n",
    "analysis/PROGRESS-REPORT.md": f"# Report\n\n{progress.BEGIN}\n{progress.END}\n",
    "include/game.h": "#ifndef GAME_H\n#define GAME_H\nstruct Game { static int two; };\nextern int g_one;\n#endif\n",
    "src/a.cpp": '#include "game.h"\n'
                 "// FUNCTION: RALLYTROPHY 0x401000\nint A()\n{\n    return g_one;\n}\n\n"
                 "// NONMATCHING: RALLYTROPHY 0x401010\nint B()\n{\n    return 1;\n}\n\n"
                 "// asm-kept: fxch schedule\n// FUNCTION: RALLYTROPHY 0x401020\nvoid C()\n{\n    __asm {\n        rdtsc\n    }\n}\n",
    "README.md": "# Game\n\n[report](analysis/PROGRESS-REPORT.md#progress), [web](https://example.com/x), `a[i](b.c)`\n",
    "tools/ok.py": "print(1)\n",
}


class Checks(unittest.TestCase):
    def setUp(self):
        self.root = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, self.root)
        for path, text in GOOD.items():
            self.write(path, text)
        text, image = ci.with_root(self.root, progress.summary)
        self.write("analysis/PROGRESS-REPORT.md", f"# Report\n\n{progress.BEGIN}\n{text}\n{progress.END}\n")
        self.write("analysis/progress.svg", image)

    def write(self, path, data):
        full = os.path.join(self.root, path)
        os.makedirs(os.path.dirname(full), exist_ok=True)
        with open(full, "wb") as f:
            f.write(data if isinstance(data, bytes) else data.encode())

    def edit(self, path, old, new):
        text = ci.text_of(self.root, path)
        self.assertIn(old, text)
        self.write(path, text.replace(old, new, 1))

    def finds(self, check, *expected):
        """The check has exactly these findings: [(path, line, part of the text)]."""
        found = ci.CHECKS[check](self.root)[0]
        self.assertEqual([(f.path, f.line) for f in found], [(p, n) for p, n, _ in expected], found)
        for f, (_, _, part) in zip(found, expected):
            self.assertIn(part, f.text)
        return found

    def test_good_tree_is_clean(self):
        for name in ci.CHECKS:
            with self.subTest(name):
                try:
                    self.finds(name)
                except ci.Missing as reason:
                    self.skipTest(str(reason))

    # hygiene
    def test_game_file_by_name(self):
        self.write("docs/logo.TGA", b"x")
        self.finds("hygiene", ("docs/logo.TGA", 0, "game content"))

    def test_renamed_program_and_binary(self):
        self.write("docs/a.txt", b"MZ\x90 program")
        self.write("docs/b.txt", b"text\0text")
        self.finds("hygiene", ("docs/a.txt", 0, "program"), ("docs/b.txt", 0, "binary"))

    def test_large_file(self):
        self.write("docs/a.txt", b"x" * (ci.SIZE_LIMIT + 1))
        self.finds("hygiene", ("docs/a.txt", 0, "limit"))

    def test_product_key_is_found_and_not_printed(self):
        key = "-".join(["ab12", "0c3d", "9f9f", "1234"])
        self.write("docs/a.md", f"one\nkey: {key}\nuuid 01234567-89ab-cdef-0123-456789abcdef\nthis-that-with-from\n")
        found = self.finds("hygiene", ("docs/a.md", 2, "product key"))
        self.assertNotIn(key, str(found))

    def test_token(self):
        self.write("docs/a.md", "gh" + "p_" + "a1B2" * 9 + "\n-----BEGIN RSA PRIVATE" + " KEY-----\n")
        self.finds("hygiene", ("docs/a.md", 1, "token"), ("docs/a.md", 2, "private key"))

    def test_personal_paths(self):
        self.write("docs/a.md", "/home" + "/someone/x\n/var/home" + "/someone\nC:\\Users" + "\\Someone\n/tmp/" + "claude-1/x\n/home/<name>\n")
        self.finds("hygiene", *[("docs/a.md", n, "path in a") for n in (1, 2, 3, 4)])

    def test_conflict_marker(self):
        self.write("docs/a.md", "Title\n=======\n" + "<" * 7 + " HEAD\na\n" + ">" * 7 + " main\n")
        self.finds("hygiene", ("docs/a.md", 3, "conflict"), ("docs/a.md", 5, "conflict"))

    # markers
    def test_unknown_address(self):
        self.edit("src/a.cpp", "0x401010", "0x401011")
        self.finds("markers", ("src/a.cpp", 8, "not in functions.csv"), ("analysis/functions.csv", 3, "0x401010 has no marker"))

    def test_second_marker(self):
        self.write("src/b.cpp", "// FUNCTION: RALLYTROPHY 0x401000\nint A2()\n{\n}\n")
        self.finds("markers", ("src/b.cpp", 1, "second"))

    def test_disabled_marker(self):
        self.edit("src/a.cpp", "// NONMATCHING", "#if 0\n// NONMATCHING")
        self.edit("src/a.cpp", "// asm-kept", "#endif\n// asm-kept")
        self.finds("markers", ("src/a.cpp", 9, "inside #if 0"), ("analysis/functions.csv", 3, "no marker"))

    def test_marker_without_definition(self):
        self.edit("src/a.cpp", "int A()\n{\n    return g_one;\n}\n", "")
        self.finds("markers", ("src/a.cpp", 2, "no definition"))

    def test_marker_in_header(self):
        self.edit("include/game.h", "extern", "// FUNCTION: RALLYTROPHY 0x4c0000\nextern")
        self.finds("markers", ("include/game.h", 4, "in a header"))

    # asm
    def test_untagged_body(self):
        self.edit("src/a.cpp", "// asm-kept: fxch schedule\n", "")
        self.finds("asm", ("src/a.cpp", 14, "0x401020"))

    def test_naked_bytes(self):
        self.edit("src/a.cpp", "    return g_one;", "    __asm _emit 0c3h")
        self.finds("asm", ("src/a.cpp", 2, "0x401000"))

    def test_untagged_helper_and_baseline(self):
        helper = "inline void Turn(float* p)\n{\n    __asm {\n        fld a\n        fxch\n        fstp b\n    }\n}\n"
        self.write("include/turn.h", helper + "inline int Round(float v)\n{\n    int r;\n    __asm { fld v }\n    __asm { fistp r }\n    return r;\n}\n")
        self.finds("asm", ("include/turn.h", 1, "Turn"))
        self.write("tools/ci_baseline.txt", "# old\nasm-helper Turn   # why\n")
        self.finds("asm")
        self.write("include/turn.h", "// asm-kept: fxch\n" + helper)
        self.finds("asm")
        self.assertIn("no longer needed in ci_baseline.txt: asm-helper Turn", ci.check_asm(self.root)[1])

    def test_untagged_macro(self):
        self.write("include/turn.h", "#define TURN() \\\n    __asm fld a \\\n    __asm fxch \\\n    __asm fstp b\n")
        self.finds("asm", ("include/turn.h", 1, "TURN"))

    # includes
    def test_missing_header(self):
        self.edit("src/a.cpp", "game.h", "gone.h")
        self.finds("includes", ("src/a.cpp", 1, "gone.h"))

    def test_unbalanced_conditionals(self):
        self.edit("include/game.h", "#endif\n", "")
        self.write("src/b.cpp", "#endif\n")
        self.finds("includes", ("include/game.h", 1, "without #endif"), ("src/b.cpp", 1, "without #if"))

    # compile
    def compiles(self, *expected):
        try:
            return self.finds("compile", *expected)
        except ci.Missing as reason:
            self.skipTest(str(reason))

    def test_broken_source_and_header(self):
        self.edit("src/a.cpp", "return g_one;", "return g_two;")
        self.edit("include/game.h", "extern int", "extern Unknown* g_x;\nextern int")
        self.write("src/b.cpp", '#include "game.h"\n')     # reads the same header: one finding
        self.write("src/c.c", "int f(void) { return }\n")
        self.compiles(("include/game.h", 4, "Unknown"), ("src/a.cpp", 5, "g_two"), ("src/c.c", 1, "expected expression"))

    def test_broken_layout_check(self):
        size = "#include <string>\n#include <vector>\nstruct S { std::string s; std::vector<int> v; };\n" \
               "#ifdef RT_LAYOUT_CHECKS\ntypedef char S_check[sizeof(S) == %s ? 1 : -1];\n#endif\n"
        self.write("src/b.cpp", size % "0x20")
        self.compiles()
        self.write("src/b.cpp", size % "0x24")
        self.compiles(("src/b.cpp", 5, "layout check"))

    def test_accepted_compile_finding(self):
        self.edit("src/a.cpp", "return g_one;", "return g_two;")
        self.write("tools/ci_baseline.txt", "compile src/a.cpp use of undeclared identifier 'g_two'   # why\n")
        self.compiles()
        self.edit("src/a.cpp", "g_two", "g_one")
        self.compiles()
        self.assertIn("no longer needed in ci_baseline.txt: compile src/a.cpp", ci.check_compile(self.root)[1])

    def test_missing_compiler(self):
        path = os.environ["PATH"]
        self.addCleanup(os.environ.__setitem__, "PATH", path)
        os.environ["PATH"] = self.root
        with self.assertRaises(ci.Missing):
            ci.check_compile(self.root)

    # tables
    def test_unquoted_comma(self):
        self.edit("analysis/modules.csv", '"one, two"', "one, two")
        self.finds("tables", ("analysis/modules.csv", 2, "5 fields"))

    def test_bad_address_size_and_order(self):
        self.write("analysis/functions.csv", "entry,size,name\n0x401010,16,B\n0x401000,x,A\n401020,1,C\n")
        self.finds("tables", ("analysis/functions.csv", 3, "size"), ("analysis/functions.csv", 3, "order"),
                   ("analysis/functions.csv", 4, "not an address"))

    def test_duplicate_address(self):
        self.edit("analysis/functions_extra.csv", "0x401020,8,C\n", "0x401020,8,C\n0x401020,9,D\n")
        self.finds("tables", ("analysis/functions_extra.csv", 3, "also in line 2"))

    def test_missing_column(self):
        self.edit("analysis/globals.csv", "address", "addr")
        self.finds("tables", ("analysis/globals.csv", 1, "no column address"))

    def test_renamed_global(self):
        self.edit("include/game.h", "g_one", "g_first")
        self.edit("src/a.cpp", "g_one", "g_first")
        self.finds("tables", ("analysis/globals.csv", 2, "g_one"))

    def test_empty_module_range(self):
        self.edit("analysis/modules.csv", "0x402000", "0x401000")
        self.finds("tables", ("analysis/modules.csv", 2, "not below"))

    # links, progress, tools
    def test_broken_link(self):
        self.edit("README.md", "PROGRESS-REPORT.md", "GONE.md")
        self.finds("links", ("README.md", 3, "GONE.md"))

    def test_stale_progress(self):
        self.edit("src/a.cpp", "NONMATCHING", "FUNCTION")
        self.finds("progress", ("analysis/PROGRESS-REPORT.md", 3, "out of date"), ("analysis/progress.svg", 0, "out of date"))

    def test_progress_ignores_the_date(self):
        text = ci.text_of(self.root, "analysis/PROGRESS-REPORT.md")
        self.write("analysis/PROGRESS-REPORT.md", re.sub(r"_Updated \S+", "_Updated 2001-11-16", text))
        self.finds("progress")

    def test_broken_tools(self):
        self.write("tools/bad.py", "x = 1\ndef f(:\n")
        self.write("tools/bad.sh", "#!/bin/sh\nif true; then\n")
        self.write("tools/tests/test_x.py", "import unittest\nclass T(unittest.TestCase):\n    def test_x(self): self.fail()\n")
        stderr, sys.stderr = sys.stderr, open(os.devnull, "w")     # the output of the failing test
        try:
            found = ci.check_tools(self.root)[0]
        finally:
            sys.stderr.close()
            sys.stderr = stderr
        self.assertEqual([f.path for f in found], ["tools/bad.py", "tools/bad.sh", "tools/tests"], found)
        self.assertEqual(found[0].line, 2)


if __name__ == "__main__":
    unittest.main()
