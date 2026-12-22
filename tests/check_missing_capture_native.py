"""Run each native regression from an isolated directory without the capture asset."""
import pathlib
import shutil
import subprocess
import sys
import tempfile


def main():
    scratch = pathlib.Path(sys.argv[1]).resolve()
    catalog = pathlib.Path(sys.argv[2]).resolve()
    for executable in map(pathlib.Path, sys.argv[3:]):
        with tempfile.TemporaryDirectory(prefix="pkkm-missing-capture-", dir=scratch) as directory:
            isolated = pathlib.Path(directory) / executable.name
            shutil.copy2(executable, isolated)
            result = subprocess.run([str(isolated), str(catalog), "--missing-capture"],
                                    timeout=30, capture_output=True, text=True)
            print(result.stdout, end="")
            if result.returncode:
                print(result.stderr, file=sys.stderr, end="")
                return result.returncode
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
