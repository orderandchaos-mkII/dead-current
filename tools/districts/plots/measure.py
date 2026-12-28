"""The same 2 m triangular height samples used by the game's terrain.hpp."""

from functools import lru_cache

import numpy as np
from land import district, scratch


@lru_cache(maxsize=2)
def heights(k):
    source = scratch / (district(k) + ".layout.bin")
    with source.open("rb") as f:
        assert f.read(8) == b"DCLY\5\0\0\0"
        return np.fromfile(f, dtype="<i2", count=513 * 513).astype("f4").reshape((513, 513))


def level(k, points):
    field = heights(k)
    coords = (np.asarray(points, dtype="f4") + 512) * 0.5
    x, z = np.moveaxis(np.clip(coords, 0, 512), -1, 0)
    i, j = np.minimum(x, 511).astype(int), np.minimum(z, 511).astype(int)
    u, v = (x - i).astype("f4"), (z - j).astype("f4")
    a, b, c, d = field[j, i], field[j, i + 1], field[j + 1, i], field[j + 1, i + 1]
    return np.where(u >= v, a + (b - a) * u + (d - b) * v, a + (d - c) * u + (c - a) * v) / 256


@lru_cache(maxsize=2)
def trunks(k):
    """Root positions and trunk widths come from the actual collision survey."""
    source = scratch / (district(k) + ".layout.bin")
    with source.open("rb") as f:
        assert f.read(8) == b"DCLY\5\0\0\0"
        f.seek(513 * 513 * 2, 1)

        def count():
            return int.from_bytes(f.read(4), "little")

        for _ in range(count()):
            f.seek(count(), 1)
        f.seek(count() * 28, 1)  # fixed blocks precede the trunks
        n = count()
        return np.fromfile(f, dtype="<f4", count=7 * n).reshape(n, 7)[:, :3]
