"""Process boundary shared by builds, checks, benchmarks and deterministic replays."""
import json
import os
from pathlib import Path
import re
import signal
import subprocess
import sys
import time

from dev_workspace import BUILD, ROOT, STATE, atomic, check_stage_sources, digest, git, write_json

EXE = ".exe" if os.name == "nt" else ""


def run(name, argv, timeout, failure="infrastructure", cwd=ROOT):
    start = time.monotonic()
    command = list(map(str, argv))
    log = STATE / "logs" / (re.sub(r"[^a-zA-Z0-9_.-]", "_", name) + ".log")
    log.parent.mkdir(exist_ok=True, parents=True)
    status = "passed"
    env = {**os.environ, "PYTHONHASHSEED": "0", "PYTHONUTF8": "1", "SDL_AUDIODRIVER": "dummy"}
    if (STATE / "packages").is_dir():
        env["PYTHONPATH"] = os.pathsep.join(filter(None, (str(STATE / "packages"), env.get("PYTHONPATH"))))
    with log.open("wb") as sink:
        try:
            proc = subprocess.Popen(command, cwd=cwd, env=env, stdin=subprocess.DEVNULL,
                                    stdout=sink, stderr=subprocess.STDOUT, start_new_session=os.name != "nt")
        except OSError as exc:
            sink.write(str(exc).encode())
            code, status = None, "infrastructure"
        else:
            try:
                code = proc.wait(timeout=timeout)
            except (subprocess.TimeoutExpired, KeyboardInterrupt) as exc:
                if os.name == "nt":
                    try:
                        subprocess.run(["taskkill", "/PID", str(proc.pid), "/T", "/F"],
                                       capture_output=True, timeout=2)
                    except (OSError, subprocess.TimeoutExpired):
                        pass
                    if proc.poll() is None:
                        proc.kill()
                else:
                    os.killpg(proc.pid, signal.SIGKILL)
                proc.wait(timeout=5)
                if isinstance(exc, KeyboardInterrupt):
                    raise
                code, status = None, "timeout"
            if code:
                status = failure
    output = log.read_text(encoding="utf-8", errors="replace")
    if status != "passed" and any(s in output for s in
            ("FileNotFoundError:", "ImportError:", "ModuleNotFoundError:", "PermissionError:", "No tests were found", "Could not find executable")):
        status = "infrastructure"
    return {"name": name, "command": command, "status": status, "code": code,
            "seconds": round(time.monotonic()-start, 4), "log": str(log), "output": output[-3200:]}


def binary(config, name):
    return BUILD / config / (name + EXE)


def deploy(config):
    source = binary(config, "MSlug2")
    files = [source, *sorted(source.parent.glob("*.dll" if os.name == "nt" else "*.so.*"))]
    fingerprint = digest(b"".join(bytes.fromhex(digest(f.read_bytes())) for f in files))
    dest = BUILD / "launch" / config / fingerprint[:16]
    dest.mkdir(parents=True, exist_ok=True)
    for f in files:
        out = dest / f.name
        data = f.read_bytes()
        if not out.exists():
            atomic(out, data)
            out.chmod(f.stat().st_mode)
        if out.read_bytes() != data:
            raise RuntimeError(f"Launch artifact changed: {out}")
    info = {"executable": str(dest / source.name), "revision": git("rev-parse", "HEAD"), "sha256": fingerprint}
    write_json(dest.parent / "current.json", info)
    return info


def build(args):
    check_stage_sources()
    cache = BUILD / "CMakeCache.txt"
    text = cache.read_text(errors="replace") if cache.exists() else ""
    for line in text.splitlines():
        if line.startswith("CMAKE_HOME_DIRECTORY:") and Path(line.split("=", 1)[1]).resolve() != ROOT:
            raise RuntimeError("CMake cache belongs to another worktree")
    steps = []
    if not cache.exists() or args.configure or args.headless or "CMAKE_CONFIGURATION_TYPES:" not in text:
        cmd = ["cmake", "-S", ROOT, "-B", BUILD, "-DCMAKE_BUILD_TYPE=" + args.config]
        if not cache.exists() and os.name != "nt":
            cmd.extend(["-G", "Ninja Multi-Config"])
        if args.headless or args.configure:
            cmd.append("-DMSLUG2_BUILD_SDL3=" + ("OFF" if args.headless else "ON"))
        steps.append(run("configure", cmd, args.timeout))
        if steps[-1]["status"] != "passed":
            return steps, {}
        text = cache.read_text()
    targets = args.target or ["dev_all"]
    cmd = ["cmake", "--build", BUILD, "--config", args.config, "--parallel", args.jobs, "--target", *targets]
    result = run("build", cmd, args.timeout, "build")
    steps.append(result)
    info = {}
    if result["status"] == "passed" and "MSLUG2_BUILD_SDL3:BOOL=ON" in text and set(targets) & {"MSlug2", "dev_all"}:
        info = deploy(args.config)
    if result["status"] == "passed":
        write_json(STATE / ("build-" + args.config + ".json"),
                   {"revision": git("rev-parse", "HEAD"), "targets": targets, **info})
    return steps, info


def cases(config, timeout):
    registry = json.loads((ROOT / "tools/regressions.json").read_text())
    tests = {}
    def add(name, command, suite, seconds=60, needs=()):
        if name in tests:
            raise ValueError(f"Duplicate test {name}")
        tests[name] = (command, suite, min(timeout, seconds), needs)

    ctest = ["ctest", "--test-dir", BUILD, "-C", config]
    if not (BUILD / "CTestTestfile.cmake").is_file():
        raise RuntimeError("Missing configured CTest suite. Run dev.py build.")
    result = run("discovery", ctest + ["--show-only=json-v1"], timeout)
    if result["status"] != "passed":
        raise RuntimeError(result["output"])
    for case in json.loads(Path(result["log"]).read_text())["tests"]:
        name = case["name"]
        add(name, ctest + ["--no-tests=error", "--output-on-failure", "-R", "^" + re.escape(name) + "$"],
            "unit", needs=[case["command"][0]] if "command" in case else [])
    for path in sorted((ROOT / "tools").glob("test_*.py")):
        add(path.stem, [sys.executable, "-m", "unittest", "discover", "-s", "tools", "-p", path.name, "-v"], "unit")
    for row in registry:
        subst = {"python": sys.executable, "probe": binary(config, "display_probe"),
                 "recomp": binary(config, "recomp_probe"), "sound": binary(config, "sound_probe"), "build": BUILD}
        expand = lambda s: s.format(**subst)
        add(row["name"], list(map(expand, row["command"])), row["suite"], row["timeout"],
            list(map(expand, row.get("needs", []))))
    return tests


def tests(args):
    catalog = cases(args.config, args.timeout)
    selected = args.names or [n for n, (_, suite, _, _) in catalog.items()
                              if args.suite == "all" or args.suite == suite]
    unknown = set(selected) - catalog.keys()
    if unknown or not selected:
        raise ValueError(f"Unknown or empty test selection: {sorted(unknown)}")
    if args.list:
        return [], {"tests": selected}
    results = []
    for name in selected:
        cmd, _, timeout, needs = catalog[name]
        absent = [str(p) for p in needs if not Path(p).exists()]
        if absent:
            results.append({"name": name, "status": "infrastructure", "seconds": 0,
                            "output": "Missing fixture or program: " + ", ".join(absent)})
            continue
        result = run(name, cmd, timeout, "test")
        if name.startswith("test_") and "Ran 0 tests" in result["output"]:
            result["status"] = "infrastructure"
        results.append(result)
    return results, {}


def replay(args, name="replay"):
    probe = binary(args.config, "display_probe")
    if not probe.exists() or not (ROOT / "ROM/extracted/241-p1.be.bin").exists():
        raise RuntimeError("Build display_probe and extract the local ROM first")
    prefix = STATE / name
    if getattr(args, "report", None):
        report = Path(args.report).resolve(strict=True)
        fields = dict(re.findall(r"^([A-Z][a-z ]+): (\w+)$", report.read_text(encoding="utf-8"), re.M))
        args.periods, args.start = int(fields["Display periods"]), fields["Origin"]
        args.pacing = fields.get("Pacing", "fixed")
        args.inputs = "@" + str(report).replace("_report.txt", "_inputs.txt")
    start = args.start if args.start in ("machine", "attract", "boot") else Path(args.start).resolve(strict=True)
    script = args.inputs
    if script.startswith("@"):
        script = "@" + str(Path(script[1:]).resolve(strict=True))
    elif script != "-" and not re.fullmatch(r"\d+:[0-9a-fA-F]{1,2}(:[0-9a-fA-F]{1,2}){0,2}(,\d+:[0-9a-fA-F]{1,2}(:[0-9a-fA-F]{1,2}){0,2})*", script):
        raise ValueError("Use period:hex_pad[:hex_start] separated by commas")
    outputs = [prefix.with_suffix(ext) for ext in (".rgb", ".ram")]
    cmd = [probe, ROOT / "ROM/extracted", start, args.periods, script, *outputs]
    cmd.insert(1, "play")
    if getattr(args, "pacing", "fixed") == "original":
        cmd.insert(1, "--original-pacing")
    result = run(name, cmd, args.timeout, "test")
    if result["code"] == 0:
        if not re.search(fr"^PERIODS {args.periods} LOGIC_FRAMES \d+ RUNNING$", result["output"], re.M):
            result["status"] = "test"
        result["hashes"] = {p.suffix: digest(p.read_bytes()) for p in outputs}
    for line in Path(result["log"]).read_text(encoding="utf-8", errors="replace").splitlines():
        if line.startswith("DIAGNOSTIC "):
            diagnostic = json.loads(line[11:])
            result["diagnostic"] = diagnostic
            for cause in diagnostic["causes"]:
                path = Path(cause["file"]).resolve()
                if path.is_relative_to(ROOT / "src") and path.is_file():
                    source = path.read_text(encoding="utf-8").splitlines()
                    if 0 < cause["line"] <= len(source):
                        cause["current_source"] = source[cause["line"] - 1].strip()
        if line.startswith("ALLOCATIONS "):
            fields = line.split()
            result["allocations"] = {k.lower(): int(v) for k, v in zip(fields[::2], fields[1::2])}
        if line.startswith("MS_PER_PERIOD "):
            result["ms_per_period"] = float(line.split()[1])
    return result
