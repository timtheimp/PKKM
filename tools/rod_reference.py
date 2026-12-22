"""Offline GM-selected rod reference; no stock changes."""
import copy
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1] / "references"

def resolve(table_name, roll):
    """GM-selected rod table lookup.

    table_name: 'rod' | 'metamagic-1' | 'metamagic-2' | 'metamagic-3' | 'lesser-medium' | 'greater-medium' | 'lesser-major' | 'greater-major'
    roll: 1-100
    """
    if table_name not in ('rod', 'metamagic-1', 'metamagic-2', 'metamagic-3', 'lesser-medium', 'greater-medium', 'lesser-major', 'greater-major'):
        raise ValueError('invalid rod table name')
    if not isinstance(table_name, str): return
    if not isinstance(roll, int) or not 1 <= roll <= 100:
        raise ValueError('roll must be integer 1-100')

    # This returns GM-selected reference only; source routing unverified
    return {'table': table_name, 'roll': roll, 'status': 'pending_source_verification'}

if __name__ == '__main__':
    import json, sys
    if len(sys.argv) != 3:
        print(f'Usage: {sys.argv[0]} <table_name> <roll>')
        sys.exit(1)
    result = resolve(sys.argv[1], int(sys.argv[2]))
    print(json.dumps(result, indent=2))