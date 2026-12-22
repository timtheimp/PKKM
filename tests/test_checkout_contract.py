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
        original = (ROOT / INVENTORY).read_bytes()
        with tempfile.TemporaryDirectory(prefix='pkkm-checkout-', dir=os.environ.get('TMPDIR')) as folder:
            repo = Path(folder) / 'repo'
            repo.mkdir()
            target = repo / INVENTORY
            target.parent.mkdir()
            target.write_bytes(original)
            attributes = ROOT / '.gitattributes'
            if attributes.exists():
                shutil.copyfile(attributes, repo / '.gitattributes')

            def git(*args):
                return subprocess.run(['git', '-C', str(repo), *args], check=True,
                                      stdout=subprocess.PIPE, stderr=subprocess.PIPE)

            git('init', '--quiet')
            git('-c', 'core.autocrlf=false', 'add', '--all')
            target.unlink()
            git('-c', 'core.autocrlf=true', 'checkout-index', '--all', '--force')
            self.assertEqual(hashlib.sha256(original).hexdigest(),
                             hashlib.sha256(target.read_bytes()).hexdigest(),
                             'Git checkout changed the byte-exact captured inventory')


if __name__ == '__main__':
    unittest.main()
