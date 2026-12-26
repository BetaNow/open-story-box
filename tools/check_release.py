#!/usr/bin/env python3
"""Checks that nothing private or unfinished is about to be published.

    python3 tools/check_release.py [--private-words FILE] [PATH ...]

Looks for private words (one per line in FILE, which must stay outside the repository), home
network addresses, home folders, leftover French from the first prototype, photo metadata, and
files that must never be shared. In a git repository, only the files git would publish are read, unless
the folder itself is ignored by git (dist/, for example): then all of it is.

Prints one line per problem and exits with 1 if there is any, with 2 if there was nothing to check. A line that needs French on purpose
(a test with accents, for example) carries the marker "check-release: allow".
"""
import argparse
import io
import os
import re
import struct
import subprocess
import sys
import unicodedata
import zipfile

ALLOW = "check-release: allow"
LAN = re.compile(r"\b(?:192\.168|10\.\d{1,3})\.\d{1,3}\.\d{1,3}\b")
# "runner" builds the releases; "brnomac003" built the compiler and is in every ESP32 program.
HOME = re.compile(r"(?:/Users/|/home/|[A-Z]:\\Users\\)(?!(?:runner|brnomac003)\b)[\w.-]+")
# The age of the child a box was made for.
AGE = re.compile(r"\b\d+[- ]years?[- ]old\b", re.I)
FORBIDDEN = re.compile(r"(?:\.pyc|\.DS_Store|(?:^|/)(?:prenom|child_name)\.txt)$|(?:^|/)(?:ref|perso|personal|my-box)/")

# Third-party text we do not rewrite, and the word lists of this very check.
VENDORED = re.compile(r"^(?:firmware/lib/WebServer/|LICENSES?(?:/|$)|tools/fonts/|tools/(?:test_)?check_release\.py$)")

# One of these is enough.
FRENCH_STRONG = set("""
boite boites histoire histoires pochette pochettes annonce annonces reglage reglages ecran ecrans
bouton boutons poignee ballon epaisseur hauteur largeur profondeur rayon jeu fente rallonge prenom
partie essai essais fichier fichiers carte cartes reseau lancer exporter afficher verifie verifier
ajouter supprimer enregistre enregistrer envoi envoyer aucun aucune jamais toujours seulement mise
ligne lignes couleur couleurs
""".split())
# Two different ones on the same line are needed: some are also English or code.
FRENCH_WEAK = set("""
le la les un une des du de et est sont pour avec dans par sur sous pas ou qui que quand ce cette ces
sa ses leur leurs au aux il elle ne deux trois entre vers chaque toute toutes meme avant apres depuis
chez fait faut peut doit etre avoir
""".split())
CAMEL = re.compile(r"(?<=[a-z])(?=[A-Z])")
WORD = re.compile(r"[a-z]+")


def fold(text):
    """Lower case, without accents."""
    return "".join(c for c in unicodedata.normalize("NFD", text.lower()) if not unicodedata.combining(c))


URL = re.compile(r"https?://\S+")


def looks_french(line):
    line = URL.sub(" ", line)  # the pages of French shops
    words = set(WORD.findall(fold(CAMEL.sub(" ", line))))
    return bool(words & FRENCH_STRONG) or len(words & FRENCH_WEAK) >= 2


def image_metadata(data):
    """Name of the metadata block found in a JPEG, PNG or WebP file, or None."""
    if data[:2] == b"\xff\xd8":
        i = 2
        while i + 4 <= len(data) and data[i] == 0xFF and data[i + 1] != 0xDA:
            marker, size = data[i + 1], struct.unpack(">H", data[i + 2:i + 4])[0]
            if marker in (0xE1, 0xED, 0xFE):
                return {0xE1: "EXIF or XMP", 0xED: "IPTC", 0xFE: "comment"}[marker]
            i += 2 + size
    elif data[:8] == b"\x89PNG\r\n\x1a\n":
        i = 8
        while i + 8 <= len(data):
            size, kind = struct.unpack(">I", data[i:i + 4])[0], data[i + 4:i + 8]
            if kind in (b"eXIf", b"tEXt", b"iTXt", b"zTXt"):
                return kind.decode()
            i += 12 + size
    elif data[:4] == b"RIFF" and data[8:12] == b"WEBP":
        i = 12
        while i + 8 <= len(data):
            kind, size = data[i:i + 4], struct.unpack("<I", data[i + 4:i + 8])[0]
            if kind in (b"EXIF", b"XMP "):
                return kind.decode().strip()
            i += 8 + size + size % 2
    return None


def as_text(data):
    if b"\x00" in data[:4096]:
        return None
    try:
        return data.decode("utf-8")
    except UnicodeDecodeError:
        return None


def check_content(name, label, data, private, report):
    text = as_text(data)
    if text is None:
        # Binary: search the raw bytes, read as UTF-8 where possible.
        blob = data.decode("utf-8", errors="ignore")
        folded = fold(blob)
        if any(w in folded for w in private):
            report(f"{label}: private word")
        if HOME.search(blob):
            report(f"{label}: path to a home folder")
        kind = image_metadata(data)
        if kind:
            report(f"{label}: photo metadata ({kind})")
        return
    french = not VENDORED.search(name)
    for n, line in enumerate(text.splitlines(), 1):
        folded = fold(line)
        if any(w in folded for w in private):
            report(f"{label}:{n}: private word")
        if ALLOW in line:
            continue
        if LAN.search(line):
            report(f"{label}:{n}: home network address")
        if HOME.search(line):
            report(f"{label}:{n}: path to a home folder")
        if AGE.search(line):
            report(f"{label}:{n}: age of a child")
        if french and looks_french(line):
            report(f"{label}:{n}: looks French")


def check_file(root, name, private, report):
    if FORBIDDEN.search(name):
        report(f"{name}: forbidden file")
    if any(w in fold(name) for w in private):
        report("a file name contains a private word (run git ls-files to find it)")
    with open(os.path.join(root, name) if name else root, "rb") as f:
        data = f.read()
    label = name or root
    if data[:4] == b"PK\x03\x04":
        with zipfile.ZipFile(io.BytesIO(data)) as z:
            for item in z.namelist():
                check_content(name, f"{label} > {item}", z.read(item), private, report)
        return
    check_content(name, label, data, private, report)


def list_files(root):
    if os.path.isfile(root):
        return [""]
    r = subprocess.run(["git", "-C", root, "ls-files", "-co", "--exclude-standard", "-z"], capture_output=True)
    names = {n for n in r.stdout.decode("utf-8").split("\0") if n and os.path.isfile(os.path.join(root, n))}
    if r.returncode == 0 and names:
        return sorted(names)
    # not a repository, or a folder that git ignores, such as dist/: read all of it
    found = []
    for folder, _, files in os.walk(root):
        found += [os.path.relpath(os.path.join(folder, f), root).replace(os.sep, "/") for f in files]
    return sorted(found)


def main(argv=None):
    p = argparse.ArgumentParser(description="Checks that nothing private is about to be published.")
    p.add_argument("--private-words", metavar="FILE", help="words to refuse, one per line")
    p.add_argument("paths", nargs="*", default=["."], metavar="PATH")
    args = p.parse_args(argv)
    private = []
    if args.private_words:
        try:
            with open(args.private_words, encoding="utf-8") as f:
                private = [fold(w.strip()) for w in f if w.strip() and not w.startswith("#")]
        except OSError as err:
            print(f"cannot read the private words: {err.strerror}", file=sys.stderr)
            return 2
    problems = []
    count = 0
    for root in args.paths:
        for name in list_files(root):
            count += 1
            check_file(root, name, private, problems.append)
    if count == 0:
        print("nothing to check here", file=sys.stderr)
        return 2
    for line in problems:
        print(line)
    print(f"{count} files checked, {len(problems)} problems", file=sys.stderr)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
