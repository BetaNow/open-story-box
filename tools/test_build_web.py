"""Tests of tools/build_web.py. Run: python3 -m unittest tools/test_build_web.py"""
import gzip
import os
import re
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import build_web  # noqa: E402


def write(root, rel, text):
    path = os.path.join(root, rel)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as f:
        f.write(text)
    return path


class Bundle(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = self.tmp.name
        write(self.root, "lib/shared.js", "export const PREFIX = 'Café';\n")  # check-release: allow
        write(self.root, "lib/a.js",
              "import { PREFIX } from './shared.js';\n"
              "function helper(x) { return x * 2; }\n"
              "export function double(x) { return helper(x); }\n"
              "export async function hello(n) { return `${PREFIX} ${n}`; }\n")
        write(self.root, "lib/b.js",
              "import { PREFIX as P } from './shared.js';\n"
              "function helper() { return 'b'; }\n"
              "export const label = P + helper();\n"
              "export class Box { name() { return 'box'; } }\n")
        write(self.root, "app.js",
              "import { double, hello } from './lib/a.js';\n"
              "import { label, Box } from './lib/b.js';\n"
              "const later = () => import('https://cdn.example/x.js');\n"
              "hello(double(21)).then((s) => console.log(s, label, new Box().name(), typeof later));\n")

    def tearDown(self):
        self.tmp.cleanup()

    def run_bundle(self):
        js = build_web.bundle(os.path.join(self.root, "app.js"))
        out = os.path.join(self.root, "bundle.mjs")
        with open(out, "w", encoding="utf-8") as f:
            f.write(js)
        return js, subprocess.run(["node", out], capture_output=True, text=True, check=True).stdout.strip()

    def test_bundle_runs_like_the_modules(self):
        js, out = self.run_bundle()
        self.assertEqual(out, "Café 42 Caféb box function")  # check-release: allow

    def test_shared_module_included_once_and_helpers_do_not_clash(self):
        js, _ = self.run_bundle()
        self.assertEqual(js.count("export const PREFIX") + js.count("const PREFIX = 'Café'"), 1)  # check-release: allow
        self.assertNotRegex(js, r"^\s*import\s*\{", "no static import left")

    def test_dynamic_import_untouched(self):
        js, _ = self.run_bundle()
        self.assertIn("import('https://cdn.example/x.js')", js)

    def test_unsupported_export_fails_loudly(self):
        write(self.root, "lib/c.js", "export default 3;\n")
        write(self.root, "app2.js", "import { x } from './lib/c.js';\n")
        with self.assertRaises(build_web.BuildError):
            build_web.bundle(os.path.join(self.root, "app2.js"))


class Page(unittest.TestCase):
    def test_inline_page(self):
        with tempfile.TemporaryDirectory() as root:
            write(root, "style.css", "body { color: red; }\n")
            write(root, "app.js", "document.title = 'ok';\n")
            index = write(root, "index.html",
                          '<!doctype html><html><head><link rel="stylesheet" href="style.css"></head>'
                          '<body><script type="module" src="app.js"></script></body></html>')
            html = build_web.inline_page(index)
            self.assertIn("<style>body { color: red; }", html)
            self.assertRegex(html, r'<script type="module">[\s\S]*document\.title = \'ok\'')
            self.assertNotIn('src="app.js"', html)
            self.assertNotIn('href="style.css"', html)

    def test_images_inlined(self):
        with tempfile.TemporaryDirectory() as root:
            index = write(root, "index.html", '<img src="img/a-b.webp" alt="x"><img src="blob:1">')
            os.makedirs(os.path.join(root, "img"))
            with open(os.path.join(root, "img", "a-b.webp"), "wb") as f:
                f.write(b"RIFF\x00\xff")
            html = build_web.inline_page(index)
            self.assertIn('<img src="data:image/webp;base64,UklGRgD/" alt="x">', html)
            self.assertIn('<img src="blob:1">', html)

    def test_header_and_size_limit(self):
        with tempfile.TemporaryDirectory() as root:
            out = os.path.join(root, "web_page.h")
            build_web.write_header(b"<p>Hello</p>", out)
            with open(out, encoding="utf-8") as f:
                text = f.read()
            self.assertIn("const uint8_t WEB_PAGE_GZ[] PROGMEM", text)
            n = int(re.search(r"WEB_PAGE_GZ_LEN = (\d+);", text).group(1))
            data = bytes(int(x, 16) for x in re.findall(r"0x([0-9a-f]{2})", text))
            self.assertEqual(len(data), n)
            self.assertEqual(gzip.decompress(data), b"<p>Hello</p>")
            with self.assertRaises(build_web.BuildError):
                build_web.write_header(os.urandom(400 * 1024), out)


if __name__ == "__main__":
    unittest.main()
