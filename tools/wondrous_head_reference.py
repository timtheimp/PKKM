"""Read-only lookup of caller-selected, captured head-slot tables."""
import copy, hashlib, json, re
from functools import lru_cache
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
SOURCE='https://www.d20pfsrd.com/magic-items/wondrous-items/'
INVENTORY_SHA256='001eb067cb9da1ae982e56be1f43c19a10b2084800de6686856aa490c0b2bc66'
RESPONSE_SHA256='1f007e0afe93f9f42321936ef9c576beec819ea349988d379380e33473f169c5'
BINDINGS={'lesser-minor': (39, 'Lesser Minor Head', 'table-head-slot-lesser-minor', '4f57f1a1a0349338cf80afe6ce6aad975826c241270927768306a241437980fa', '072116b4c39a384f6ee5fd2b60fc72d8ff1b1f72d581081edb35432bb99b9e31'), 'greater-minor': (40, 'Greater Minor Head', 'table-head-slot-greater-minor', 'ff0861c30003b745c90b5664d178a56d278504d6a6221d83364deb83ec52f0b1', 'f08931f3eb63c15f1d527df86baf82a2ce264551d153879646d9bb2b991ef6f3'), 'lesser-medium': (41, 'Lesser Medium Head', 'table-head-slot-lesser-medium', 'e7b30cc8fc8201f48c5ee36faeb5ec372e3aa77dc5e418a6e97fde5a5adfbc3e', '20a807ed02d54c77f31c1892b76531eb2af9a00122e467af75fda0dcbdb68a29'), 'greater-medium': (42, 'Greater Medium Head', 'table-head-slot-greater-medium', 'b6adbc7ab62bfbe4326bfc7347a6cea5a20994b33eaa37c002ae8c763627db07', '3adce6279e98a7ce49b3c3ef69d045dee52d77b4635f83f72e35723ffd6499ce'), 'lesser-major': (43, 'Lesser Major Head', 'table-head-slot-lesser-major', 'a26cf77c5bfedcb063c5400b7eb986ea37a723c9eaa0fbcc83b850762ad41dd9', '1c07911696f8f7296abadf64e587cafe1bab8707e64ed6f4fda9568c4061fbf5'), 'greater-major': (44, 'Greater Major Head Item', 'table-head-slot-greater-major', 'afb798073c341f10adcf89e3f48bdb246aea5173a376d0f18f9a623f081494d9', '95df29292e0b768408ebb3df3c7907f5a4e10091edf885cb27c9f0b28bd74a10')}
def _digest(v): return hashlib.sha256(json.dumps(v,ensure_ascii=False,separators=(',',':')).encode()).hexdigest()
def validate_capture(raw):
 if hashlib.sha256(raw).hexdigest()!=INVENTORY_SHA256: raise ValueError('inventory fingerprint mismatch')
 inv=json.loads(raw); page=next((p for p in inv['pages'] if p['url']==SOURCE),None)
 if page is None or page['sha256']!=RESPONSE_SHA256: raise ValueError('source provenance mismatch')
 manifest=json.loads((ROOT/'references/magic-item-wondrous-head-bindings.json').read_text(encoding='utf-8')); result={}
 for tier,(idx,caption,anchor,rowhash,linkhash) in BINDINGS.items():
  b=next((x for x in manifest['bindings'] if x['tier']==tier),None)
  if not b or (b['inventory_table_index'],b['caption'],b['anchor_name'],b['row_text_sha256'],b['cell_links_sha256'])!=(idx,caption,anchor,rowhash,linkhash): raise ValueError(f'head binding mismatch for {tier}: {b!r}')
  t=page['tables'][idx]; matrix=[[c['text'] for c in r['cells']] for r in t['rows']]
  links=[[[[l['text'],l['href']] for l in c['links']] for c in r['cells']] for r in t['rows']]
  if t['heading']!='Table: Head Slot Wondrous Items' or _digest(matrix)!=rowhash or _digest(links)!=linkhash: raise ValueError('head fingerprint mismatch')
  if matrix[0]!=['d%','Item','Price']: raise ValueError('head header mismatch')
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
 if tier not in BINDINGS or type(roll)is not int or not 1<=roll<=100: raise ValueError('select supported head tier and integer d100 result')
 idx,caption,anchor,rowhash,linkhash=BINDINGS[tier]; rows=_capture()[tier][roll]
 meta={'selection':'caller_selected','tier':tier,'roll':roll,'table_index':idx,'caption':caption,'anchor':anchor,'source_url':SOURCE,'source_response_sha256':RESPONSE_SHA256,'inventory_sha256':INVENTORY_SHA256,'cell_matrix_sha256':rowhash,'cell_links_sha256':linkhash}
 if len(rows)!=1: return {**meta,'status':'pending_source_gap','row':None}
 return {**meta,'status':'captured_row','row':copy.deepcopy(rows[0])}
