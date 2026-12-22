import pathlib
import unittest
from source_contract_tools import function_body


SOURCE = pathlib.Path(__file__).resolve().parents[1] / 'src' / 'windows_app.cpp'


class AcknowledgementFailClosedTest(unittest.TestCase):
    def test_city_stock_guard_warns_and_fails_closed_without_mutating_state(self):
        source = SOURCE.read_text(encoding='utf-8')
        body = function_body(source, 'guard_auto_city_stock_before_advance')
        self.assertIn('auto_city_stock_unprocessed(state)', body)
        self.assertIn('MessageBoxW(window, message.c_str()', body)
        self.assertIn('return false;', body)
        for mutation in ('pkkm::advance_turn(', 'state.auto_generate_city_magic_items =', 'dirty = true', 'kingdom ='):
            self.assertNotIn(mutation, body)


if __name__ == '__main__':
    unittest.main()
