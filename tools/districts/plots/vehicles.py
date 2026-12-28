"""Low speed plan envelopes, following the rear axle through constant-radius tangent arcs."""

import math

import numpy as np
import shapely as s
from land import flatcoords
from skin import axes2


def fillets(points, curve, step=0.2):
    P = np.array(points, float)
    dirs = np.diff(P, axis=0)
    lens = np.linalg.norm(dirs, axis=-1)
    dirs /= lens[:, None]
    head = 0.0
    result = []
    for i, (p, u, L) in enumerate(zip(P, dirs, lens)):
        phi = 0.0
        D = 0.0
        A = p + head * u
        if i + 1 < len(lens):
            v = dirs[i + 1]
            c = curve[i]
            phi = math.atan2(u[0] * v[1] - u[1] * v[0], u.dot(v))
            D = abs(c * math.tan(phi * 0.5))
        B = p + (L - D) * u
        assert L - head - D > -0.01, (i, round(L, 2), round(D + head, 2))
        result.extend(np.linspace(A, B, max(1, math.ceil((L - head - D) / step)), endpoint=False))
        if phi:
            O = B + np.sign(phi) * c * np.array([-u[1], u[0]])
            result.extend(
                O + (B - O) @ axes2(t).T
                for t in np.linspace(0, phi, max(3, math.ceil(abs(phi) * c / step)), endpoint=False)
            )
        head = D
    result.append(P[-1])
    arr = np.array(result)
    return arr[np.r_[True, np.linalg.norm(np.diff(arr, axis=0), axis=-1) > 0.001]]


def body(route, width=1.97, front=3.57, back=1.03):
    route = np.array(route)
    u = np.gradient(route, axis=0)
    u /= np.linalg.norm(u, axis=1)[:, None]
    w = np.c_[-u[:, 1], u[:, 0]] * width * 0.5
    p = route + u * front
    q = route - u * back
    return s.polygons(np.stack([p + w, p - w, q - w, q + w], axis=1))


def reserve(m, axles, label, span=2.0, front=3.58, back=1.07):
    fleet = body(axles, span, front, back)
    swept = s.union_all(fleet).simplify(0.024)
    m.load.append(
        dict(
            name=label,
            w=span,
            length=round(front + back, 2),
            route=flatcoords(axles),
            cover=m.geometry(swept),
            nose=front,
            tail=back,
        )
    )
    return swept


def pathwash():
    return fillets(
        [
            (-137.03, -361.74),
            (-132.42, -350.65),
            (-142.54, -344.62),
            (-142.54, -313.11),
            (-117.21, -313.11),
            (-108.37, -305.44),
            (-95.42, -305.44),
            (-95.42, -295.09),
        ],
        [5.5, 4.95, 7.44, 8.1, 7.3, 5.68],
        0.1,
    )
