import pathlib
import shlex
import unittest


class CIWorkflowTests(unittest.TestCase):
    def test_ui_transaction_owner_is_registered_and_built_before_ctest(self):
        root = pathlib.Path(__file__).resolve().parents[1]
        lines = (root / '.github/workflows/ci.yml').read_text().splitlines()
        build = next(i for i, line in enumerate(lines) if 'run: cmake --build build/ci ' in line)
        ctest = next(i for i, line in enumerate(lines) if 'run: ctest --test-dir build/ci ' in line)
        self.assertLess(build, ctest)
        command = shlex.split(lines[build].split('run:', 1)[1])
        self.assertIn('ui_transaction_owner_tests', command[command.index('--target') + 1:])
        cmake = (root / 'CMakeLists.txt').read_text()
        self.assertIn('add_executable(ui_transaction_owner_tests tests/test_ui_transaction_owner.cpp)', cmake)
        self.assertIn('add_test(NAME ui_transaction_owner COMMAND ui_transaction_owner_tests)', cmake)
        self.assertIn('target_link_libraries(ui_transaction_owner_tests PRIVATE pkkm_core)', cmake)
        self.assertIn('target_compile_definitions(ui_transaction_owner_tests PRIVATE PKKM_OWNER_KINGDOM_TEST)', cmake)

    def test_city_stock_report_target_is_built_before_ctest(self):
        root = pathlib.Path(__file__).resolve().parents[1]
        lines = (root / '.github/workflows/ci.yml').read_text().splitlines()
        build = next(i for i, line in enumerate(lines) if 'run: cmake --build build/ci ' in line)
        ctest = next(i for i, line in enumerate(lines) if 'run: ctest --test-dir build/ci ' in line)
        self.assertLess(build, ctest)
        command = shlex.split(lines[build].split('run:', 1)[1])
        self.assertIn('city_stock_report_tests', command[command.index('--target') + 1:])
        cmake = (root / 'CMakeLists.txt').read_text()
        self.assertIn('add_executable(city_stock_report_tests tests/test_city_stock_report.cpp)', cmake)
        self.assertIn('add_test(NAME city_stock_report_domain COMMAND city_stock_report_tests)', cmake)

    def test_legacy_acknowledgement_test_is_built_before_ctest(self):
        root = pathlib.Path(__file__).resolve().parents[1]
        workflow = (root / '.github/workflows/ci.yml').read_text()
        build = next(line for line in workflow.splitlines() if 'run: cmake --build build/ci ' in line)
        self.assertIn('legacy_upkeep_acknowledgement_tests', shlex.split(build.split('run:', 1)[1]))
        cmake = (root / 'CMakeLists.txt').read_text()
        self.assertIn('add_test(NAME legacy_upkeep_acknowledgement_domain', cmake)

    def test_wondrous_type_oracle_is_registered_and_built_before_ctest(self):
        root = pathlib.Path(__file__).resolve().parents[1]
        lines = (root / '.github/workflows/ci.yml').read_text().splitlines()
        build = next(i for i, line in enumerate(lines) if 'run: cmake --build build/ci ' in line)
        ctest = next(i for i, line in enumerate(lines) if 'run: ctest --test-dir build/ci ' in line)
        self.assertLess(build, ctest)
        self.assertIn('wondrous_type_domain', shlex.split(lines[build].split('run:', 1)[1]))
        self.assertIn('add_test(NAME wondrous_type_source_oracle', (root / 'CMakeLists.txt').read_text())

    def test_wondrous_belt_oracle_is_registered_and_built_before_ctest(self):
        root = pathlib.Path(__file__).resolve().parents[1]
        lines = (root / '.github/workflows/ci.yml').read_text().splitlines()
        build = next(i for i, line in enumerate(lines) if 'run: cmake --build build/ci ' in line)
        ctest = next(i for i, line in enumerate(lines) if 'run: ctest --test-dir build/ci ' in line)
        self.assertLess(build, ctest)
        self.assertIn('wondrous_belt_domain', shlex.split(lines[build].split('run:', 1)[1]))
        self.assertIn('add_test(NAME wondrous_belt_source_oracle', (root / 'CMakeLists.txt').read_text())

    def test_frozen_divergence_runs_as_separate_ci_step_with_matching_generator(self):
        root = pathlib.Path(__file__).resolve().parents[1]
        workflow = (root / '.github/workflows/ci.yml').read_text()
        self.assertIn('python tests/run_frozen_armor_divergence.py --generator "Visual Studio 17 2022" --architecture x64', workflow)
        self.assertNotIn('run_frozen_armor_divergence', (root / 'CMakeLists.txt').read_text())

    def test_release_build_includes_commission_test_before_ctest(self):
        workflow = (pathlib.Path(__file__).resolve().parents[1] / '.github/workflows/ci.yml').read_text()
        lines = workflow.splitlines()
        build = next(i for i, line in enumerate(lines) if 'run: cmake --build build/ci ' in line)
        ctest = next(i for i, line in enumerate(lines) if 'run: ctest --test-dir build/ci ' in line)
        self.assertLess(build, ctest)
        command = shlex.split(lines[build].split('run:', 1)[1])
        self.assertIn('commission_reference_tests', command[command.index('--target') + 1:])

    def test_release_build_includes_commission_armor_test_before_ctest(self):
        workflow = (pathlib.Path(__file__).resolve().parents[1] / '.github/workflows/ci.yml').read_text()
        lines = workflow.splitlines()
        build = next(i for i, line in enumerate(lines) if 'run: cmake --build build/ci ' in line)
        ctest = next(i for i, line in enumerate(lines) if 'run: ctest --test-dir build/ci ' in line)
        self.assertLess(build, ctest)
        command = shlex.split(lines[build].split('run:', 1)[1])
        self.assertIn('commission_armor_reference_tests', command[command.index('--target') + 1:])

    def test_release_build_includes_spell_profile_test_before_ctest(self):
        workflow = (pathlib.Path(__file__).resolve().parents[1] / '.github/workflows/ci.yml').read_text()
        lines = workflow.splitlines()
        build = next(i for i, line in enumerate(lines) if 'run: cmake --build build/ci ' in line)
        ctest = next(i for i, line in enumerate(lines) if 'run: ctest --test-dir build/ci ' in line)
        self.assertLess(build, ctest)
        command = shlex.split(lines[build].split('run:', 1)[1])
        self.assertIn('spell_item_profile_tests', command[command.index('--target') + 1:])

    def test_release_build_includes_scroll_test_before_ctest(self):
        workflow = (pathlib.Path(__file__).resolve().parents[1] / '.github/workflows/ci.yml').read_text()
        lines = workflow.splitlines()
        build = next(i for i, line in enumerate(lines) if 'run: cmake --build build/ci ' in line)
        ctest = next(i for i, line in enumerate(lines) if 'run: ctest --test-dir build/ci ' in line)
        self.assertLess(build, ctest)
        command = shlex.split(lines[build].split('run:', 1)[1])
        self.assertIn('scroll_reference_tests', command[command.index('--target') + 1:])

    def test_release_build_includes_wand_test_before_ctest(self):
        workflow = (pathlib.Path(__file__).resolve().parents[1] / '.github/workflows/ci.yml').read_text()
        lines = workflow.splitlines()
        build = next(i for i, line in enumerate(lines) if 'run: cmake --build build/ci ' in line)
        ctest = next(i for i, line in enumerate(lines) if 'run: ctest --test-dir build/ci ' in line)
        self.assertLess(build, ctest)
        command = shlex.split(lines[build].split('run:', 1)[1])
        self.assertIn('wand_reference_tests', command[command.index('--target') + 1:])

    def test_release_build_includes_armor_test_before_ctest(self):
        workflow = (pathlib.Path(__file__).resolve().parents[1] / '.github/workflows/ci.yml').read_text()
        lines = workflow.splitlines()
        build = next(i for i, line in enumerate(lines) if 'run: cmake --build build/ci ' in line)
        ctest = next(i for i, line in enumerate(lines) if 'run: ctest --test-dir build/ci ' in line)
        self.assertLess(build, ctest)
        command = shlex.split(lines[build].split('run:', 1)[1])
        self.assertIn('magic_armor_reference_tests', command[command.index('--target') + 1:])

    def test_turn_actions_dropdown_native_test_is_built_before_ctest(self):
        root = pathlib.Path(__file__).resolve().parents[1]
        lines = (root / '.github/workflows/ci.yml').read_text().splitlines()
        build = next(i for i, line in enumerate(lines) if 'run: cmake --build build/ci ' in line)
        ctest = next(i for i, line in enumerate(lines) if 'run: ctest --test-dir build/ci ' in line)
        self.assertLess(build, ctest)
        command = shlex.split(lines[build].split('run:', 1)[1])
        targets = command[command.index('--target') + 1:]
        self.assertIn('turn_actions_dropdown_native_tests', targets)
        cmake = (root / 'CMakeLists.txt').read_text()
        self.assertIn('add_test(NAME turn_actions_dropdown_native COMMAND turn_actions_dropdown_native_tests)', cmake)

    def test_commission_ui_native_test_is_built_before_ctest(self):
        root = pathlib.Path(__file__).resolve().parents[1]
        lines = (root / '.github/workflows/ci.yml').read_text().splitlines()
        build = next(i for i, line in enumerate(lines) if 'run: cmake --build build/ci ' in line)
        ctest = next(i for i, line in enumerate(lines) if 'run: ctest --test-dir build/ci ' in line)
        self.assertLess(build, ctest)
        command = shlex.split(lines[build].split('run:', 1)[1])
        targets = command[command.index('--target') + 1:]
        self.assertIn('commission_ui_native_tests', targets)
        cmake = (root / 'CMakeLists.txt').read_text()
        self.assertIn('add_test(NAME commission_ui_native COMMAND commission_ui_native_tests)', cmake)


if __name__ == '__main__':
    unittest.main()
