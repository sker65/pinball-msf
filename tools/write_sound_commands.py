#!/usr/bin/env python3
"""Schreibt serial.txt / stopcmd.txt in ein PinSound-Soundset.

Quelle sind die Tabellen in Abschnitt 4 von docs/LIGHTSHOW.md: Spalte "Ordner"
(z. B. `voice/2404538148`, auch mehrere mit **und**), Spalte "Start (`serial.txt`)"
und, falls vorhanden, "Stop (`stopcmd.txt`)". Ein Ordner-Eintrag gilt für alle
Unterordner, deren Name mit <hash>- beginnt.

Aufruf:
    python3 tools/write_sound_commands.py "<Soundset-Ordner>" [--dry-run]

Die Dateien werden ohne Zeilenumbruch am Ende geschrieben (TILT!Audio liest
stopcmd.txt ungetrimmt). Eine Zelle "–" bedeutet: Datei entfernen, falls vorhanden.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
DOC = ROOT / "docs" / "LIGHTSHOW.md"
FOLDER_RE = re.compile(r"\b(music|jingle|single|sfx|voice)/(\d{10})\b")
CODE_RE = re.compile(r"`([^`]*)`")


def cells(line):
    return [c.strip() for c in line.strip().strip("|").split("|")]


def command(cell):
    m = CODE_RE.search(cell)
    return m.group(1) if m else None


def parse_tables(text):
    """liefert Liste von (kategorie, hash, start, stop); stop None = keine Spalte"""
    section = text.split("## 4. Befehle pro Sound", 1)[1].split("\n## 5.", 1)[0]
    rows, header = [], None
    for line in section.splitlines():
        if not line.startswith("|"):
            header = None
            continue
        c = cells(line)
        if c[0] == "ID":
            header = c
            continue
        if header is None or set(line) <= set("|-: "):
            continue
        col = {name: i for i, name in enumerate(header)}
        start_i = next(i for n, i in col.items() if n.startswith("Start"))
        stop_i = next((i for n, i in col.items() if n.startswith("Stop")), None)
        folders = FOLDER_RE.findall(c[col["Ordner"]])
        if not folders:
            continue
        start = command(c[start_i])
        stop = command(c[stop_i]) if stop_i is not None else None
        for cat, h in folders:
            rows.append((cat, h, start, stop, stop_i is not None, c[0]))
    return rows


def write(path, content, dry):
    if content is None:
        if path.exists():
            print(f"  entfernt {path}")
            if not dry:
                path.unlink()
        return 0
    if path.exists() and path.read_text(encoding="utf-8") == content:
        return 0
    print(f"  {path.parent.parent.name}/{path.parent.name}/{path.name}: {content}")
    if not dry:
        path.write_text(content, encoding="utf-8")
    return 1


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    dry = "--dry-run" in sys.argv
    if len(args) != 1:
        print(__doc__)
        sys.exit(2)
    soundset = pathlib.Path(args[0])
    rows = parse_tables(DOC.read_text(encoding="utf-8"))
    changed, missing, folders_done = 0, [], set()
    for cat, h, start, stop, has_stop, ids in rows:
        targets = sorted((soundset / cat).glob(f"{h}-*"))
        targets = [t for t in targets if t.is_dir()]
        if not targets:
            missing.append(f"{cat}/{h} ({ids})")
            continue
        for t in targets:
            if t in folders_done:
                print(f"WARNUNG: {t} steht mehrfach in der Tabelle")
            folders_done.add(t)
            changed += write(t / "serial.txt", start, dry)
            if has_stop:
                changed += write(t / "stopcmd.txt", stop, dry)
    print(f"{len(folders_done)} Ordner, {changed} Dateien {'würden geändert' if dry else 'geschrieben'}")
    if missing:
        print("nicht gefunden: " + ", ".join(missing))
    # Ordner im Soundset, die in keiner Tabelle vorkommen
    all_dirs = {d for cat in ("music", "jingle", "single", "sfx", "voice") for d in (soundset / cat).glob("*") if d.is_dir()}
    rest = sorted(str(d.relative_to(soundset)) for d in all_dirs - folders_done)
    if rest:
        print("ohne Eintrag: " + ", ".join(rest))


if __name__ == "__main__":
    main()
