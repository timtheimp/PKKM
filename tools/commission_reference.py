"""Reviewed exact-name selection references, not crafting or commission rules.

The caller supplies the captured inventory and explicit review manifest. Only
reviewed rows are returned; unknown names are not evidence of invalidity.
"""


def build_catalog(inventory, review):
    if inventory.get('schema_version') != 1 or review.get('schema_version') != 1:
        raise ValueError('unsupported schema')
    if inventory.get('captured_at_utc') != review.get('captured_at_utc'):
        raise ValueError('capture timestamp mismatch')
    result = []
    names = set()
    for entry in review['entries']:
        try:
            pages = [p for p in inventory['pages'] if p['url'] == entry['page_url']]
            if len(pages) != 1:
                raise ValueError('missing or ambiguous page')
            page = pages[0]
            if page['sha256'] != entry['page_sha256']:
                raise ValueError('page hash mismatch')
            ti, ri = entry['table_index'], entry['row_index']
            if type(ti) is not int or type(ri) is not int or ti < 0 or ri < 1:
                raise ValueError('invalid source indices')
            table = page['tables'][ti]
            header, cells = table['rows'][0]['cells'], table['rows'][ri]['cells']
            links = cells[1]['links']
            name = entry['name']
            if not isinstance(name, str) or name.strip().casefold() in {'', '-', '—', 'roll again', 'none', 'n/a'}:
                raise ValueError('placeholder name')
            suffix = entry.get('definition_variant_suffix', '')
            if not isinstance(suffix, str) or (suffix and (not suffix.startswith(' +') or not suffix[2:].isdigit() or int(suffix[2:]) < 1)):
                raise ValueError('invalid definition variant suffix')
            if (entry['definition_heading'].strip() + suffix).casefold() != name.strip().casefold():
                raise ValueError('definition heading mismatch')
            expected_price = entry['price_gp']
            if expected_price is not None and (type(expected_price) is not int or expected_price < 0 or cells[2]['text'] != format(expected_price, ',')):
                raise ValueError('inconsistent reviewed price')
            if (table['heading'] != entry['table_heading'] or
                [c['text'] for c in header] != ['d%', entry['table_column'], 'Price (gp)', 'Source'] or
                len(cells) != 4 or cells[1]['text'] != entry['name'] or
                cells[2]['text'] != entry['price_text'] or cells[3]['text'] != entry['book_label'] or
                len(links) != 1 or links[0]['href'] != entry['definition_url'] or
                links[0]['text'] != entry['name']):
                raise ValueError('reviewed row mismatch')
            if entry['name'] in names:
                raise ValueError('duplicate reviewed name')
            names.add(entry['name'])
            result.append({'name': entry['name'], 'definition_url': entry['definition_url'],
                           'price_gp': expected_price, 'price_text': entry['price_text'],
                           'definition_heading': entry['definition_heading'],
                           'source': {'url': page['url'], 'sha256': page['sha256'],
                                      'captured_at_utc': inventory['captured_at_utc'],
                                      'table_index': ti, 'row_index': ri,
                                      'heading': table['heading'], 'column': entry['table_column'],
                                      'book_label': entry['book_label']}})
        except (KeyError, IndexError, TypeError) as exc:
            raise ValueError('invalid reviewed capture') from exc
    return result


def select_exact(catalog, name):
    """Return an exact reviewed name, or None (which does not mean invalid)."""
    return next ( (item for item in catalog if item['name'] == name), None )
