#!/usr/bin/env python3
"""Build just one archive at a time and compare every unpacked entry with the originals."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import shutil
from tempfile import TemporaryDirectory
import zipfile

from record import PACK, WORK


def digest(source):
    return hashlib.file_digest(source, "sha256").hexdigest()


def archive(name, files, variant=None):
    out = WORK/(name+".zip")
    temp = out.with_suffix(".zip.part")
    size = sum(p.stat().st_size for p in files.values())
    if size+600*1024**2 > shutil.disk_usage(WORK).free:
        raise OSError("Insufficient free space for "+name)
    checks = {}
    try:
        with zipfile.ZipFile(temp, "w", compression=zipfile.ZIP_STORED) as z:
            for item, source in sorted(files.items()):
                allowed = source.resolve().is_relative_to(PACK) or (variant and source.resolve().is_relative_to(variant))
                if not source.is_file() or source.is_symlink() or not allowed:
                    raise ValueError(source)
                with source.open("rb") as stream:
                    checks[item] = digest(stream)
                info = zipfile.ZipInfo(item)
                info.external_attr = 0o100644 << 16
                info.file_size = source.stat().st_size
                with source.open("rb") as stream, z.open(info, "w") as entry:
                    shutil.copyfileobj(stream, entry, 1024**2)
        with zipfile.ZipFile(temp) as z:
            if sorted(z.namelist()) != sorted(files):
                raise ValueError("File list mismatch")
            for item, expected in checks.items():
                with z.open(item) as stream:
                    if digest(stream) != expected:
                        raise ValueError("Round-trip mismatch "+item)
        with temp.open("rb") as stream:
            record = dict(size=temp.stat().st_size, digest="sha256:"+digest(stream))
        temp.replace(out)
        out.with_suffix(".checksum.json").write_text(json.dumps(record)+"\n")
        print(name, len(checks), record)
    finally:
        temp.unlink(missing_ok=True)


def films():
    items = json.loads((WORK/"catalog.json").read_text())["movies"]
    files = {"Films/"+m["file"]:PACK/m["file"] for m in items}
    if len(files) != len(items) or not items or set(PACK.rglob("*.mp4")) != set(files.values()):
        raise ValueError("Review the film list before packing")
    archive("Dead-Current-Films", files)


def artwork():
    from gallery import delivery_files, library
    files = {k:v for k,v in delivery_files().items() if v.suffix != ".mp4"}
    data = json.loads((WORK/"catalog.json").read_text())
    with TemporaryDirectory(dir=WORK, prefix="press-") as tmp:
        work = Path(tmp)
        library(work/"library.js",data,"press")
        readme = files["README.md"].read_text()
        readme = readme.replace("Open **index.html** in a browser.",
            "Open **index.html** in a browser. Unzip Dead-Current-Films.zip and put the resulting **Films** "
            "folder next to index.html to watch the videos offline. Stills and guides work on their own.")
        for movie in data["movies"]:
            readme = readme.replace("]("+movie["file"]+")", "](Films/"+movie["file"]+")")
        (work/"README.md").write_text(readme)
        shots = "Guide/Shot-List.csv"
        (work/"Guide").mkdir()
        with files[shots].open("r",newline="") as src, (work/shots).open("w",newline="") as out:
            writer = csv.writer(out, lineterminator="\n")
            for row in csv.reader(src):
                if row[5].endswith(".mp4"):
                    row[5] = "Films/"+row[5]
                writer.writerow(row)
        for name in ("library.js","README.md",shots):
            files[name] = work/name
        archive("Dead-Current-Press-Kit", {"Dead-Current-Press-Kit/"+k:v for k,v in files.items()}, work)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("package", choices=["press", "films"])
    (films if parser.parse_args().package == "films" else artwork)()
