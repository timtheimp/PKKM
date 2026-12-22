"""Read-only lookup of caller-selected, captured wrists-slot tables."""
import copy, hashlib, json, re
from functools import lru_cache
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
SOURCE='https://www.d20pfsrd.com/magic-items/wondrous-items/'
INVENTORY_SHA256='001eb067cb9da1ae982e56be1f43c19a10b2084800de6686856aa490c0b2bc66'
RESPONSE_SHA256='1f007e0afe93f9f42321936ef9c576beec819ea349988d379380e33473f169c5'
BINDINGS={'lesser-minor': (63, 'Lesser Minor Wrists', 'table-wrists-slot-lesser-minor', '384187d3567c755e5a5e01c22ffabecc12a31b29009939e1c113fe23c252a9d8', '9d474708f427915e0ed91e485cedc05f1011461542948719ca246e5e9c5a3a0e'), 'greater-minor': (64, 'Greater Minor Wrists', 'table-wrists-slot-greater-minor', '53a7cc5a6d0336a90e276b2f38b32cb9f1e5208bf67d43589107b02d956388a7', '3ef4cb4fbc8e54655b28dbcc95f4538a1d29a4c33d27cfbbcbaad4b032d94bfd'), 'lesser-medium': (65, 'Lesser Medium Wrists', 'table-wrists-slot-lesser-medium', 'b981ae810ac177c8448c4043b6114b1b9ba5c9ec0156a8d2916d006d74b4a461', '2509990e07fc924c2df2dea5f23f8394292642992d4b45a4ab81e1810ccfd440'), 'greater-medium': (66, 'Greater Medium Wrists', 'table-wrists-slot-greater-medium', '88d0ec000b7df4c3a1a0e7933cfc1b9bd54752833b602f0b4e623f26394d5065', '05b1130e949f1432af536ecf885c336f8fadf00d7e69f2399e8a4c7610a840cf'), 'lesser-major': (67, 'Lesser Major Wrists', 'table-wrists-slot-lesser-major', '46d8d6d87c669bf8f3a451fcbc39bcd6959066778455dc977203a93b96b8a053', 'c7c67b4813cae79923f1d3e699b307c6aaf7e62545d1f83b9c5d2438c2a068e4'), 'greater-major': (68, 'Greater Major Wrists', 'table-wrists-slot-greater-major', 'b378439ad6ff88ad3a3f8a8b16549a7f68f1c77535b1e34047a3ed239968d0ca', 'b97e050de20f4546a4dcb6a0065955b6b2f7c6c2d1dbd801784d6ddbe0756f2a')}
def _digest(v): return hashlib.sha256(json.dumps(v,ensure_ascii=False,separators=(',',':')).encode()).hexdigest()
def validate_capture(raw):
 if hashlib.sha256(raw).hexdigest()!=INVENTORY_SHA256: raise ValueError('inventory fingerprint mismatch')
 inv=json.loads(raw); page=next((p for p in inv['pages'] if p['url']==SOURCE),None)
 if page is None or page['sha256']!=RESPONSE_SHA256: raise ValueError('source provenance mismatch')
 manifest=json.loads((ROOT/'references/magic-item-wondrous-wrists-bindings.json').read_text(encoding='utf-8')); result={}
 for tier,(idx,caption,anchor,rowhash,linkhash) in BINDINGS.items():
  b=next((x for x in manifest['bindings'] if x['tier']==tier),None)
  if not b or (b['inventory_table_index'],b['caption'],b['anchor_name'],b['row_text_sha256'],b['cell_links_sha256'])!=(idx,caption,anchor,rowhash,linkhash): raise ValueError(f'wrists binding mismatch for {tier}: {b!r}')
  t=page['tables'][idx]; matrix=[[c['text'] for c in r['cells']] for r in t['rows']]
  links=[[[[l['text'],l['href']] for l in c['links']] for c in r['cells']] for r in t['rows']]
  if t['heading']!='Table: Wrists Slot Wondrous Items' or _digest(matrix)!=rowhash or _digest(links)!=linkhash: raise ValueError('wrists fingerprint mismatch')
  if matrix[0]!=['d%','Item','Price']: raise ValueError('wrists wristser mismatch')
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
 if tier not in BINDINGS or type(roll)is not int or not 1<=roll<=100: raise ValueError('select supported wrists tier and integer d100 result')
 idx,caption,anchor,rowhash,linkhash=BINDINGS[tier]; rows=_capture()[tier][roll]
 meta={'selection':'caller_selected','tier':tier,'roll':roll,'table_index':idx,'caption':caption,'anchor':anchor,'source_url':SOURCE,'source_response_sha256':RESPONSE_SHA256,'inventory_sha256':INVENTORY_SHA256,'cell_matrix_sha256':rowhash,'cell_links_sha256':linkhash}
 if len(rows)!=1: return {**meta,'status':'pending_source_gap','row':None}
 return {**meta,'status':'captured_row','row':copy.deepcopy(rows[0])}
