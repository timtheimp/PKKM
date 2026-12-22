"""Read-only lookup of caller-selected, captured neck-slot tables."""
import copy, hashlib, json, re
from functools import lru_cache
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
SOURCE='https://www.d20pfsrd.com/magic-items/wondrous-items/'
INVENTORY_SHA256='001eb067cb9da1ae982e56be1f43c19a10b2084800de6686856aa490c0b2bc66'
RESPONSE_SHA256='1f007e0afe93f9f42321936ef9c576beec819ea349988d379380e33473f169c5'
BINDINGS={'lesser-minor': (51, 'Lesser Minor Neck', 'table-neck-slot-lesser-minor', 'cc9c3f560e58b65049bf7eb06ecccb72974cd75f81dee7ec39f935cd98935b7e', '6c0e05a8eb539f9ff57ccc7d6ae7d85b01fd4b8ff67153203ef9657e77f95cc5'), 'greater-minor': (52, 'Greater Minor Neck', 'table-neck-slot-greater-minor', '9a082fe845698f1118847ddf783bce5ddd9e0fa163c7156cbeccd9b390a6f892', 'b59cadba16a7e5d087870b2e0ce241690b9a2ea19f3288b07d0022541d525c42'), 'lesser-medium': (53, 'Lesser Medium Neck', 'table-neck-slot-lesser-medium', '74616cfd2d65dfe205aa9c85bbeb5914f7a9764194717f3c5aa6ab8e3f864fdc', '46e2a956580ed617ddd4282d554ab2f68a27ec8a88502fd91850faa828afeba8'), 'greater-medium': (54, 'Greater Medium Neck', 'table-neck-slot-greater-medium', '0a1d7ce9929577b5a3ed30a1579df4a7aef8225dc3ad3abbcc8d14e9d6432532', '73302739015ad7c9e2b002cfda9d8279b0f21c5b60ec38927de3e4fcb54393f1'), 'lesser-major': (55, 'Lesser Major Neck', 'table-neck-slot-lesser-major', 'fe201c960376abb4fe0c02b779e92902a9b16f952302314789115b2d7430a17a', '3aa899a11127eea4326bf081d9e2ba5cf6bacd89f4ea7ea99a1c0e9686d3f88a'), 'greater-major': (56, 'Greater Major Neck', 'table-neck-slot-greater-major', '09fa9626327a4668e1496bcd0137a67581614febee67ef5d21487d47fb99dccd', '1b9774edde0942c786ea7358d2019a52f129d05cb387dc179c801095214aeafd')}
def _digest(v): return hashlib.sha256(json.dumps(v,ensure_ascii=False,separators=(',',':')).encode()).hexdigest()
def validate_capture(raw):
 if hashlib.sha256(raw).hexdigest()!=INVENTORY_SHA256: raise ValueError('inventory fingerprint mismatch')
 inv=json.loads(raw); page=next((p for p in inv['pages'] if p['url']==SOURCE),None)
 if page is None or page['sha256']!=RESPONSE_SHA256: raise ValueError('source provenance mismatch')
 manifest=json.loads((ROOT/'references/magic-item-wondrous-neck-bindings.json').read_text(encoding='utf-8')); result={}
 for tier,(idx,caption,anchor,rowhash,linkhash) in BINDINGS.items():
  b=next((x for x in manifest['bindings'] if x['tier']==tier),None)
  if not b or (b['inventory_table_index'],b['caption'],b['anchor_name'],b['row_text_sha256'],b['cell_links_sha256'])!=(idx,caption,anchor,rowhash,linkhash): raise ValueError(f'neck binding mismatch for {tier}: {b!r}')
  t=page['tables'][idx]; matrix=[[c['text'] for c in r['cells']] for r in t['rows']]
  links=[[[[l['text'],l['href']] for l in c['links']] for c in r['cells']] for r in t['rows']]
  if t['heading']!='Table: Neck Slot Wondrous Items' or _digest(matrix)!=rowhash or _digest(links)!=linkhash: raise ValueError('neck fingerprint mismatch')
  if matrix[0]!=['d%','Item','Price']: raise ValueError('neck necker mismatch')
  coverage=[[] for _ in range(101)]
  for row in t['rows'][1:]:
   m=re.fullmatch(r'(\d+)(?:[—–-](\d+))?',row['cells'][0]['text'])
   if not m: raise ValueError('unrecognized source range/footnote row; preserve as uncovered')
   lo,hi=int(m[1]),int(m[2] or m[1])
   if not 1<=lo<=hi<=100: raise ValueError('invalid source range')
   for roll in range(lo,hi+1): coverage[roll].append(row)
  result[tier]=coverage
 return result
def _capture(): return validate_capture((ROOT/'references/magic-item-link-inventory.json').read_bytes())
def lookup(tier,roll):
 if tier not in BINDINGS or type(roll)is not int or not 1<=roll<=100: raise ValueError('select supported neck tier and integer d100 result')
 idx,caption,anchor,rowhash,linkhash=BINDINGS[tier]; rows=_capture()[tier][roll]
 meta={'selection':'caller_selected','tier':tier,'roll':roll,'table_index':idx,'caption':caption,'anchor':anchor,'source_url':SOURCE,'source_response_sha256':RESPONSE_SHA256,'inventory_sha256':INVENTORY_SHA256,'cell_matrix_sha256':rowhash,'cell_links_sha256':linkhash}
 if len(rows)!=1: return {**meta,'status':'pending_source_gap','row':None}
 return {**meta,'status':'captured_row','row':copy.deepcopy(rows[0])}
