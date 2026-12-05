"""Capture one iOS header-collapse Release sample using the pinned SDK timing window."""
import argparse
import json
import os
from pathlib import Path
import signal
import subprocess
import time
import uuid

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("device")
parser.add_argument("bundle")
parser.add_argument("output", type=Path)
args = parser.parse_args()
args.output.parent.mkdir(parents=True, exist_ok=True)
sample = str(uuid.uuid4())
def simctl(*arguments, **kwargs):
    return subprocess.check_output(["xcrun", "simctl", *arguments], text=True, **kwargs).strip()
data = Path(simctl("get_app_container", args.device, args.bundle, "data"))
result_path = data / "Documents" / f"nitro-perf-{sample}.json"
environment = dict(os.environ, SIMCTL_CHILD_NITRO_PERF_SAMPLE=sample)
video = subprocess.Popen(["xcrun", "simctl", "io", args.device, "recordVideo", str(args.output.with_suffix(".mp4"))], stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
try:
    launch = simctl("launch", "--terminate-running-process", args.device, args.bundle, env=environment)
    pid = int(launch.rsplit(":", 1)[1])
    deadline = time.monotonic() + 60
    while not result_path.exists():
        try:
            os.kill(pid, 0)
        except ProcessLookupError:
            raise RuntimeError(f"Benchmark process {pid} exited before reporting") from None
        if time.monotonic() > deadline:
            raise TimeoutError("Header fixture did not report within 60 seconds")
        time.sleep(0.1)
    report = json.loads(result_path.read_text())
    args.output.write_text(json.dumps(report, indent=2, allow_nan=False) + "\n")
    if report.get("error") or report.get("verified") is not True:
        raise ValueError(f"Header fixture failed: {report}")
    for key, expected in {"sample": sample, "processId": pid, "workload": "header-collapse", "thread": "main", "rows": 64, "frames": 384, "countersAvailable": False}.items():
        if report.get(key) != expected:
            raise ValueError(f"Unexpected {key}: {report}")
    for name in ("elapsedNs", "threadCpuNs"):
        if type(report["metrics"][name]) is not int or report["metrics"][name] <= 0:
            raise ValueError(f"Invalid timing: {report}")
    simctl("io", args.device, "screenshot", str(args.output.with_suffix(".png")))
    print(json.dumps(report))
finally:
    video.send_signal(signal.SIGINT)
    video.communicate(timeout=30)
    subprocess.run(["xcrun", "simctl", "terminate", args.device, args.bundle], check=False, timeout=30)

