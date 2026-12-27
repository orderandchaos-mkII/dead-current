"""Stage the exact files referenced by the current Field Notes gallery for release."""
import argparse
import json
import os
from pathlib import Path
import shutil
from tempfile import TemporaryDirectory
import zipfile

from delivery import digest
from gallery import SITE, TAG, URL
from record import PACK, WORK


def identity(path):
    with path.open("rb") as source:
        return dict(size=path.stat().st_size, digest="sha256:" + digest(source))


def release(destination):
    if destination.exists():
        raise FileExistsError(destination)
    web = (SITE / "library.js").read_text().split("window.dcLibrary=", 1)[1]
    library = json.loads(web.strip().rstrip(";"))
    movies = json.loads((WORK / "catalog.json").read_text())["movies"]
    fields = ("id", "file", "download", "bytes", "frames")
    def manifest(items):
        return [tuple(i[k] for k in fields) for i in items]
    if library["release"] != URL or manifest(library["movies"]) != manifest(movies):
        raise ValueError("Rebuild Field Notes before staging a release")
    assets = {}
    for name in ("Dead-Current-Films.zip", "Dead-Current-Press-Kit.zip"):
        archive = WORK / name
        if identity(archive) != json.loads(archive.with_suffix(".checksum.json").read_text()):
            raise ValueError(name)
        assets[name] = archive
    with zipfile.ZipFile(WORK / "Dead-Current-Films.zip") as films:
        if sorted(films.namelist()) != sorted("Films/" + m["file"] for m in movies):
            raise ValueError("Film archive and gallery disagree")
        for movie in movies:
            name = movie["download"]
            path = PACK / movie["file"]
            if (Path(name).name != name or not name.endswith(".mp4") or name in assets
                    or not path.resolve().is_relative_to(PACK) or path.stat().st_size != movie["bytes"]):
                raise ValueError(name)
            with films.open("Films/" + movie["file"]) as zipped, path.open("rb") as original:
                if digest(zipped) != digest(original):
                    raise ValueError("Stale film archive for " + name)
            assets[name] = path
    with TemporaryDirectory(dir=destination.parent) as tmp:
        out = Path(tmp) / TAG
        out.mkdir()
        lines = []
        for name, source in sorted(assets.items()):
            target = out / name
            try:
                os.link(source, target)
            except OSError:
                shutil.copyfile(source, target)
            with target.open("rb") as stream:
                lines.append(digest(stream) + "  " + name + "\n")
        (out / "SHA256SUMS.txt").write_text("".join(lines))
        out.rename(destination)
    print(TAG, len(assets) + 1, "assets", destination)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("destination", type=Path, help="New directory for uploads")
    release(parser.parse_args().destination)
