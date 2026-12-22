import importlib.util
import pathlib
import tempfile
import unittest
from unittest import mock

ROOT = pathlib.Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('runner', ROOT / 'tests/run_frozen_armor_divergence.py')
runner = importlib.util.module_from_spec(spec)
spec.loader.exec_module(runner)


class RunnerTests(unittest.TestCase):
    def test_generated_target_links_capture_lookup_implementation(self):
        generated = []
        def inspect_configure(*args, **kwargs):
            source_dir = pathlib.Path(args[args.index('-S') + 1])
            generated.append((source_dir / 'CMakeLists.txt').read_text(encoding='utf-8'))
            raise RuntimeError('configuration inspected')
        with tempfile.TemporaryDirectory() as parent:
            with mock.patch.dict(runner.os.environ, {'TMPDIR': parent}), mock.patch.object(runner, 'run', side_effect=inspect_configure):
                with self.assertRaisesRegex(RuntimeError, 'configuration inspected'):
                    runner.main([])
            self.assertEqual(list(pathlib.Path(parent).iterdir()), [])
        self.assertEqual(len(generated), 1)
        implementation = (ROOT / 'src/magic_item_tables.cpp').as_posix()
        self.assertIn('"' + implementation + '"', generated[0])

    def test_explicit_generator_and_toolchain_forwarded_and_cleaned_on_failure(self):
        with tempfile.TemporaryDirectory() as parent:
            with mock.patch.dict(runner.os.environ, {'TMPDIR': parent}), mock.patch.object(runner, 'run', side_effect=RuntimeError('configure failed')) as run:
                with self.assertRaisesRegex(RuntimeError, 'configure failed'):
                    runner.main(['--generator', 'Visual Studio 17 2022', '--architecture', 'x64', '--toolset', 'v143'])
                args = run.call_args.args
                self.assertEqual(args[-6:], ('-G', 'Visual Studio 17 2022', '-A', 'x64', '-T', 'v143'))
                self.assertEqual(list(pathlib.Path(parent).iterdir()), [])


if __name__ == '__main__':
    unittest.main()
