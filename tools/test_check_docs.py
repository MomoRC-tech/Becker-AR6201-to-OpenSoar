import contextlib
import io
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import check_docs  # noqa: E402


class CheckDocsTest(unittest.TestCase):
    def run_check(self, files):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            subprocess.run(["git", "init", "-q"], cwd=root, check=True)
            for name, content in files.items():
                p = root / name
                p.parent.mkdir(parents=True, exist_ok=True)
                p.write_text(content, encoding="utf-8")
            subprocess.run(["git", "add", "-A"], cwd=root, check=True)
            check_docs.collect_anchors.__defaults__[0].clear()
            buf = io.StringIO()
            with contextlib.redirect_stdout(buf):
                code = check_docs.main([], root=root)
            return code, buf.getvalue()

    def test_good_links(self):
        code, out = self.run_check({
            "a.md": "[b](b.md) [s](b.md#1--preparation) [t](#top)\n<a id=\"top\"></a>\n",
            "b.md": "## 1. \U0001F9F0 Preparation\n",
        })
        self.assertEqual(code, 0, out)

    def test_missing_file(self):
        code, out = self.run_check({"a.md": "x\n[b](nope.md)\n"})
        self.assertEqual(code, 1)
        self.assertIn("a.md:2: missing target 'nope.md'", out)

    def test_missing_anchor(self):
        code, out = self.run_check({"a.md": "[b](b.md#zzz)\n", "b.md": "# Hi\n"})
        self.assertEqual(code, 1)
        self.assertIn("missing anchor '#zzz'", out)

    def test_anchor_via_id_and_href(self):
        code, out = self.run_check({
            "a.md": '<a href="b.md#sec">x</a>\n',
            "b.md": '<a id="sec"></a>\n## Other\n',
        })
        self.assertEqual(code, 0, out)

    def test_duplicate_headings(self):
        code, out = self.run_check({
            "a.md": "[x](b.md#intro-1)\n",
            "b.md": "## Intro\n## Intro\n",
        })
        self.assertEqual(code, 0, out)

    def test_code_ignored(self):
        code, out = self.run_check({
            "a.md": "```\n[b](nope.md)\n```\nand `[c](nope2.md)` inline\n",
        })
        self.assertEqual(code, 0, out)

    def test_external_ignored(self):
        code, out = self.run_check({"a.md": "[x](https://example.com/a) [m](mailto:a@b.c)\n"})
        self.assertEqual(code, 0, out)


if __name__ == "__main__":
    unittest.main()
