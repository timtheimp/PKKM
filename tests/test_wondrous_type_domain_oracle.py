import subprocess
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import wondrous_type_reference as source

def main(executable):
    output = subprocess.run([executable], check=True, capture_output=True, text=True, encoding='utf-8').stdout.splitlines()
    assert len(output) == 100
    for roll, line in enumerate(output, 1):
        got = line.split('\t')
        ref = source.lookup(roll)
        cells = ref['row']['cells']
        link = cells[1]['links'][0]
        expected = [str(roll), cells[0]['text'], cells[1]['text'], link['href'], link['status'], ref['source_url'], ref['table_heading'], str(ref['table_index']), ref['inventory_sha256'], ref['source_response_sha256'], ref['table_sha256']]
        assert got == expected, (roll, got, expected)


if __name__ == '__main__':
    main(sys.argv[1])
