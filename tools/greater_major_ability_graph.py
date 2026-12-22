"""Greater-major conditional references; selections remain manual and offline."""
import copy
from . import magic_item_other_weapon_graph as parents
from . import manual_weapon_ability_reference as abilities


def resolve(report, parent_roll, bonus=None, category=None, ability_roll=None):
    if bonus is not None and (type(bonus) is not int or bonus not in (1, 2, 3, 4)):
        raise ValueError('invalid ability selection')
    if category not in (None, 'melee', 'ranged', 'ammunition'):
        raise ValueError('unknown weapon category')
    if ability_roll is not None and (type(ability_roll) is not int or not 1 <= ability_roll <= 100):
        raise ValueError('ability roll must be an integer from 1 to 100')
    parent = parents.resolve(report, 'greater major', parent_roll)
    result = {'parent_source': copy.deepcopy(parent['parent_source']), 'parent': copy.deepcopy(parent['parent'])}
    if not 21 <= parent_roll <= 80:
        if bonus is not None or category is not None or ability_roll is not None:
            raise ValueError('ability inputs do not apply to this parent branch')
        result['status'] = 'pending_unsupported'
        return result
    row = result['parent']['source_row']['cells'][1]
    links = row['links']
    expected = ([1] if parent_roll <= 30 or 52 <= parent_roll <= 59 else [2] if parent_roll <= 38 or 60 <= parent_roll <= 67 else [3] if parent_roll <= 46 or 68 <= parent_roll <= 71 else [4] if parent_roll <= 51 or 72 <= parent_roll <= 74 else [4, 1] if parent_roll <= 77 else [3, 2])
    if [x['href'] for x in links] != ['#table-plus%d-weapon-abilities' % b for b in expected]:
        raise ValueError('parent ability link mismatch')
    if bonus is None:
        if category is not None or ability_roll is not None: raise ValueError('ability selection required')
        result.update(status='pending_ability_selection', available_bonuses=expected)
        return result
    if bonus not in expected: raise ValueError('ability not present in parent row')
    result.update(selected_bonus=bonus, routing_unverified=True, routing='gm_selected_conditional_reference')
    if bonus == 4:
        result['status'] = 'pending_missing_plus4_fragment'
        return result
    if category is None:
        if ability_roll is not None: raise ValueError('category required before ability roll')
        result['status'] = 'pending_weapon_category'
    elif category != 'melee':
        result.update(status='pending_unverified_route', category=category)
    elif ability_roll is None:
        result.update(status='pending_nested_roll', category=category)
    else:
        ability = abilities.lookup(bonus + 8, ability_roll)
        if ability['binding']['anchor_name'] != 'table-plus%d-weapon-abilities' % bonus:
            raise ValueError('ability target anchor mismatch')
        result.update(status='pending_unverified_route' if ability['status'] == 'captured_row' else 'pending_source_gap', category=category, ability=ability, unresolved=['source does not verify category routing', 'weapon identity and ability suitability', 'complete item generation'])
    return result
