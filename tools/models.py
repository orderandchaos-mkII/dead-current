#!/usr/bin/env python3
"""Optional offline audits and single-plate Meshy T2.5 authoring for Dead Current."""

import argparse
import base64
import fcntl
import hashlib
import http.client
import json
import math
import os
from pathlib import Path
import re
import struct
import sys
import tempfile
import time
from urllib.parse import urlsplit
import zlib


ROOT = Path(__file__).resolve().parents[1]
QUEUE = "https://queue.fal.run"
APP = QUEUE + "/meshy/t2.5"
ENDPOINT = APP + "/image-to-3d"
MIB = 1024 * 1024
MAX_GLB = 128 * MIB
TARGET = 6000
# Only reviewed, isolated assets. Never interpret a name as a path or accept a scene.
PROPS = {"terminal": 900, "television": 700, "generator": 1100, "fuel-pump": 900,
         "vent-box": 600, "mains": 450, "relay-shell": 1200, "vesper": 2400,
         "drum": 320, "pipe-elbow": 500, "service-lamp": 560, "parts-rack": 1500,
         "runner-duffel": 1400, "watch-case": 1100, "watch-coffer": 1600,
         "pump-case": 950, "freight-bin": 1200}
CREATURES = "bell choir hart hollow listener moth porter toll undertide".split()
PLATES = {
    "authority": "breaker collector constable inspector marsh-patrol signalman".split(),
    "characters": "courier lamplighter linekeeper mire-runner switchback warden".split() + CREATURES,
    "ink-traders": "ion mara vale".split(),
    "prop-studies": list(PROPS),
}


class Error(Exception):
    """Only messages constructed locally are safe to display."""


class NotSubmitted(Error):
    """No POST was sent, or the queue explicitly declined the request."""


def require(condition, message):
    if not condition:
        raise Error(message)


def available():
    plates = {}
    for folder, names in PLATES.items():
        for name in names:
            path = ROOT / "art" / folder / (name + ".png")
            if path.is_file() and path.resolve() == path:
                plates[name] = path
    return plates


def read_file(path, limit):
    require(path.is_file() and path.stat().st_size <= limit, "Missing or oversized file.")
    with path.open("rb") as source:
        data = source.read(limit + 1)
    require(0 < len(data) <= limit, "Empty or oversized file.")
    return data


def check_png(data, *, prop=False):
    """Check the source and decompression bounds without editing the artwork."""
    bad = ("Expected a standalone RGBA prop PNG." if prop else
           "Expected an intact, non-interlaced RGB or RGBA portrait PNG.")
    require(data.startswith(b"\x89PNG\r\n\x1a\n"), bad)
    offset = 8
    stream = bytearray()
    while offset + 12 <= len(data):
        size, kind = struct.unpack_from(">I4s", data, offset)
        end = offset + 8 + size
        require(end + 4 <= len(data), bad)
        require(zlib.crc32(data[offset + 4:end]) == struct.unpack_from(">I", data, end)[0], bad)
        if offset == 8:
            require(kind == b"IHDR" and size == 13, bad)
            width, height, depth, color, comp, filt, interlace = struct.unpack_from(">IIBBBBB", data, 16)
            require(0 < min(width, height) and max(width, height) <= 4096 and depth == 8, bad)
            require((color == 6) if prop else (width < height and color in (2, 6)), bad)
            require(comp == filt == interlace == 0, bad)
            stride = 1 + width * (3 if color == 2 else 4)
        elif kind == b"IDAT":
            stream.extend(data[offset + 8:end])
        elif kind == b"IEND":
            require(end + 4 == len(data) and size == 0, bad)
            decoder = zlib.decompressobj()
            try:
                pixels = decoder.decompress(stream, height * stride + 1)
            except zlib.error:
                raise Error(bad) from None
            require(decoder.eof and not decoder.unused_data and len(pixels) == height * stride, bad)
            require(max(pixels[::stride]) <= 4, bad)
            return width, height
        else:
            require(kind not in (b"IHDR", b"acTL"), bad)
        offset = end + 4
    raise Error(bad)


def audit_glb(data):
    """Count real triangle primitives, including interleaved/shared POSITION data."""
    bad = "Invalid or unsupported GLB. Expected self-contained glTF 2.0 triangle meshes."

    def check(condition):
        require(condition, bad)

    def uint(n):
        check(type(n) is int and n >= 0)
        return n

    def get(array, index):
        check(type(array) is list and uint(index) < len(array))
        return array[index]

    try:
        check(28 <= len(data) <= MAX_GLB)
        check(struct.unpack_from("<4sII", data) == (b"glTF", 2, len(data)))
        n, chunk = struct.unpack_from("<I4s", data, 12)
        check(chunk == b"JSON" and 0 < n <= 8 * MIB and n % 4 == 0)
        doc = json.loads(data[20:20 + n].decode("utf-8"))
        check(doc["asset"]["version"] == "2.0" and len(doc["buffers"]) == 1)
        m, chunk = struct.unpack_from("<I4s", data, 20 + n)
        check(chunk == b"BIN\0" and m % 4 == 0 and len(data) == 28 + n + m)
        buf = doc["buffers"][0]
        length = uint(buf["byteLength"])
        check("uri" not in buf and 0 <= m - length <= 3)
        binary = memoryview(data)[28 + n:]
        views = doc["bufferViews"]
        for view in views:
            check(uint(view["buffer"]) == 0 and uint(view["byteLength"]) > 0)
            check(uint(view.get("byteOffset", 0)) + view["byteLength"] <= length)
            check("EXT_meshopt_compression" not in view.get("extensions", {}))
        for image in doc.get("images", []):
            check("uri" not in image)
            get(views, image["bufferView"])

        def accessor(index, positions):
            a = get(doc["accessors"], index)
            check("sparse" not in a and not a.get("normalized", False))
            view = get(views, a["bufferView"])
            count = uint(a["count"])
            component = uint(a["componentType"])
            if positions:
                check(a["type"] == "VEC3" and component == 5126)
                fmt = struct.Struct("<fff")
            else:
                check(a["type"] == "SCALAR" and "byteStride" not in view)
                fmt = struct.Struct({5121: "<B", 5123: "<H", 5125: "<I"}[component])
            stride = uint(view.get("byteStride", fmt.size))
            align = 4 if positions else fmt.size
            offset = uint(a.get("byteOffset", 0))
            start = view.get("byteOffset", 0) + offset
            check(0 < count <= 3_000_000 and fmt.size <= stride <= 252)
            check(offset % align == start % align == stride % align == 0)
            check(offset + stride * (count - 1) + fmt.size <= view["byteLength"])
            return count, (fmt.unpack_from(binary, start + i * stride) for i in range(count))

        positions = {}
        vertices = indices = corners = 0
        for mesh in doc["meshes"]:
            check(mesh["primitives"])
            for prim in mesh["primitives"]:
                check(prim.get("mode", 4) == 4 and "KHR_draco_mesh_compression" not in prim.get("extensions", {}))
                pos = uint(prim["attributes"]["POSITION"])
                if pos not in positions:
                    count, values = accessor(pos, True)
                    vertices += count
                    check(vertices <= 3_000_000 and all(math.isfinite(v) for xyz in values for v in xyz))
                    positions[pos] = count
                count = positions[pos]
                if "indices" in prim:
                    count, values = accessor(prim["indices"], False)
                    indices += count
                    check(indices <= 3_000_000 and all(i < positions[pos] for i, in values))
                check(count % 3 == 0)
                corners += count
        check(corners > 0)
        return {"vertices": vertices, "indices": indices, "triangles": corners // 3}
    except (KeyError, TypeError, IndexError, ValueError, AttributeError, RecursionError, struct.error):
        raise Error(bad) from None


def report(counts, target=None):
    print("{vertices:,} vertices, {indices:,} indices, {triangles:,} triangles.".format(**counts))
    if target and counts["triangles"] > target:
        print("Above the requested target. Review and simplify the mesh before use.")


def credentials():
    names = ("FAL_API_KEY", "FAL_KEY")
    key = next((os.environ[k] for k in names if os.environ.get(k)), "")
    path = ROOT / ".env"
    if not key and path.is_file() and not path.is_symlink():
        for line in read_file(path, 64 * 1024).decode("utf-8").splitlines():
            match = re.fullmatch(r"""\s*(?:export\s+)?(?:FAL_API_KEY|FAL_KEY)\s*=\s*(["']?)([^\s"']+?)\1(?:\s+#.*)?\s*""", line)
            if match:
                key = match[2]
                break
    require(re.fullmatch(r"[A-Za-z0-9._:+/=-]{1,1024}", key), "Set FAL_API_KEY or FAL_KEY in your environment or project .env.")
    return key


def queue_urls(request_id, receipt):
    require(isinstance(request_id, str) and re.fullmatch(r"[A-Za-z0-9_-]{1,128}", request_id),
            "Invalid queue request ID. Check fal history.")
    for app in (APP, ENDPOINT, QUEUE + "/meshy"):
        response = app + "/requests/" + request_id
        status = response + "/status"
        if receipt.get("response_url", response) == response and receipt.get("status_url", status) == status:
            return {"request_id": request_id, "response_url": response, "status_url": status}
    raise Error("Unexpected queue URLs. Check fal history before any retry.")


def fetch(url, key=None, payload=None):
    """No redirects. Only the queue receives authorization or a request body."""
    bad = "Refused an unexpected queue or download address."
    require(isinstance(url, str) and re.fullmatch(r"[!-~]+", url) and "\\" not in url, bad)
    parsed = urlsplit(url)
    host = parsed.netloc
    require(parsed.scheme == "https" and not parsed.fragment and parsed.path.startswith("/"), bad)
    if key:
        require(host == "queue.fal.run" and not parsed.query, bad)
    else:
        require(not payload and re.fullmatch(r"(?:[a-z0-9-]+\.)*fal\.media|assets\.meshy\.ai", host), bad)
    headers = {"Authorization": "Key " + key} if key else {}
    if payload:
        headers["Content-Type"] = "application/json"
    conn = http.client.HTTPSConnection(host, timeout=60)
    try:
        if payload:
            # Distinguish a DNS/TLS failure from a dropped reply after upload.
            try:
                conn.connect()
            except OSError:
                raise NotSubmitted("Could not connect to the queue. No job was sent.") from None
        address = parsed.path + ("?" + parsed.query if parsed.query else "")
        conn.request("POST" if payload else "GET", address, body=payload, headers=headers)
        response = conn.getresponse()
        if payload and response.status in (400, 401, 402, 403, 404, 405, 413, 415, 422, 429):
            raise NotSubmitted(f"Queue declined this submission with HTTP {response.status}.")
        require(200 <= response.status < 300, f"Service returned HTTP {response.status}. No redirects followed.")
        limit = MIB if key else MAX_GLB
        content = response.read(limit + 1)
        require(0 < len(content) <= limit, "Invalid response length.")
    finally:
        conn.close()
    if not key:
        return content
    record = json.loads(content)
    require(isinstance(record, dict), "Invalid response from the model service.")
    return record


def save(path, data):
    """Never leave a partial GLB or partial receipt in place."""
    if isinstance(data, dict):
        data = (json.dumps(data, indent=2) + "\n").encode()
    fd, name = tempfile.mkstemp(dir=path.parent)
    try:
        with os.fdopen(fd, "wb") as tmp:
            tmp.write(data)
            tmp.flush()
            os.fsync(tmp.fileno())
        os.replace(name, path)
        directory = os.open(path.parent, os.O_RDONLY)
        try:
            os.fsync(directory)
        finally:
            os.close(directory)
    finally:
        Path(name).unlink(missing_ok=True)


def collect(receipt, key):
    deadline = time.monotonic() + 1800
    previous = None
    while time.monotonic() < deadline:
        status = fetch(receipt["status_url"], key).get("status")
        require(status in ("IN_QUEUE", "IN_PROGRESS", "COMPLETED"), "Unexpected job state. Check fal history.")
        if status != previous:
            print(status.replace("_", " ").capitalize(), flush=True)
            previous = status
        if status == "COMPLETED":
            result = fetch(receipt["response_url"], key)
            model = result.get("model_glb")
            if not isinstance(model, dict) or not model.get("url"):
                model = (result.get("model_urls") or {}).get("glb")
            require(isinstance(model, dict) and model.get("url"), "No GLB in the response. Check fal history.")
            return fetch(model["url"])
        time.sleep(5)
    raise Error("Still waiting after 30 minutes. Repeat the same command to resume.")


def submit(args, png, options, output, journal):
    # A lost POST reply is ambiguous. Journal the intent before sending a byte
    # and require recovery by ID instead of risking a second billable job.
    digest = hashlib.sha256(ENDPOINT.encode() + json.dumps(options, sort_keys=True).encode() + png).hexdigest()
    state = {"sha256": digest}
    if journal.exists():
        state = json.loads(read_file(journal, 4096))
        require(state["sha256"] == digest, "Plate or options changed. Review the original job in fal history.")
        if state.get("request_id"):
            require(not args.request_id or args.request_id == state["request_id"], "A different request ID is already recorded.")
            receipt = queue_urls(state["request_id"], state)
        else:
            require(args.request_id, "Submission status uncertain. Check fal history and resume with --request-id ID.")
            receipt = queue_urls(args.request_id, {})
            save(journal, {**state, **receipt})
        print("Resuming existing job.", flush=True)
        key = credentials()
    else:
        require(not args.request_id, "No pending local submission for this request ID.")
        key = credentials()
        payload = json.dumps({**options, "image_url": "data:image/png;base64," + base64.b64encode(png).decode("ascii")}).encode()
        save(journal, state)
        print("Submitting one paid Meshy job.", flush=True)
        try:
            result = fetch(ENDPOINT, key, payload)
        except NotSubmitted:
            journal.unlink()
            raise
        receipt = queue_urls(result.get("request_id"), result)
        save(journal, {**state, **receipt})
    print("Receipt saved. Use the same command to resume.", flush=True)
    if args.no_wait:
        return
    glb = collect(receipt, key)
    counts = audit_glb(glb)
    save(output, glb)
    print("Saved", output.relative_to(ROOT))
    report(counts, args.target_polycount)


def run(args):
    if args.audit:
        require(args.audit.resolve().suffix.lower() == ".glb", "Choose a .glb file for an offline audit.")
        report(audit_glb(read_file(args.audit, MAX_GLB)))
        return
    plates = available()
    if args.list or args.interactive or not args.name:
        for name, path in sorted(plates.items()):
            print(f"{name:14} {'prop' if name in PROPS else 'creature' if name in CREATURES else 'human':9} {path.relative_to(ROOT)}")
        if not args.interactive:
            return
        args.name = input("\nChoose one name or press Return to cancel > ").strip()
        if not args.name:
            return
        require(args.name in plates, "Choose one of the available names.")
        default = PROPS.get(args.name, TARGET)
        value = input(f"Target triangles, 100 to 30000 [{default}] > ").strip()
        require(not value or (value.isascii() and value.isdigit()), "Expected a whole number.")
        args.target_polycount = int(value) if value else default
        if args.name not in CREATURES and args.name not in PROPS:
            args.a_pose = input("Request an A-pose? [y/N] > ").strip().lower() in ("y", "yes")

    require(args.name in plates, "Choose one of the individual plates shown by --list.")
    if args.target_polycount is None:
        args.target_polycount = PROPS.get(args.name, TARGET)
    require(100 <= args.target_polycount <= 30000, "Use a triangle target from 100 to 30000.")
    require(not args.a_pose or (args.name not in CREATURES and args.name not in PROPS), "A-pose is available for human plates only.")
    source = plates[args.name]
    png = read_file(source, 16 * MIB)
    width, height = check_png(png, prop=args.name in PROPS)
    options = {"target_polycount": args.target_polycount, "pose_mode": "a-pose" if args.a_pose else "",
               "should_texture": True, "enable_pbr": False, "enable_rigging": False, "enable_animation": False}
    slug = f"{args.name}-{args.target_polycount}" + ("-a-pose" if args.a_pose else "")
    base = ROOT / "art/models"
    output = base / "fal" / (slug + ".glb")
    journal = base / ".fal-jobs" / (slug + ".json")
    for path in (output, journal, journal.with_suffix(".lock")):
        require(path.resolve() == path, "Refusing a symlink in the model output or job path.")
    print(f"{source.relative_to(ROOT)} ({width} x {height}) -> {output.relative_to(ROOT)}")
    print(f"Meshy T2.5 Smart Topology, {args.target_polycount:,} target triangles, "
          f"{'A-pose' if args.a_pose else 'source pose'}, textured, PBR and rigging off.")
    if output.exists():
        print("Existing GLB. Skipping submission.")
        report(audit_glb(read_file(output, MAX_GLB)), args.target_polycount)
        return
    if args.interactive:
        print("This sends the selected PNG to fal.ai for one paid job or resumes its recorded request.")
        args.submit = input("Type SUBMIT to continue or press Return to cancel > ").strip() == "SUBMIT"
    if not args.submit:
        print("Dry run. No credentials read or files uploaded.")
        return
    journal.parent.mkdir(parents=True, exist_ok=True, mode=0o700)
    output.parent.mkdir(parents=True, exist_ok=True)
    with journal.with_suffix(".lock").open("a") as lock:
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            raise Error("Another process already has this job open.") from None
        if output.exists():
            print("Existing GLB. Skipping submission.")
            report(audit_glb(read_file(output, MAX_GLB)), args.target_polycount)
            return
        submit(args, png, options, output, journal)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, allow_abbrev=False)
    parser.add_argument("name", nargs="?", help="one character or prop from --list")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--list", action="store_true", help="list reviewed character and prop plates offline")
    mode.add_argument("--audit", type=Path, metavar="MESH.glb", help="count and validate geometry offline")
    mode.add_argument("--interactive", action="store_true", help="choose one plate and confirm before sending")
    mode.add_argument("--dry-run", action="store_true", help="validate offline (default)")
    mode.add_argument("--submit", action="store_true", help="upload one PNG for a paid job or resume it")
    parser.add_argument("--target-polycount", "--triangles", type=int, default=None, help="100 to 30000 (character default 6000, prop-specific otherwise)")
    parser.add_argument("--a-pose", action="store_true", help="request A-pose for a human")
    parser.add_argument("--request-id", help="recover an interrupted submission from fal history")
    parser.add_argument("--no-wait", action="store_true", help="return after saving a receipt")
    args = parser.parse_args(argv)
    if args.name and (args.list or args.audit or args.interactive):
        parser.error("select one offline operation or one plate")
    if (args.no_wait or args.request_id) and not args.submit:
        parser.error("--no-wait and --request-id require --submit")
    if args.submit and not args.name:
        parser.error("--submit requires one named plate")
    try:
        run(args)
        return 0
    except Error as error:
        print(error, file=sys.stderr)
    except (KeyboardInterrupt, EOFError):
        print("\nStopped. Any saved receipt can be resumed.", file=sys.stderr)
    except (OSError, ValueError, TypeError, KeyError, AttributeError, http.client.HTTPException):
        # A provider error body, signed URL and HTTP headers may all be sensitive.
        print("Could not read a file or service response. Check saved job state before retrying.", file=sys.stderr)
    return 1


if __name__ == "__main__":
    sys.exit(main())
