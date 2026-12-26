import json
from record import WORK, PACK
from cuts import films

def clean():
    probes = json.loads((WORK/"probes.json").read_text())
    original = set()
    for film in films():
        movie = PACK/film.section/(film.name+".mp4")
        check = probes[movie.relative_to(PACK).as_posix()]
        if movie.stat().st_size!=check["bytes"] or film.frame!=check["frames"] or check["peak"] > -1:
            raise ValueError("Check "+movie.name+" before deleting the recording")
        for c in film.cuts:
            if c.source.is_relative_to(WORK/"edits"):
                original.add(c.source)
    total=0
    for path in sorted(original):
        if path.is_file() and path.suffix==".mp4":
            total+=path.stat().st_size
            path.unlink()
    print("Retired",len(original),"intermediate takes,",total,"bytes")

if __name__=="__main__":
    clean()
