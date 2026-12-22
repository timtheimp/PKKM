"""Offline conditional greater-medium weapon ability references; no stock changes."""
import copy
from . import magic_item_other_weapon_graph as parents
from . import manual_weapon_ability_reference as abilities


def resolve(report, parent_roll, category=None, ability_roll=None):
    if category not in (None, 'melee', 'ranged', 'ammunition'):
        raise ValueError('unknown weapon category')
    if ability_roll is not None and (type(ability_roll) is not int or not 1 <= ability_roll <= 100):
        raise ValueError('ability roll must be an integer from 1 to 100')
    parent = parents.resolve(report, 'greater medium', parent_roll)
    result = {'parent_source': copy.deepcopy(parent['parent_source']), 'parent': copy.deepcopy(parent['parent'])}
    if not 23 <= parent_roll <= 80:
        if category is not None or ability_roll is not None:
            raise ValueError('ability inputs do not apply to this parent branch')
        result['status'] = 'pending_unsupported'
        return result
    if parent_roll <= 32: text, index = '+1 weapon with one +1 special ability1', 9
    elif parent_roll <= 44: text, index = '+1 weapon with one +2 special ability1', 10
    elif parent_roll <= 56: text, index = '+2 weapon with one +1 special ability1', 9
    elif parent_roll <= 68: text, index = '+2 weapon with one +2 special ability1', 10
    else: text, index = '+3 weapon with one +1 special ability1', 9
    anchor = 'table-plus%d-weapon-abilities' % (index - 8)
    row = result['parent']['source_row']['cells'][1]
    if row['text'] != text or [link['href'] for link in row['links']] != ['#' + anchor]:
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
        ability = abilities.lookup(index, ability_roll)
        if ability['binding']['anchor_name'] != anchor:
            raise ValueError('ability target anchor mismatch')
        result.update(status='pending_unverified_route' if ability['status'] == 'captured_row' else 'pending_source_gap',
                      category=category, ability=ability, routing_unverified=True,
                      routing='gm_selected_conditional_reference',
                      unresolved=['source does not verify category routing', 'weapon identity and ability suitability', 'complete item generation'])
    return result
