"""Exercise the readable-export workflow without requiring a Ghidra install."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parent.parent
SCRIPT = ROOT / "tools/ghidra/organize_exports.py"


class ReadableExportTests(unittest.TestCase):
    def run_export(self, source, entries):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        directory = Path(temporary.name)
        (directory / "source.c").write_text(source)
        (directory / "source.h").write_text("typedef unsigned int uint;\n")
        (directory / "mapping.json").write_text(json.dumps(entries))
        result = subprocess.run([
            sys.executable, str(SCRIPT), "split", "--source", str(directory / "source.c"),
            "--header", str(directory / "source.h"), "--mapping", str(directory / "mapping.json"),
            "--out", str(directory / "out")], capture_output=True, text=True)
        return result, directory / "out"

    @staticmethod
    def entry(address, name, module):
        return dict(address=address, original_name="FUN_" + address,
                    name=name, subsystem=module, module=module,
                    confidence="verified", responsibility="Test fixture", evidence="Test fixture body")

    def test_preserves_bodies_and_groups_by_responsibility(self):
        source = '''#include "source.h"
int global_count;
// Header comment for first function.
int archive_read(int n)
{
    const char *message = "brace } and archive_write( must remain literal";
    /* ignored brace { */
    if (n) { return archive_write(n); }
    return 0;
}
// Second function.
unsigned int __fastcall
archive_write(
    int n)
{
    return n + global_count;
}
'''
        entries = [self.entry("00401000", "archive_read", "archive_read"),
                   self.entry("00402000", "archive_write", "archive_write")]
        result, out = self.run_export(source, entries)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn('const char *message = "brace } and archive_write( must remain literal";', (out / "archive_read.c").read_text())
        self.assertIn("return n + global_count;", (out / "archive_write.c").read_text())
        self.assertIn("unsigned int __fastcall\narchive_write(", (out / "archive_write.c").read_text())
        self.assertIn("int global_count;", (out / "globals.c").read_text())
        self.assertEqual(json.loads((out / "index.json").read_text())["function_count"], 2)

    def test_missing_function_rejects_incomplete_export_before_writing(self):
        entries = [self.entry("00401000", "archive_missing", "archive")]
        result, out = self.run_export("int present(void) { return 0; }\n", entries)
        self.assertNotEqual(result.returncode, 0)
        self.assertFalse(out.exists())

    def test_duplicate_function_rejected(self):
        entries = [self.entry("00401000", "read_byte", "io")]
        result, out = self.run_export("int read_byte(void) {return 1;}\nint read_byte(void) {return 2;}\n", entries)
        self.assertNotEqual(result.returncode, 0)
        self.assertFalse(out.exists())

    def test_unsafe_module_name_rejected(self):
        entries = [self.entry("00401000", "read_byte", "../../escape")]
        result, out = self.run_export("int read_byte(void) {return 1;}\n", entries)
        self.assertNotEqual(result.returncode, 0)
        self.assertFalse(out.exists())

    def test_reserved_globals_module_rejected(self):
        entries = [self.entry("00401000", "read_byte", "globals")]
        result, out = self.run_export("int read_byte(void) {return 1;}\n", entries)
        self.assertNotEqual(result.returncode, 0)
        self.assertFalse(out.exists())

    def test_unmapped_leading_function_rejected(self):
        entries = [self.entry("00402000", "read_byte", "io")]
        source = "int omitted(void) {return 0;}\nint read_byte(void) {return 1;}\n"
        result, out = self.run_export(source, entries)
        self.assertNotEqual(result.returncode, 0)
        self.assertFalse(out.exists())

    def test_regrouping_removes_only_previously_generated_stale_modules(self):
        entries = [self.entry("00401000", "read_byte", "old_io")]
        result, out = self.run_export("int read_byte(void) {return 1;}\n", entries)
        self.assertEqual(result.returncode, 0, result.stderr)
        (out / "user_notes.c").write_text("/* User notes: preserve. */\n")
        entries[0]["module"] = "new_io"
        directory = out.parent
        (directory / "mapping.json").write_text(json.dumps(entries))
        result = subprocess.run([
            sys.executable, str(SCRIPT), "split", "--source", str(directory / "source.c"),
            "--header", str(directory / "source.h"), "--mapping", str(directory / "mapping.json"),
            "--out", str(out)], capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertTrue((out / "new_io.c").exists())
        self.assertFalse((out / "old_io.c").exists())
        self.assertEqual((out / "user_notes.c").read_text(), "/* User notes: preserve. */\n")


if __name__ == "__main__":
    unittest.main()
