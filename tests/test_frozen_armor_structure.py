import hashlib
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
SNAPSHOT = ROOT / 'src' / 'armor_v1'
HASHES = {
    'greater_medium_specific_data.inc': '2775e3bbd0c5d089b1e9793cb6e52b23d664599e201336a30d28d151fde4c98e',
    'greater_minor_specific_data.inc': 'db48d01b8932c1d002fab02f802506bc0b83cdefc077e05b9908ea58ea3c8e51',
    'lesser_major_specific_data.inc': '1e975e87083b597b53d10fafd62a412463faff6d0732de6f7d7329e046c8e493',
    'lesser_medium_specific_data.inc': '0efc2e6c668b2671f5afe174f778e0b2ccae2ff0797993ffce905e348630a560',
    'lesser_minor_specific_data.inc': 'a5e13f104f87af68b15ec166b37e92cdf1aeeaaf2a616ebfc60efcfa6cba63bc',
    'reference.cpp': 'a8e9c26f6da6b140647e831cb42d982e5817fe1e7a9852cf9d4e196e7069afee',
    'resolver.cpp': '4dfe3c8a4e7e6864b56001d19124da8ec2d660efd4d7e7594309a42d626cd1fd',
    'specific_shield_data.inc': 'beba2492f26d3688b8406e7d945780920aff8e4afeacce88aba1cf2ecbafb3a4',
}

class FrozenArmorStructure(unittest.TestCase):
    def test_v1_snapshot_is_immutable_and_does_not_call_live_preview(self):
        for name, expected in HASHES.items():
            data = (SNAPSHOT / name).read_bytes().replace(b'\r\n', b'\n')
            self.assertEqual(hashlib.sha256(data).hexdigest(), expected, name)
        kingdom = (ROOT / 'src' / 'kingdom.cpp').read_text(encoding='utf-8')
        self.assertNotIn('preview_pending_armor(', kingdom)
        self.assertIn('resolve_frozen_armor(r.source_identity', kingdom)
        resolver = (SNAPSHOT / 'resolver.cpp').read_text(encoding='utf-8')
        self.assertNotIn('preview_pending_armor(', resolver)
        self.assertNotIn('validate_random_magic_item_audit_category(', resolver)

if __name__ == '__main__':
    unittest.main()
