import importlib
import importlib.util
import unittest


def load_tools():
    if importlib.util.find_spec("source_contract_tools") is None:
        raise AssertionError("source_contract_tools module has not been added")
    return importlib.import_module("source_contract_tools")


class SourceContractToolsTests(unittest.TestCase):
    def test_extracts_function_definition_not_forward_declaration(self):
        source = '''
void target(int value);
void target(
    int value) {
    const char* text = "}";
    // }
    if (value) {
        consume("{", value);
    }
}
void following() { return; }
'''
        body = load_tools().function_body(source, "target")
        self.assertIn('consume("{", value);', body)
        self.assertIn('const char* text = "}";', body)
        self.assertNotIn("following", body)

    def test_ignores_function_call_before_definition(self):
        source = '''
bool wrapper() {
    if (!target()) {
        return false;
    }
    return true;
}
bool target() { return true; }
'''
        body = load_tools().function_body(source, "target")
        self.assertEqual(" return true; ", body)

    def test_extracts_function_using_saved_declaration_text(self):
        source = "void target(int value);\nvoid target(int value) { use(value); }"
        tools = load_tools()
        extractor = getattr(tools, "function_body_from_signature", None)
        self.assertTrue(callable(extractor), "signature-based extraction helper is missing")
        self.assertEqual(" use(value); ", extractor(source, "void target(int value) {"))

    def test_balances_nested_braces_and_ignores_comments_and_literals(self):
        source = r'''void target() {
            const char* quoted = "}";
            const char* raw = R"tag({ unmatched )tag";
            /* } { */
            if (true) { run(); }
        }
'''
        body = load_tools().function_body(source, "target")
        self.assertIn("if (true) { run(); }", body)
        self.assertIn("R\"tag({ unmatched )tag\"", body)

    def test_missing_function_is_a_clear_assertion(self):
        tools = load_tools()
        with self.assertRaisesRegex(AssertionError, "absent_function"):
            tools.function_body("void present() {}", "absent_function")

    def test_between_requires_both_markers(self):
        tools = load_tools()
        self.assertEqual(" body ", tools.between("prefix<start> body <end>suffix", "<start>", "<end>"))
        with self.assertRaisesRegex(AssertionError, "<missing>"):
            tools.between("source", "<missing>", "<end>")
        with self.assertRaisesRegex(AssertionError, "<end>"):
            tools.between("<start> body", "<start>", "<end>")

    def test_missing_ordered_token_is_a_clear_assertion(self):
        tools = load_tools()
        self.assertEqual(2, tools.index_of("x token y", "token"))
        with self.assertRaisesRegex(AssertionError, "missing"):
            tools.index_of("x", "missing")


if __name__ == "__main__":
    unittest.main()
