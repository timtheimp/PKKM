"""Captured provenance inputs must survive a Windows Git checkout verbatim."""
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
INVENTORY = 'references/magic-item-link-inventory.json'


class CheckoutContract(unittest.TestCase):
    @unittest.skipUnless(shutil.which('git'), 'Git is required to exercise checkout conversion')
    def test_windows_checkout_preserves_captured_inventory_bytes(self):
        paths = [INVENTORY] + sorted(
            str(path.relative_to(ROOT)).replace('\\', '/')
            for pattern in ('include/pkkm/wondrous*_data.inc', 'src/weapon*ability_data.inc')
            for path in ROOT.glob(pattern))
        originals = {name: (ROOT / name).read_bytes() for name in paths}
        with tempfile.TemporaryDirectory(prefix='pkkm-checkout-', dir=os.environ.get('TMPDIR')) as folder:
            repo = Path(folder) / 'repo'
            repo.mkdir()
            for name, original in originals.items():
                target = repo / name
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(original)
            attributes = ROOT / '.gitattributes'
            if attributes.exists():
                shutil.copyfile(attributes, repo / '.gitattributes')

            def git(*args):
                return subprocess.run(['git', '-C', str(repo), *args], check=True,
                                      stdout=subprocess.PIPE, stderr=subprocess.PIPE)

            git('init', '--quiet')
            git('-c', 'core.autocrlf=false', 'add', '--all')
            for name in originals:
                (repo / name).unlink()
            git('-c', 'core.autocrlf=true', 'checkout-index', '--all', '--force')
            for name, original in originals.items():
                with self.subTest(path=name):
                    self.assertEqual(hashlib.sha256(original).hexdigest(),
                                     hashlib.sha256((repo / name).read_bytes()).hexdigest(),
                                     'Git checkout changed a byte-exact provenance or generated input')


if __name__ == '__main__':
    unittest.main()
