"""Compile an isolated behavioral regression with a deliberately divergent current validator.

Run: python tests/run_frozen_armor_divergence.py
All generated sources and build products live in TMPDIR; repository sources are untouched.
"""
from pathlib import Path
import argparse
import os
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SOURCES = ["building_catalog.cpp", "greenbelt.cpp", "commission_catalog.cpp",
           "commission_armor_reference.cpp", "magic_armor_reference.cpp", "spell_item_profiles.cpp",
           "scroll_reference.cpp", "wand_reference.cpp", "potion_reference.cpp",
           "pending_spell_preview.cpp", "pending_armor_preview.cpp", "armor_v1/reference.cpp",
           "armor_v1/resolver.cpp", "magic_item_tables.cpp"]

def run(*args, **kwargs):
    print('+', *map(str, args), flush=True)
    return subprocess.run(args, check=True, **kwargs)

def replace_once(text, old, new):
    if text.count(old) != 1:
        raise RuntimeError(f'expected exactly one injection site: {old!r}')
    return text.replace(old, new, 1)

def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--generator', choices=['Visual Studio 17 2022', 'Visual Studio 18 2026'],
                        help='supported Visual Studio generator; omitted uses CMake default')
    parser.add_argument('--architecture', help='CMake generator platform, e.g. x64')
    parser.add_argument('--toolset', help='CMake generator toolset, e.g. v143')
    args = parser.parse_args(argv)
    source = (ROOT / 'src/kingdom.cpp').read_text(encoding='utf-8')
    changed = replace_once(source, 'const int minor[] = {4,9,44,46,46,81,81,91,100};',
                           'const int minor[] = {0,9,44,46,46,81,81,91,100};')
    # Negative control: wrongly apply the current validator to versioned archives.
    mutant = replace_once(changed,
        '!stock.armor_resolution && stock.source_validation_identity.empty() && a.algorithm',
        '!stock.armor_resolution && a.algorithm')
    with tempfile.TemporaryDirectory(prefix='pkkm-armor-divergence-', dir=os.environ.get('TMPDIR')) as temp:
        tmp = Path(temp)
        copied = tmp / 'kingdom.cpp'
        copied.write_text(changed, encoding='utf-8')
        def cmake_path(path):
            return str(path).replace('\\', '/')
        sources = '\n'.join(f'  "{cmake_path(ROOT / "src" / s)}"' for s in SOURCES)
        (tmp / 'CMakeLists.txt').write_text(f'''cmake_minimum_required(VERSION 3.20)
project(frozen_divergence LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_executable(divergence "${{CMAKE_CURRENT_SOURCE_DIR}}/kingdom.cpp"
  "{cmake_path(ROOT / 'tests/frozen_armor_divergence.cpp')}"
{sources})
target_include_directories(divergence PRIVATE "{cmake_path(ROOT / 'include')}" "{cmake_path(ROOT / 'third_party')}")
''', encoding='utf-8')
        build = tmp / 'build'
        configure = ['cmake', '-S', str(tmp), '-B', str(build)]
        for flag, value in (('-G', args.generator), ('-A', args.architecture), ('-T', args.toolset)):
            if value:
                configure.extend((flag, value))
        run(*configure)
        run('cmake', '--build', str(build), '--config', 'Release', '--target', 'divergence', '--parallel', '2')
        exe = build / 'Release/divergence.exe' if os.name == 'nt' else build / 'divergence'
        run(str(exe), str(tmp / 'archive.json'))
        copied.write_text(mutant, encoding='utf-8')
        run('cmake', '--build', str(build), '--config', 'Release', '--target', 'divergence', '--parallel', '2')
        result = subprocess.run([str(exe), str(tmp / 'archive.json')], capture_output=True, text=True)
        print('negative control exit:', result.returncode, result.stderr.strip(), flush=True)
        if result.returncode == 0 or 'Random magic-item audit category contradicts roll' not in result.stderr:
            raise RuntimeError('negative control did not fail for the expected category contradiction')
        print('PASS: negative control detects archived validation routed to current validator')

if __name__ == '__main__':
    main()
