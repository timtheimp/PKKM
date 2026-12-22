"""Explicit, conditional lookup of one captured greater-minor weapon branch.

This is a review tool, not automatic generation or a stock operation. A caller
must explicitly identify the weapon category and supply both d100 results.
"""
import copy
from . import magic_item_other_weapon_graph as parents
from . import manual_weapon_ability_reference as abilities


def resolve(report, parent_roll, category=None, ability_roll=None):
    if category not in (None, 'melee', 'ranged', 'ammunition'):
        raise ValueError('unknown weapon category')
    if ability_roll is not None and (type(ability_roll) is not int or not 1 <= ability_roll <= 100):
        raise ValueError('ability roll must be an integer from 1 to 100')
    parent = parents.resolve(report, 'greater minor', parent_roll)
    result = {'parent_source': copy.deepcopy(parent['parent_source']),
              'parent': copy.deepcopy(parent['parent'])}
    if not 54 <= parent_roll <= 80:
        if category is not None or ability_roll is not None:
            raise ValueError('ability inputs do not apply to this parent branch')
        result['status'] = 'pending_unsupported'
        return result
    row = result['parent']['source_row']['cells'][1]
    if row['text'] != '+1 weapon with one +1 special ability1' or [x['href'] for x in row['links']] != ['#table-plus1-weapon-abilities']:
        raise ValueError('parent ability link mismatch')
    if category is None:
        if ability_roll is not None:
            raise ValueError('category required before ability roll')
        result['status'] = 'pending_weapon_category'
    elif category != 'melee':
        result.update(status='pending_unverified_route', category=category)
    elif ability_roll is None:
        result.update(status='pending_nested_roll', category=category)
    else:
        ability = abilities.lookup(9, ability_roll)
        if ability['binding']['anchor_name'] != 'table-plus1-weapon-abilities':
            raise ValueError('ability target anchor mismatch')
        result.update(status='pending_unverified_route' if ability['status'] == 'captured_row' else 'pending_source_gap',
                      category=category, ability=ability, routing_unverified=True,
                      routing='gm_selected_conditional_reference',
                      unresolved=['source does not verify category routing', 'weapon identity and ability suitability', 'complete item generation'])
    return result
