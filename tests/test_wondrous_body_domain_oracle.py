import json
import subprocess
import sys
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import wondrous_body_reference as source

def main(executable):
    process = subprocess.run([executable], check=True, capture_output=True, text=True, encoding='utf-8')
    actual = [json.loads(line) for line in process.stdout.splitlines()]
    expected = [source.lookup(tier, roll) for tier in source.BINDINGS for roll in range(1, 101)]
    if len(actual) != 600 or len(expected) != 600:
        raise AssertionError(f'expected 600 outcomes; got {len(actual)} actual, {len(expected)} expected')
    for i, (got, want) in enumerate(zip(actual, expected)):
        if got != want:
            raise AssertionError(f'outcome {i} differs: {got!r} != {want!r}')
    print('600 body outcomes match the captured-table oracle, including provenance and literal gaps')
if __name__ == '__main__': main(sys.argv[1])
