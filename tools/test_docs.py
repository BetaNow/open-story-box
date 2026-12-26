"""Every link and picture of the guides must exist, and every folder must be in English file names.

Run: python3 -m unittest tools/test_docs.py
"""
import glob
import os
import re
import unittest

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
LINK = re.compile(r"!?\[[^\]]*\]\(([^)\s]+)\)")


def pages():
    return sorted(glob.glob(os.path.join(ROOT, "*.md")) + glob.glob(os.path.join(ROOT, "docs", "*.md"))
                  + glob.glob(os.path.join(ROOT, ".github", "**", "*.md"), recursive=True))


def anchor(title):
    """The anchor GitHub gives to a title."""
    return re.sub(r"[^\w\- ]", "", re.sub(r"[`*]", "", title).lower()).strip().replace(" ", "-")


class DocsTest(unittest.TestCase):
    def test_links_and_pictures_exist(self):
        missing = []
        for page in pages():
            with open(page, encoding="utf-8") as f:
                text = re.sub(r"```.*?```", "", f.read(), flags=re.S)
            for target in LINK.findall(text):
                if re.match(r"(?:https?|mailto):", target):
                    continue
                path, _, fragment = target.partition("#")
                full = os.path.normpath(os.path.join(os.path.dirname(page), path)) if path else page
                if not os.path.exists(full):
                    missing.append(f"{os.path.relpath(page, ROOT)}: {target}")
                elif fragment and full.endswith(".md"):
                    with open(full, encoding="utf-8") as f:
                        if fragment not in [anchor(t) for t in re.findall(r"^#+ (.+)$", f.read(), re.M)]:
                            missing.append(f"{os.path.relpath(page, ROOT)}: {target} (no such title)")
        self.assertEqual(missing, [])

    def test_the_installation_page_is_published_by_hand_from_the_main_branch(self):
        """GitHub refuses to publish pages from a tag, and the page must not go online before its release."""
        def workflow(name):
            with open(os.path.join(ROOT, ".github", "workflows", name), encoding="utf-8") as f:
                return f.read()
        self.assertNotIn("deploy-pages", workflow("release.yml"))
        pages_yml = workflow("pages.yml")
        self.assertIn("deploy-pages", pages_yml)
        self.assertRegex(pages_yml, r"(?m)^on:\n  workflow_dispatch:")

    def test_every_picture_has_a_description(self):
        for page in pages():
            with open(page, encoding="utf-8") as f:
                self.assertNotIn("![](", f.read(), page)

    def test_every_guide_is_linked_from_the_readme(self):
        with open(os.path.join(ROOT, "README.md"), encoding="utf-8") as f:
            readme = f.read()
        for guide in glob.glob(os.path.join(ROOT, "docs", "[0-9]*.md")):
            self.assertIn("docs/" + os.path.basename(guide), readme)

    def test_files_named_in_the_guides_exist(self):
        """`shell/…`, `tools/…`, `firmware/…`, `web/…` between backquotes. <model> stands for each model."""
        missing = set()
        for page in pages():
            with open(page, encoding="utf-8") as f:
                for name in re.findall(r"`((?:shell|tools|firmware|web|installer|docs)/[\w./<>*-]+)`", f.read()):
                    for model in ("classic", "rugby", "football", "space") if "<model>" in name else ("",):
                        path = name.replace("<model>", model)
                        if not re.search(r"my-box|child_name", path) and not os.path.exists(os.path.join(ROOT, path)):
                            missing.add(f"{os.path.relpath(page, ROOT)}: {path}")
        self.assertEqual(sorted(missing), [])


if __name__ == "__main__":
    unittest.main()
