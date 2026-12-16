"""Offline tests for the optional Meshy T2.5 authoring helper."""

from contextlib import redirect_stderr, redirect_stdout
import fcntl
import importlib.util
import io
import json
from pathlib import Path
import shutil
import struct
import sys
import tempfile
import unittest
from unittest import mock


sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("authoring", ROOT / "tools/models.py")
models = importlib.util.module_from_spec(spec)
spec.loader.exec_module(models)
NATIVE = ROOT / "art/models/native"
COURIER = (NATIVE / "courier-lod0.glb").read_bytes()
KEY = "offline:fake-key"
JOB = "sample-123"
RESULT = models.APP + "/requests/" + JOB
RECEIPT = {"request_id": JOB, "response_url": RESULT, "status_url": RESULT + "/status"}
MEDIA = "https://v3b.fal.media/files/result.glb?signature=private-token"
COMPLETE = {"status": "COMPLETED"}


class Audit(unittest.TestCase):
    def test_native_models(self):
        files = list(NATIVE.glob("*-lod0.glb"))
        self.assertGreaterEqual(len(files), 8)
        for path in files:
            counts = [models.audit_glb(path.with_name(path.name.replace("lod0", f"lod{i}")).read_bytes())
                      for i in range(3)]
            self.assertGreater(counts[0]["triangles"], counts[1]["triangles"])
            self.assertGreater(counts[1]["triangles"], counts[2]["triangles"])
            for count in counts:
                self.assertEqual(count["triangles"] * 3, count["indices"])
        self.assertEqual(models.audit_glb(COURIER), {"vertices": 4789, "indices": 10902, "triangles": 3634})

    def test_invalid_native_indices_and_buffers(self):
        length = struct.unpack_from("<I", COURIER, 12)[0]
        doc = json.loads(COURIER[20:20 + length])
        prim = doc["meshes"][0]["primitives"][0]
        accessor = doc["accessors"][prim["indices"]]
        view = doc["bufferViews"][accessor["bufferView"]]
        bad = bytearray(COURIER)
        i = 28 + length + view["byteOffset"] + accessor.get("byteOffset", 0)
        struct.pack_into("<H", bad, i, 65535)
        for blob in (bad, COURIER[:-4], b"glTF", b"glTF" + b"\0" * 100):
            with self.assertRaises(models.Error):
                models.audit_glb(blob)

    def test_triangle_streams(self):
        # Minimal embedded mesh with tightly packed positions and optional indices.
        def glb(component=None, count=3, external=False):
            binary = struct.pack("<9f", 0, 0, 0, 1, 0, 0, 0, 1, 0)
            primitive = {"attributes": {"POSITION": 0}}
            views = [{"buffer": 0, "byteLength": len(binary)}]
            accessors = [{"bufferView": 0, "componentType": 5126, "count": 3, "type": "VEC3"}]
            if component:
                fmt = {5121: "B", 5123: "H", 5125: "I"}[component]
                indices = struct.pack("<3" + fmt, 0, 1, 2)
                views.append({"buffer": 0, "byteOffset": len(binary), "byteLength": len(indices)})
                binary += indices
                primitive["indices"] = 1
                accessors.append({"bufferView": 1, "componentType": component, "count": count, "type": "SCALAR"})
            doc = {"asset": {"version": "2.0"}, "buffers": [{"byteLength": len(binary)}],
                   "accessors": accessors, "bufferViews": views, "meshes": [{"primitives": [primitive]}]}
            if external:
                doc["images"] = [{"uri": "external.png"}]
            js = json.dumps(doc).encode()
            js += b" " * (-len(js) % 4)
            binary += b"\0" * (-len(binary) % 4)
            header = struct.pack("<4sIII4s", b"glTF", 2, 28 + len(js) + len(binary), len(js), b"JSON")
            return header + js + struct.pack("<I4s", len(binary), b"BIN\0") + binary

        for component in (None, 5121, 5123, 5125):
            self.assertEqual(models.audit_glb(glb(component))["triangles"], 1)
        for blob in (glb(5123, 4), glb(5121, 2), glb(external=True)):
            with self.assertRaises(models.Error):
                models.audit_glb(blob)

    def test_all_reviewed_plates(self):
        sources = models.available()
        self.assertEqual(len(set(sources)-models.PROPS.keys()), 24)
        self.assertEqual(set(models.PROPS), {n for n,p in sources.items() if p.parent.name == "prop-studies"})
        for name, path in sources.items():
            is_prop = name in models.PROPS
            width, height = models.check_png(path.read_bytes(), prop=is_prop)
            if is_prop:
                self.assertLessEqual(max(width, height), 4096)
                self.assertEqual(path.parent.name, "prop-studies")
                self.assertTrue(100 <= models.PROPS[name] <= 30000)
            else:
                self.assertGreater(height, width)
        with self.assertRaises(models.Error):
            models.check_png(sources["terminal"].read_bytes())
        png = sources["courier"].read_bytes()
        for raw in (png[:-2], png + b"\0", png[:21] + b"x" + png[22:], b"\x89PNG\r\n\x1a\n"):
            with self.assertRaises(models.Error):
                models.check_png(raw)


class Workflow(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.root = Path(folder.name).resolve()
        self.source = self.root / "art/characters/courier.png"
        self.source.parent.mkdir(parents=True)
        shutil.copyfile(ROOT / "art/characters/courier.png", self.source)
        self.output = self.root / "art/models/fal/courier-6000.glb"
        self.journal = self.root / "art/models/.fal-jobs/courier-6000.json"
        self.responses = []
        self.calls = []
        self.environment = {"FAL_KEY": KEY}
        for patch in (mock.patch.object(models, "ROOT", self.root),
                      mock.patch.object(models.os, "environ", self.environment),
                      mock.patch.object(models.http.client, "HTTPSConnection", self.connection),
                      mock.patch("socket.create_connection", side_effect=AssertionError("Network disabled")),
                      mock.patch.object(models.time, "sleep")):
            patch.start()
            self.addCleanup(patch.stop)

    def connection(self, host, timeout):
        def request(method, path, body, headers):
            self.calls.append((host, method, path, body, headers))

        def response():
            reply = self.responses.pop(0)
            if isinstance(reply, Exception):
                raise reply
            status, data = reply if isinstance(reply, tuple) else (200, reply)
            raw = data if isinstance(data, bytes) else json.dumps(data).encode()
            return mock.Mock(status=status, read=io.BytesIO(raw).read)

        return mock.Mock(request=request, getresponse=response)

    def invoke(self, *args, code=0):
        capture = io.StringIO()
        with redirect_stdout(capture), redirect_stderr(capture):
            try:
                result = models.main(args)
            except SystemExit as exit:
                result = exit.code
        text = capture.getvalue()
        for secret in (KEY, "private-token", "data:image", "iVBORw0KGgo"):
            self.assertNotIn(secret, text)
        self.assertEqual(result, code, text)
        return text

    def test_free_modes_and_validation(self):
        with mock.patch.object(models, "credentials", side_effect=AssertionError("Unexpected key lookup")):
            self.invoke()
            self.invoke("--list")
            self.invoke("--audit", str(NATIVE / "courier-lod0.glb"))
            self.invoke("courier", "--a-pose")
            self.invoke("--submit", code=2)
            self.invoke("courier", "--sub", code=2)
            self.invoke("courier", "--submit", "--dry-run", code=2)
            for bad in ("99", "30001"):
                self.invoke("courier", "--submit", "--triangles", bad, code=1)
            self.invoke("../courier", "--submit", code=1)
            self.source.with_name("bell.png").symlink_to(self.source)
            self.invoke("bell", "--submit", code=1)
            self.source.with_name("bell.png").unlink()
            shutil.copyfile(self.source, self.source.with_name("bell.png"))
            self.invoke("bell", "--a-pose", "--submit", code=1)
            self.source.write_bytes(b"invalid")
            self.invoke("courier", "--submit", code=1)
        self.assertFalse(self.calls)
        self.assertFalse(self.output.parent.exists())

    def test_interactive_requires_explicit_confirmation(self):
        with mock.patch("builtins.input", side_effect=["courier", "", "y", ""]):
            self.invoke("--interactive")
        self.assertFalse(self.calls)
        with mock.patch("builtins.input", side_effect=["courier", "1200", "y", "SUBMIT"]):
            self.responses = [RECEIPT, COMPLETE, {"model_urls": {"glb": {"url": MEDIA}}}, COURIER]
            self.assertIn("Above the requested target", self.invoke("--interactive"))
        body = json.loads(self.calls[0][3])
        self.assertEqual(body["pose_mode"], "a-pose")
        self.assertEqual(body["target_polycount"], 1200)
        self.assertTrue(self.output.with_name("courier-1200-a-pose.glb").is_file())

    def test_paid_job_resume_headers_and_skip(self):
        self.responses = [RECEIPT]
        self.invoke("courier", "--submit", "--no-wait")
        self.assertEqual(len(self.calls), 1)
        host, method, path, payload, headers = self.calls[0]
        self.assertEqual((host, method, path), ("queue.fal.run", "POST", "/meshy/t2.5/image-to-3d"))
        self.assertEqual(headers["Authorization"], "Key " + KEY)
        body = json.loads(payload)
        self.assertTrue(body.pop("image_url").startswith("data:image/png;base64,iVBOR"))
        self.assertEqual(body, {"pose_mode": "", "target_polycount": 6000, "should_texture": True,
                                "enable_rigging": False, "enable_animation": False, "enable_pbr": False})
        saved = self.journal.read_text()
        self.assertIn(JOB, saved)
        for secret in (KEY, "data:image", "private-token"):
            self.assertNotIn(secret, saved)
        self.responses = [{"status": "IN_QUEUE"}, {"status": "IN_PROGRESS"}, COMPLETE,
                          {"model_glb": {"url": MEDIA}}, COURIER]
        self.invoke("courier", "--submit")
        self.assertEqual(self.output.read_bytes(), COURIER)
        self.assertTrue(all(call[1] == "GET" and call[3] is None for call in self.calls[1:]))
        self.assertEqual(self.calls[-1], ("v3b.fal.media", "GET", "/files/result.glb?signature=private-token", None, {}))
        with mock.patch.object(models, "credentials", side_effect=AssertionError("Unexpected key lookup")):
            self.assertIn("Skipping", self.invoke("courier", "--submit"))
        self.assertEqual(len(self.calls), 6)

    def test_interruption_and_ambiguous_post(self):
        self.responses = [TimeoutError(KEY)]
        self.invoke("courier", "--submit", code=1)
        self.assertIn("uncertain", self.invoke("courier", "--submit", code=1))
        self.responses = [COMPLETE, {"model_glb": {"url": MEDIA}}, b"not a model"]
        self.invoke("courier", "--submit", "--request-id", JOB, code=1)
        self.assertFalse(self.output.exists())
        self.responses = [COMPLETE, {"model_glb": {"url": MEDIA}}, COURIER]
        self.invoke("courier", "--submit")
        self.assertEqual(sum(call[1] == "POST" for call in self.calls), 1)

    def test_declines_allow_explicit_resubmission(self):
        blocked = mock.Mock()
        blocked.connect.side_effect = TimeoutError(KEY)
        with mock.patch.object(models.http.client, "HTTPSConnection", return_value=blocked):
            self.invoke("courier", "--submit", code=1)
        blocked.request.assert_not_called()
        self.assertFalse(self.journal.exists())
        self.responses = [(401, {"error": KEY}), RECEIPT]
        self.invoke("courier", "--submit", code=1)
        self.assertFalse(self.journal.exists())
        self.invoke("courier", "--submit", "--no-wait")
        self.assertTrue(self.journal.exists())

    def test_changed_art_and_mismatched_receipts(self):
        self.responses = [RECEIPT]
        self.invoke("courier", "--submit", "--no-wait")
        original = self.journal.read_bytes()
        self.invoke("courier", "--submit", "--request-id", "different", code=1)
        shutil.copyfile(ROOT / "art/characters/warden.png", self.source)
        self.invoke("courier", "--submit", code=1)
        self.assertEqual(self.journal.read_bytes(), original)
        self.assertEqual(len(self.calls), 1)

    def test_redirects_and_credentials(self):
        self.responses = [(307, {"location": MEDIA, "error": KEY})]
        self.invoke("courier", "--submit", code=1)
        self.assertEqual(len(self.calls), 1)
        for url in ("https://queue.fal.run@evil.invalid/model", "http://queue.fal.run", MEDIA):
            with self.assertRaises(models.Error):
                models.fetch(url, KEY)
            with self.assertRaises(models.Error):
                models.queue_urls(JOB, {"response_url": url})
        for url in ("https://127.0.0.1/foo", "https://fal.media:443/file", "https://fal.media.evil.invalid/a",
                    "https://example.com@fal.media/asset", "http://fal.media/file", "file:///etc/hosts"):
            with self.assertRaises(models.Error):
                models.fetch(url)
        self.assertEqual(len(self.calls), 1)

    def test_fixture_key_sources_and_lock(self):
        self.environment.clear()
        self.invoke("courier", "--submit", code=1)
        self.assertFalse(self.journal.exists())
        (self.root / ".env").write_text(f'export FAL_API_KEY="{KEY}" # offline fixture\n')
        self.assertEqual(models.credentials(), KEY)
        self.environment["FAL_API_KEY"] = "override"
        self.assertEqual(models.credentials(), "override")
        with self.journal.with_suffix(".lock").open("a") as lock:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
            self.invoke("courier", "--submit", code=1)
        self.assertFalse(self.calls)


if __name__ == "__main__":
    unittest.main()
