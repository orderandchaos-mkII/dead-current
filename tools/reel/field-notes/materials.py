#!/usr/bin/env python3
"""Compare two matching passes through the game, preserving the lens and time code."""
from pathlib import Path
from tempfile import TemporaryDirectory

from record import PACK, QUIET, WORK, finish, run, video


def rainfall():
    # Use frame number for the edge so it hits the same mark in every shot.
    # Each side comes from the working game. No colour or gloss is added here.
    dry, rain = [WORK/"edits"/"Texture"/(name+".mp4") for name in ("Dry", "Rain")]
    wipe = "(.5-.52*cos(PI*clip((mod(N-1,180)-27)/124,0,1)))"
    audio = "(.5-.5*cos(PI*clip((mod(t,6)-.9)/4.13,0,1)))"
    graph = (
        "[0:v][2:v]overlay=0:0:repeatlast=1[d];[1:v][3:v]overlay=0:0:repeatlast=1[r];"
        f"[d][r]blend=all_expr='st(0,X/W-{wipe});if(lt(abs(ld(0)),.00087),"
        "if(eq(SW,1),223,128),if(lt(ld(0),0),B,A))',"
        "fade=in:d=0.2,fade=out:st=35.65:d=0.35[v];"
        f"[0:a]volume='if(isnan(t),0,1-{audio})':eval=frame[a0];"
        f"[1:a]volume='if(isnan(t),0,{audio})':eval=frame[a1];"
        "[a0][a1]amix=inputs=2:normalize=0,volume=1.26,afade=in:d=0.11,"
        "afade=out:st=35.65:d=0.35,asetpts=N/SR/TB,atrim=end_sample=1728000[a]"
    )
    with TemporaryDirectory(dir=WORK, prefix="rainfall-") as folder:
        movie = Path(folder)/"comparison.mp4"
        run(*QUIET, "-i", dry, "-i", rain, "-i", WORK/"cards/Dry.png", "-i", WORK/"cards/Rain.png",
            "-filter_complex_threads", "9", "-filter_complex", graph, "-map", "[v]", "-map", "[a]",
            *video(17, "11M", "medium"), "-c:a", "aac", "-b:a", "160k", "-ar", "48000", "-movflags",
            "+faststart", "-map_metadata", "-1", "-metadata", "title=Dead Current / After Rain", movie)
        finish(movie, PACK/"Textures/After-Rain.mp4")
    for intermediate in (dry, rain):
        intermediate.unlink()


if __name__ == "__main__":
    rainfall()
