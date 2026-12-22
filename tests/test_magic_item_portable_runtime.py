"""Exercise catalog lookup from an isolated executable directory."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    executable = Path(sys.argv[1]).resolve()
    marker = "PKKM isolated ring fixture"
    with tempfile.TemporaryDirectory(dir=os.environ.get("TMPDIR")) as directory:
        base = Path(directory)
        isolated = base / executable.name
        shutil.copy2(executable, isolated)
        data = json.loads((ROOT / "assets" / "magic-item-tables.json").read_text(encoding="utf-8"))
        data["tables"]["rings"]["lesser-minor"][0]["name"] = marker
        (base / "magic-item-tables.json").write_text(json.dumps(data), encoding="utf-8")
        subprocess.run([str(isolated), marker], cwd=base, check=True)
        entries = data["tables"]["rings"]["lesser-minor"]
        for invalid in (entries[0]["max_roll"], 0, 101):
            entries[1]["max_roll"] = invalid
            (base / "magic-item-tables.json").write_text(json.dumps(data), encoding="utf-8")
            subprocess.run([str(isolated), "--expect-invalid"], cwd=base, check=True)
    print("PORTABLE_MAGIC_TABLE_PASS")


if __name__ == "__main__":
    main()
