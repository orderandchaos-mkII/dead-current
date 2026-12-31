#!/usr/bin/env python3
"""Build the optional WebGL 2 solo client. Never changes the native targets."""
import argparse
import concurrent.futures
import hashlib
import json
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
os.chdir(ROOT)
HOST = Path("tools/wasm")
BUILD = Path("build/web")
RAIDS = Path(os.environ.get("DC_ATLAS_BUILD", "build/raids"))
SITE = Path("docs/play")
DEST = Path(os.environ.get("DC_WEB_DEST", SITE))
LAB = False
BUILD.mkdir(parents=True, exist_ok=True)
DEST.mkdir(parents=True, exist_ok=True)
TARGET = "wasm32-unknown-unknown"
SOURCES = Path("CMakeLists.txt").read_text()
EXCLUDE = {"net", "wave", "footsteps", "pulses", "voices", "textures"}

def run(*cmd):
    subprocess.run(cmd, check=True)

def capture(*cmd):
    return subprocess.check_output(cmd, text=True).strip()

def paths():
    if cxx := os.getenv("LIBCXX_HEADERS"):
        includes = Path(cxx)
    elif sys.platform == "darwin":
        includes = Path(capture("xcrun", "--show-sdk-path")) / "usr/include/c++/v1"
    else:
        includes = Path("/usr/include/c++/v1")
    assert (includes / "string").is_file(), "Set LIBCXX_HEADERS to the libc++ v1 header directory"
    rust = Path(capture("rustc", "--print", "sysroot"))
    lld = os.getenv("WASM_LD") or next((rust / "lib/rustlib").glob("*/bin/gcc-ld/wasm-ld"), None) or shutil.which("wasm-ld")
    assert lld, "Set WASM_LD to a wasm-ld with LLVM bitcode support"
    return includes, lld

def configure():
    includes, lld = paths()
    flags = ["clang++", f"--target=wasm32-unknown-unknown", "-O2", "-flto", "-mbulk-memory",
             "-std=c++17", "-ffreestanding", "-fno-exceptions", "-fno-rtti", "-fno-threadsafe-statics",
             "-nostdinc++", "-isystem", str(includes), "-isystem", str(HOST / "libc"),
             "-Itools/wasm/platform", "-Isrc", "-idirafter", capture("pkg-config", "--variable=includedir", "sdl3"),
             "-D_LIBCPP_HAS_NO_THREADS", "-D_LIBCPP_HAS_NO_VENDOR_AVAILABILITY_ANNOTATIONS",
             "-D_LIBCPP_HAS_NO_WIDE_CHARACTERS", "-D_LIBCPP_HAS_NO_LOCALIZATION", "-D_LIBCPP_HAS_NO_FILESYSTEM",
             "-D_LIBCPP_HAS_NO_RANDOM_DEVICE", "-D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_NONE",
             "-DNDEBUG", "-DDC_FULL_DISTRICTS", "-DDC_WEB", "-DDC_OFFSCREEN", "-Wno-deprecated", "-ferror-limit=8"]
    return flags, lld

def compile_cpp(path):
    out = BUILD / (path.stem + ".o")
    deps = out.with_suffix(".d")
    if deps.exists() and out.exists():
        inputs = deps.read_text().replace("\\\n", "").split(":", 1)[1].split()
        # Two different CMake directories can both provide deployment.cpp.
        # Reusing an object requires the same source as well as fresh headers.
        if str(path) in inputs and all(Path(f).exists() and Path(f).stat().st_mtime_ns < out.stat().st_mtime_ns for f in inputs):
            return out
    print(path, flush=True)
    with out.with_suffix(".log").open("w") as log:
        rc = subprocess.call([*FLAGS, "-MMD", "-MF", deps, "-c", path, "-o", out], stdout=log, stderr=log)
    if rc:
        out.unlink(missing_ok=True)
        print(out.with_suffix(".log").read_text()[:1250], file=sys.stderr)
        return None
    return out

def source_files(bridge=HOST / "bridge.cpp"):
    # Keep the same simulation, district, AI, UI and renderer as the CMake build.
    for marker in ("add_library(sim STATIC ", "set(FRONTEND_SOURCES "):
        for name in SOURCES.split(marker,1)[1].split(")",1)[0].split():
            if Path(name).stem not in EXCLUDE:
                yield Path(name)
    yield RAIDS/"districts/deployment.cpp"
    yield HOST / "runtime.cpp"
    yield bridge

def link(jobs, bridge=HOST / "bridge.cpp"):
    signature = BUILD / "signature"
    inputs = " ".join(FLAGS) + capture("clang++","--version")
    for f in [Path(__file__), *sorted((HOST/"libc").glob("*"))]:
        inputs += f.read_text()
    signature_text = hashlib.sha256(inputs.encode()).hexdigest()
    if not signature.exists() or signature.read_text()!=signature_text:
        for f in BUILD.glob("*.d"):
            f.unlink()
        signature.write_text(signature_text)
    # Keep compiler diagnostics in the binary free of local home and source paths.
    env=os.environ.copy()
    encoded=env.get("CARGO_ENCODED_RUSTFLAGS")
    rustflags=encoded.split("\x1f") if encoded else shlex.split(env.get("RUSTFLAGS",""))
    for prefix,replacement in [(Path.home(),"/home"),(ROOT,"."),(Path(env.get("CARGO_HOME",Path.home()/".cargo")),"cargo")]:
        rustflags.append(f"--remap-path-prefix={prefix}={replacement}")
    env["CARGO_ENCODED_RUSTFLAGS"]="\x1f".join(rustflags)
    subprocess.run(["cargo", "build", "--locked", "--release", "--manifest-path", HOST/"Cargo.toml",
                    "--target-dir", BUILD/"rust", "--target", TARGET],env=env,check=True)
    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as pool:
        objs=list(pool.map(compile_cpp, source_files(bridge)))
    if None in objs:
        sys.exit(f"See {BUILD}/*.log for compiler diagnostics")
    lib=BUILD/"rust"/TARGET/"release/libdc_host.a"
    run(LLD, "--no-entry", "--export-memory", "--export=__wasm_call_ctors",
        "-z", "stack-size=8388608", "--initial-memory=50331648", "--max-memory=536870912",
        "--lto-O2", "--allow-undefined", "--strip-all", *objs, lib, "-o", BUILD/"dead-current.wasm")
    shutil.copyfile(BUILD/"dead-current.wasm",DEST/"dead-current.wasm")
    print("WebAssembly", (DEST/"dead-current.wasm").stat().st_size, "bytes")

def stage(districts=("highcross","blackpine"), *, maps=False):
    data=DEST/"data"
    data.mkdir(exist_ok=True)
    flags=shlex.split(capture("pkg-config","--cflags","--libs","sdl3","freetype2","zlib"))
    run(os.getenv("CXX","c++"),"-std=c++17","-Isrc",HOST/"fonts.cpp",*flags,"-o",BUILD/"web-fonts")
    env={k:v for k,v in os.environ.items() if not k.startswith("DC_FONT")}
    subprocess.run([BUILD/"web-fonts","assets/",data/"type.bin.gz"],env=env,check=True)
    names=["type.bin.gz","soundbank.dcb","ambience.dca","weather.dca","window.dca","tin.dca","retch.dca","foliage.dca","dialogue.dcv","patrol.dcv","telephone.dcl","folio.bin","scene.vert","scene.frag","paint.glsl","tape.frag",
           *[n+".bin.gz" for n in (*districts,"brush","finds","horrors","items","motions","prints","litter","walls","interiors","floors","traders")]]
    # The standalone firing range also calls stage, without a map screen.
    if maps:
        names.extend(n+suffix for n in districts for suffix in ("-map.bin.gz","-paths.bin.gz"))
        # Unpublish obsolete generated streams when upgrading a build in place.
        for retired in ("switchyard","breakwater","meridian"):
            for suffix in (".bin.gz","-map.bin.gz"):
                (data/(retired+suffix)).unlink(missing_ok=True)
    generated={n+".bin.gz" for n in districts}
    if "highcross" in districts:
        names.extend(("highcross-art.bin.gz","highcross.glsl"))
        generated.add("highcross-art.bin.gz")
    if "blackpine" in districts:
        names.extend(("blackpine-art.bin.gz","blackpine-canopy.bin.gz"))
        generated.update(("blackpine-art.bin.gz","blackpine-canopy.bin.gz"))
    for name in names[1:]:
        if name in generated or name.endswith(("-map.bin.gz","-paths.bin.gz")):
            base = RAIDS/"districts"
        else:
            base = RAIDS/"assets" if name=="soundbank.dcb" else "assets"
        shutil.copyfile(Path(base)/name,data/name)
    files=[DEST/"dead-current.wasm",*[data/name for name in names]]
    manifest=[dict(path=str(p.relative_to(DEST)),bytes=p.stat().st_size,sha256=hashlib.sha256(p.read_bytes()).hexdigest()) for p in files]
    (DEST/"manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")
    return manifest

def package():
    run("cmake","--build",RAIDS,"--target","sound-bank","district-maps","district-paths","district-prints","works-prints")
    homes=[(DEST/"index.html", "Start game <span>")]
    if DEST.resolve() == SITE.resolve():
        homes.append((SITE.parent/"index.html", "WebAssembly and around "))
    else:
        for file in ("index.html","play.css","play.js","runtime.js"):
            shutil.copyfile(SITE/file,DEST/file)
    manifest=stage(maps=True)
    mb = sum(i["bytes"] for i in manifest)/1e6
    for home, label in homes:
        before=home.read_text()
        after,n=re.subn(r"(?<="+re.escape(label)+r")\d+(?= MB)",str(round(mb)),before)
        if n!=1:
            raise RuntimeError(f"Could not update preview download size in {home}")
        if before!=after:
            home.write_text(after)
    print("Browser download",round(mb,2),"MB")

if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("-j","--jobs",type=int,default=min(6,os.cpu_count() or 1))
    parser.add_argument("--code-only",action="store_true")
    parser.add_argument("--atmosphere-test",action="store_true",
                        help="Build a separate, unpublished weather test for the browser probe")
    args=parser.parse_args()
    if args.atmosphere_test:
        LAB=True
        BUILD=Path("build/atmosphere-web")
        DEST=BUILD/"play"
        DEST.mkdir(parents=True,exist_ok=True)
    run("cmake","-S",".","-B",RAIDS,"-DCMAKE_BUILD_TYPE=Release","-DDC_HIGHCROSS=ON","-DDC_BLACKPINE=ON")
    run("cmake","--build",RAIDS,"--target","district-layout")
    FLAGS,LLD=configure()
    FLAGS.extend(("-DDC_HIGHCROSS","-DDC_BLACKPINE"))
    if LAB:
        FLAGS.append("-DDC_ATMOSPHERE_LAB")
    link(args.jobs)
    if not args.code_only:
        package()
