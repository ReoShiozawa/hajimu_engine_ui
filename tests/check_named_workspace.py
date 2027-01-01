"""実プラグインを別々に指定し、はじむの同じプロセスで名前付き配置を検証。"""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--engine", type=Path, required=True)
parser.add_argument("--gui", type=Path, required=True)
args = parser.parse_args()
with tempfile.TemporaryDirectory(prefix="named-dock-interop-") as tmp:
    root = Path(tmp)
    for file, name in [(args.engine, "engine_ui.hjp"), (args.gui, "hajimu_gui.hjp")]:
        (root/name).symlink_to(file.resolve(strict=True))
    entry = root/"check.jp"
    entry.write_bytes(Path(__file__).with_name("named_workspace_interop.jp").read_bytes())
    proc = subprocess.run([os.environ.get("HAJIMU_BIN", "hajimu"), str(entry)], cwd=root,
                          text=True, capture_output=True, timeout=30)
    if proc.returncode or proc.stdout.splitlines()[-1:] != ["named workspace interop: PASS"]:
        raise SystemExit(proc.stderr+"\n"+proc.stdout)
    print(proc.stdout.strip())
