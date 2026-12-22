import unittest

from tools.magic_item_source_capture import capture_document, assess_links


class CaptureTests(unittest.TestCase):
    def test_table_rows_keep_literal_links_and_context(self):
        html = '<h1>Armor</h1><table id="rolls"><tr><th>d%</th><th>Result</th></tr><tr><td>81–100</td><td><a href="/target/#missing">Shield</a> or <a href="#yes">Armor</a></td></tr></table><h2 id="yes">Armor</h2>'
        page = capture_document('https://example.org/a/', html.encode())
        self.assertEqual(page['tables'][0]['rows'][1]['cells'][0]['text'], '81–100')
        links = page['tables'][0]['rows'][1]['cells'][1]['links']
        self.assertEqual([link['href'] for link in links], ['/target/#missing', '#yes'])
        self.assertEqual(links[0]['url'], 'https://example.org/target/#missing')
        self.assertIn('yes', page['anchors'])

    def test_seed_list_includes_snapshot_categories(self):
        from tools.magic_item_source_capture import SEEDS
        for category in ('potions', 'rings', 'rods', 'scrolls', 'staves', 'wands', 'wondrous-items'):
            self.assertIn('https://www.d20pfsrd.com/magic-items/' + category + '/', SEEDS)

    def test_missing_fragment_is_broken_only_when_target_fetched(self):
        pages = {'https://example.org/a/': {'anchors': ['ok']}}
        self.assertEqual(assess_links('https://example.org/a/#missing', pages), 'broken_fragment')
        self.assertEqual(assess_links('https://example.org/unknown/#missing', pages), 'unverified_target')
        self.assertEqual(assess_links('https://example.org/a/#ok', pages), 'verified_fragment')


if __name__ == '__main__':
    unittest.main()
