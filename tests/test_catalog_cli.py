import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

PROJECT_ROOT = Path(__file__).resolve().parents[1]
if len(sys.argv) == 3:
    EXECUTABLE = Path(sys.argv[1])
    CATALOG = Path(sys.argv[2])
else:
    executable = os.environ.get("PKKM_TEST_EXECUTABLE")
    if not executable:
        raise RuntimeError(
            "Specify PKKM_TEST_EXECUTABLE or run test_catalog_cli.py with executable and catalog paths"
        )
    EXECUTABLE = Path(executable)
    CATALOG = PROJECT_ROOT / "assets" / "building_catalog.json"
sys.argv = [sys.argv[0]]


class ExecutableSelectionTests(unittest.TestCase):
    def test_explicit_environment_path_overrides_stale_builds(self):
        env = os.environ.copy()
        env["PKKM_TEST_EXECUTABLE"] = str(PROJECT_ROOT / "chosen" / "pkkm.exe")
        result = subprocess.run(
            [sys.executable, "-c", "import runpy; print(runpy.run_path('tests/test_catalog_cli.py')['EXECUTABLE'])"],
            cwd=PROJECT_ROOT, env=env, capture_output=True, text=True, check=True,
        )
        self.assertEqual(result.stdout.strip(), env["PKKM_TEST_EXECUTABLE"])


class CatalogCliTests(unittest.TestCase):
    def make_upkeep_fixture(self, path, source):
        subprocess.run([str(EXECUTABLE), "new", str(path)], check=True, capture_output=True)
        kingdom = json.loads(path.read_text(encoding="utf-8"))
        kingdom["magic_item_upkeep_source"] = source
        kingdom["settlements"] = [{
            "id": "cli.city", "name": "CLI Upkeep", "population": 0, "districts": 1,
            "economy": 0, "loyalty": 0, "stability": 0, "defense": 0,
            "building_inventory": [{"name": "Black Market (2H)", "count": 2}],
            "apply_catalog_stat_effects": False,
            "map": {"rows": 0, "columns": 0, "placements": [], "labels": [], "template_id": ""},
        }]
        kingdom["greenbelt_map"]["hexes"] = [{
            "q": 0, "r": 0, "claimed": True, "claim_turn": 1,
            "settlement_id": "cli.city", "terrain": "unresolved",
            "terrain_notes": "", "improvements": [],
        }]
        kingdom["turn_progress"] = [{"turn": 1, "skipped_step_ids": [],
                                    "completed_step_ids": ["upkeep.stability", "upkeep.consumption"]}]
        path.write_text(json.dumps(kingdom), encoding="utf-8")
        valid = subprocess.run([str(EXECUTABLE), "show", str(path)], capture_output=True, text=True)
        self.assertEqual(valid.returncode, 0, valid.stderr)

    def copy_upkeep_runtime(self, destination, asset):
        destination.mkdir()
        executable = destination / EXECUTABLE.name
        shutil.copy2(EXECUTABLE, executable)
        for name in ("building_catalog.json", asset):
            shutil.copy2(EXECUTABLE.parent / name, destination / name)
        return executable

    def test_apply_honors_selected_source_and_preserves_audit_on_reload(self):
        for source, asset, profile in (
            ("legacy-catalog", "random_magic_item_catalog.json", "d20pfsrd-all-captured"),
            ("capture-tables", "magic-item-tables.json", "d20pfsrd-magic-item-tables-v1"),
        ):
            with self.subTest(source=source), tempfile.TemporaryDirectory() as directory:
                root = Path(directory)
                path = root / "kingdom.json"
                self.make_upkeep_fixture(path, source)
                executable = self.copy_upkeep_runtime(root / "portable", asset)
                result = subprocess.run([str(executable), "random-items-apply", str(path), "42"],
                                        cwd=root, capture_output=True, text=True)
                self.assertEqual(result.returncode, 0, result.stderr)
                self.assertIn("populated 8", result.stdout)
                saved = json.loads(path.read_text(encoding="utf-8"))
                self.assertEqual(saved["magic_item_upkeep_source"], source)
                city = saved["settlements"][0]
                self.assertEqual(city["magic_item_upkeep_turn"], 1)
                self.assertEqual(len(city["random_magic_item_stock"]), 8)
                for stock in city["random_magic_item_stock"]:
                    self.assertEqual(stock["audit"]["source_profile"], profile)
                subprocess.run([str(EXECUTABLE), "show", str(path)], check=True, capture_output=True)
                again = subprocess.run([str(executable), "random-items-apply", str(path), "42"],
                                       cwd=root, capture_output=True, text=True)
                self.assertEqual(again.returncode, 0, again.stderr)
                self.assertIn("populated 0", again.stdout)
                self.assertEqual(json.loads(path.read_text(encoding="utf-8")), saved)

    def test_apply_loads_assets_from_unicode_executable_directory(self):
        for source, asset in (("legacy-catalog", "random_magic_item_catalog.json"),
                              ("capture-tables", "magic-item-tables.json")):
            with self.subTest(source=source), tempfile.TemporaryDirectory() as directory:
                root = Path(directory)
                path = root / "kingdom.json"
                self.make_upkeep_fixture(path, source)
                executable = self.copy_upkeep_runtime(root / "portable-\u57ce", asset)
                result = subprocess.run([str(executable), "random-items-apply", str(path), "42"],
                                        cwd=root, capture_output=True, text=True)
                self.assertEqual(result.returncode, 0, result.stderr)
                self.assertIn("populated 8", result.stdout)
                subprocess.run([str(EXECUTABLE), "show", str(path)], check=True, capture_output=True)

    def test_apply_missing_or_malformed_capture_asset_preserves_save(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            path = root / "kingdom.json"
            self.make_upkeep_fixture(path, "capture-tables")
            executable = self.copy_upkeep_runtime(root / "portable", "random_magic_item_catalog.json")
            before = path.read_bytes()
            for content in (None, "not JSON"):
                with self.subTest(content=content):
                    if content is not None:
                        (executable.parent / "magic-item-tables.json").write_text(content, encoding="utf-8")
                    result = subprocess.run([str(executable), "random-items-apply", str(path), "42"],
                                            cwd=root, capture_output=True, text=True)
                    self.assertNotEqual(result.returncode, 0)
                    self.assertEqual(path.read_bytes(), before)

    @unittest.skipUnless(os.name == "posix", "executable PATH search is POSIX-only")
    def test_posix_path_search_skips_directory_and_non_executable_before_executable(self):
        kingdom = json.loads((PROJECT_ROOT / "examples" / "starter.json").read_text(encoding="utf-8"))
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            cwd = root / "cwd"
            first = root / "first"
            second = root / "second"
            valid = root / "valid"
            cwd.mkdir()
            first.mkdir()
            second.mkdir()
            valid.mkdir()
            name = EXECUTABLE.name
            # A directory and a non-executable regular file must not shadow the later executable.
            (first / name).mkdir()
            non_executable = second / name
            non_executable.write_text("not an executable", encoding="utf-8")
            real_executable = valid / name
            real_executable.write_bytes(EXECUTABLE.read_bytes())
            real_executable.chmod(0o755)
            (valid / "building_catalog.json").write_bytes((EXECUTABLE.parent / "building_catalog.json").read_bytes())
            (valid / "random_magic_item_catalog.json").write_bytes((EXECUTABLE.parent / "random_magic_item_catalog.json").read_bytes())
            save = root / "kingdom.json"
            save.write_text(json.dumps(kingdom), encoding="utf-8")
            env = os.environ.copy()
            env["PATH"] = os.pathsep.join((str(first), str(second), str(valid)))
            result = subprocess.run([name, "show", str(save)], cwd=cwd, env=env,
                                    executable=str(real_executable), capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stderr)

    @unittest.skipUnless(os.name == "posix", "empty PATH components are POSIX-only")
    def test_posix_empty_path_component_searches_current_directory(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            cwd = root / "cwd"
            cwd.mkdir()
            local = cwd / EXECUTABLE.name
            local.write_bytes(EXECUTABLE.read_bytes())
            local.chmod(0o755)
            (cwd / "building_catalog.json").write_bytes((EXECUTABLE.parent / "building_catalog.json").read_bytes())
            save = root / "kingdom.json"
            save.write_text(json.dumps(json.loads((PROJECT_ROOT / "examples" / "starter.json").read_text(encoding="utf-8"))), encoding="utf-8")
            env = os.environ.copy()
            env["PATH"] = os.pathsep.join(("", str(root / "missing")))
            result = subprocess.run([EXECUTABLE.name, "show", str(save)], cwd=cwd, env=env,
                                    executable=str(local), capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stderr)

    def test_commission_audit_quotes_untrusted_values_losslessly(self):
        item = 'Sword | cost 0 BP\n\t\x1b\u0085\u2028"\\'
        recipient = 'Alice | recipient Mallory' + chr(13) + chr(127)
        assertion = {
            'version': 1, 'selected_name': item, 'listed_price_gp': 123,
            'page_url': 'https://example.test/ | sha256 forged\n',
            'page_sha256': 'a' * 64, 'captured_at_utc': 'date | table 999\t',
            'table_index': 2, 'row_index': 3,
            'table_heading': 'heading | column forged\u2029',
            'table_column': 'column | book forged\x01', 'book_label': 'book | cost 0 BP"\\',
        }
        kingdom = json.loads((PROJECT_ROOT / 'examples' / 'starter.json').read_text(encoding='utf-8'))
        kingdom['commissions'] = [{'turn': 1, 'item_name': item, 'recipient': recipient,
                                   'cost_bp': 3, 'exotic_crafters_available': 1,
                                   'source_assertion': assertion}]
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / 'commission.json'
            path.write_text(json.dumps(kingdom), encoding='utf-8')
            before = path.read_bytes()
            result = subprocess.run([str(EXECUTABLE), 'show', str(path)],
                                    capture_output=True, check=True)
            self.assertEqual(path.read_bytes(), before)
        lines = result.stdout.decode('utf-8').splitlines()
        audit = [line for line in lines if line.startswith(' Commission | ')]
        self.assertEqual(len(audit), 1)
        fields = audit[0].split(' | ')
        self.assertEqual(len(fields), 15)
        def quoted(value):
            return json.dumps(value, ensure_ascii=True).replace('|', r'\u007c')
        self.assertEqual(fields[2], 'item ' + quoted(item))
        self.assertEqual(fields[3], 'recipient ' + quoted(recipient))
        self.assertEqual(fields[4], 'cost 3 BP')
        self.assertEqual(fields[6], 'selected ' + quoted(item))
        self.assertEqual(fields[8], 'page ' + quoted(assertion['page_url']))
        self.assertEqual(fields[9], 'sha256 ' + 'a' * 64)
        self.assertEqual(fields[10], 'captured ' + quoted(assertion['captured_at_utc']))
        # table/row and remaining source fields are independently delimited.
        self.assertEqual(fields[11:], [
            'table 2 row 3', 'heading ' + quoted(assertion['table_heading']),
            'column ' + quoted(assertion['table_column']), 'book ' + quoted(assertion['book_label'])])

    def run_settlement_preview(self, apply_effects):
        kingdom = json.loads((PROJECT_ROOT / "examples" / "starter.json").read_text(encoding="utf-8"))
        kingdom["schema_version"] = 6
        kingdom["settlements"] = [{
            "name": "CLI Preview",
            "population": 0,
            "districts": 0,
            "economy": 0,
            "loyalty": 0,
            "stability": 0,
            "defense": 0,
            "building_inventory": [{"name": "Academy", "count": 2}],
            "apply_catalog_stat_effects": apply_effects,
            "map": {"rows": 0, "columns": 0, "placements": []},
        }, {
            "name": "Empty Settlement",
            "population": 250,
            "districts": 1,
            "economy": 0,
            "loyalty": 0,
            "stability": 0,
            "defense": 0,
            "building_inventory": [],
            "apply_catalog_stat_effects": False,
            "map": {"rows": 0, "columns": 0, "placements": []},
        }]
        with tempfile.TemporaryDirectory() as directory:
            save_path = Path(directory) / "effects.json"
            save_path.write_text(json.dumps(kingdom), encoding="utf-8")
            result = subprocess.run(
                [str(EXECUTABLE), "show", str(save_path)],
                check=True,
                capture_output=True,
                text=True,
            )
        return result.stdout

    def test_cli_reports_project_version(self):
        result = subprocess.run(
            [str(EXECUTABLE), "--version"],
            check=True,
            capture_output=True,
            text=True,
        )
        self.assertEqual(result.stdout.strip(), "PKKM 0.1.13")
        alias_result = subprocess.run(
            [str(EXECUTABLE), "version"],
            check=True,
            capture_output=True,
            text=True,
        )
        self.assertEqual(alias_result.stdout.strip(), "PKKM 0.1.13")
        version_flag = subprocess.run(
            [str(EXECUTABLE), "--version"],
            check=True,
            capture_output=True,
            text=True,
        )
        self.assertEqual(alias_result.stdout, version_flag.stdout)
        help_result = subprocess.run(
            [str(EXECUTABLE), "--help"],
            check=True,
            capture_output=True,
            text=True,
        )
        self.assertIn("Usage: pkkm --help | --version", help_result.stdout)
        help_alias = subprocess.run(
            [str(EXECUTABLE), "help"],
            check=True,
            capture_output=True,
            text=True,
        )
        self.assertEqual(help_alias.stdout, help_result.stdout)
        invalid_result = subprocess.run(
            [str(EXECUTABLE), "unknown-command"],
            check=False,
            capture_output=True,
            text=True,
        )
        self.assertEqual(invalid_result.returncode, 2)
        self.assertIn("Usage: pkkm --help | --version", invalid_result.stderr)


    def test_catalog_emits_one_physical_line_per_improvement(self):
        result = subprocess.run(
            [str(EXECUTABLE), "catalog", str(CATALOG)],
            check=True,
            capture_output=True,
            text=True,
        )
        lines = result.stdout.splitlines()
        self.assertEqual(len(lines), 70)
        university = [line for line in lines if line.startswith("University | Data row 67 |")]
        self.assertEqual(len(university), 1)
        self.assertIn("4 minor scrolls or wondrous items", university[0])

    def test_catalog_stat_effects_are_preview_only_by_default(self):
        output = self.run_settlement_preview(False)
        self.assertIn("catalog effects preview (not applied)", output)
        self.assertIn("Audit records | Turn actions 0", output)
        self.assertIn("Economy +4 | Loyalty +4", output)
        self.assertIn("Improvements 0", output)
        self.assertIn("population 1000", output)
        self.assertIn("market base", output)
        self.assertIn("catalog cost", output)
        self.assertIn("Other previews: Corruption", output)
        self.assertIn("Empty Settlement | population 250 | districts 1 | lots 0", output)

    def test_opted_in_catalog_stat_effects_are_applied_to_kingdom_totals(self):
        output = self.run_settlement_preview(True)
        self.assertIn("catalog stat bonuses applied to kingdom totals", output)
        self.assertIn("Economy +4 | Loyalty +4 | Stability 0", output)
        self.assertIn("Defense/Unrest preview only", output)
        self.assertIn("Improvements +4", output)

    def test_unknown_price_availability_is_not_reported_as_no(self):
        kingdom = json.loads((PROJECT_ROOT / "examples" / "starter.json").read_text(encoding="utf-8"))
        kingdom["settlements"] = [{"name": "Unknown Market", "population": 0, "districts": 0,
                                  "economy": 0, "loyalty": 0, "stability": 0, "defense": 0,
                                  "building_inventory": [], "map": {"rows": 0, "columns": 0, "placements": []},
                                  "random_magic_item_stock": [
            {"tier": "minor", "slot_index": 1, "state": "generated", "item_name": "Mystery", "price_gp": None}
        ]}]
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "unknown.json"
            path.write_text(json.dumps(kingdom), encoding="utf-8")
            result = subprocess.run([str(EXECUTABLE), "random-items-availability", str(path), "1000", "42"],
                                    check=True, capture_output=True, text=True)
        self.assertIn("available unknown | price_unknown", result.stdout)

    def test_random_magic_item_catalog_resolves_beside_copied_executable_from_other_cwd(self):
        kingdom = json.loads((PROJECT_ROOT / "examples" / "starter.json").read_text(encoding="utf-8"))
        kingdom["schema_version"] = 6
        kingdom["settlements"] = [{
            "name": "Portable Runtime City", "population": 0, "districts": 0,
            "economy": 0, "loyalty": 0, "stability": 0, "defense": 0,
            "building_inventory": [{"name": "Black Market (2H)", "count": 2}],
            "apply_catalog_stat_effects": False,
            "map": {"rows": 0, "columns": 0, "placements": []},
        }]
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            install = root / "安装雪国" / "portable" / "bin"
            cwd = root / "unrelated-working-directory"
            install.mkdir(parents=True)
            cwd.mkdir()
            copied_executable = install / EXECUTABLE.name
            copied_executable.write_bytes(EXECUTABLE.read_bytes())
            (install / "building_catalog.json").write_bytes(
                (EXECUTABLE.parent / "building_catalog.json").read_bytes()
            )
            (install / "random_magic_item_catalog.json").write_bytes(
                (EXECUTABLE.parent / "random_magic_item_catalog.json").read_bytes()
            )
            save_path = root / "city.json"
            save_path.write_text(json.dumps(kingdom), encoding="utf-8")
            env = os.environ.copy()
            env["PATH"] = str(install) + os.pathsep + env.get("PATH", "")
            result = subprocess.run(
                [copied_executable.name, "random-items", str(save_path), "42"],
                cwd=cwd, env=env, executable=str(copied_executable), capture_output=True, text=True,
            )
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn("Portable Runtime City | seed 42 | source profile d20pfsrd-all-captured | catalog records 1014", result.stdout)
            self.assertEqual(result.stdout.count("random item |"), 8)

    def test_random_magic_item_catalog_missing_beside_executable_fails_clearly(self):
        kingdom = json.loads((PROJECT_ROOT / "examples" / "starter.json").read_text(encoding="utf-8"))
        kingdom["settlements"] = [{
            "name": "Missing Runtime Catalog", "population": 0, "districts": 0,
            "economy": 0, "loyalty": 0, "stability": 0, "defense": 0,
            "building_inventory": [], "map": {"rows": 0, "columns": 0, "placements": []},
        }]
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            install = root / "安装雪国" / "copied" / "bin"
            cwd = root / "different-cwd"
            install.mkdir(parents=True)
            cwd.mkdir()
            copied_executable = install / EXECUTABLE.name
            copied_executable.write_bytes(EXECUTABLE.read_bytes())
            (install / "building_catalog.json").write_bytes(
                (EXECUTABLE.parent / "building_catalog.json").read_bytes()
            )
            save_path = root / "city.json"
            save_path.write_text(json.dumps(kingdom), encoding="utf-8")
            result = subprocess.run(
                [str(copied_executable), "random-items", str(save_path), "42"],
                cwd=cwd, capture_output=True, text=True,
            )
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("Cannot open random magic-item catalog", result.stderr)
        self.assertIn("random_magic_item_catalog.json", result.stderr)

    def test_random_magic_item_preview_is_seeded_and_non_mutating(self):
        kingdom = json.loads((PROJECT_ROOT / "examples" / "starter.json").read_text(encoding="utf-8"))
        kingdom["schema_version"] = 6
        kingdom["settlements"] = [{
            "name": "Random Item Settlement",
            "population": 0,
            "districts": 0,
            "economy": 0,
            "loyalty": 0,
            "stability": 0,
            "defense": 0,
            "building_inventory": [{"name": "Black Market (2H)", "count": 2}],
            "apply_catalog_stat_effects": False,
            "map": {"rows": 0, "columns": 0, "placements": []},
        }]
        with tempfile.TemporaryDirectory() as directory:
            save_path = Path(directory) / "random-items.json"
            save_path.write_text(json.dumps(kingdom), encoding="utf-8")
            before = save_path.read_bytes()
            result = subprocess.run(
                [str(EXECUTABLE), "random-items", str(save_path), "42"],
                check=True,
                capture_output=True,
                text=True,
            )
            self.assertEqual(save_path.read_bytes(), before)
        self.assertIn("Random Item Settlement | seed 42 | source profile d20pfsrd-all-captured | catalog records 1014 | slots minor 4 medium 2 major 2", result.stdout)
        self.assertEqual(result.stdout.count("random item |"), 8)
        self.assertIn("category roll", result.stdout)
        self.assertIn("variant ", result.stdout)
        self.assertIn("lesser/greater variant selected 50/50", result.stdout)

    def test_random_magic_item_upkeep_populates_and_persists_stock(self):
        kingdom = json.loads((PROJECT_ROOT / "examples" / "starter.json").read_text(encoding="utf-8"))
        kingdom["schema_version"] = 6
        kingdom["settlements"] = [{
            "name": "Upkeep Settlement",
            "population": 0,
            "districts": 0,
            "economy": 0,
            "loyalty": 0,
            "stability": 0,
            "defense": 0,
            "building_inventory": [{"name": "Black Market (2H)", "count": 2}],
            "apply_catalog_stat_effects": False,
            "map": {"rows": 0, "columns": 0, "placements": []},
        }]
        with tempfile.TemporaryDirectory() as directory:
            save_path = Path(directory) / "upkeep.json"
            save_path.write_text(json.dumps(kingdom), encoding="utf-8")
            before = save_path.read_bytes()
            applied = subprocess.run(
                [str(EXECUTABLE), "random-items-apply", str(save_path), "42"],
                capture_output=True,
                text=True,
            )
            self.assertNotEqual(applied.returncode, 0)
            self.assertEqual(save_path.read_bytes(), before)


if __name__ == "__main__":
    unittest.main()
