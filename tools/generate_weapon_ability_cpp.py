"""Generate the validated offline +1 weapon ability capture for C++."""
import json
from pathlib import Path
if __package__:
    from . import manual_weapon_ability_reference as source
else:
    import manual_weapon_ability_reference as source

root = Path(__file__).resolve().parents[1]
page, bindings = source._capture()
for index, filename in [(9, 'weapon_ability_data.inc'), (10, 'weapon_plus2_ability_data.inc'), (11, 'weapon_plus3_ability_data.inc'), (12, 'weapon_plus4_ability_data.inc')]:
    data = {'rows': page['tables'][index]['rows'], 'binding': bindings[index], 'source_url': page['url'], 'source_response_sha256': page['sha256']}
    text = json.dumps(data, ensure_ascii=True, separators=(',', ':'))
    # Each literal remains well below MSVC's maximum size.
    out = ''.join('R"PKKM(' + text[i:i+6000] + ')PKKM",\n' for i in range(0, len(text), 6000))
    (root / 'src' / filename).write_text(out, encoding='utf-8', newline='\n')
