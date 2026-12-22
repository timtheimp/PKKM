"""Read-only lookup of caller-selected, captured shoulders-slot tables."""
import copy, hashlib, json, re
from functools import lru_cache
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
SOURCE='https://www.d20pfsrd.com/magic-items/wondrous-items/'
INVENTORY_SHA256='001eb067cb9da1ae982e56be1f43c19a10b2084800de6686856aa490c0b2bc66'
RESPONSE_SHA256='1f007e0afe93f9f42321936ef9c576beec819ea349988d379380e33473f169c5'
BINDINGS={'lesser-minor': (57, 'Lesser Minor Shoulders', 'table-shoulders-slot-lesser-minor', '152cd1bc8bed139bfdb3d359a342be41b6f848b0897e2d398a8a91ba784bbd30', '393d4e1a3df4fd83091c7c375fca3ece98bf810744c0a1716f167aa788a58c91'), 'greater-minor': (58, 'Greater Minor Shoulders', 'table-shoulders-slot-greater-minor', 'bd735c0361402d0841f950851e425b37d44c5ff2ef67840cab90210493ed3e99', '4b4685896583218321d5e8a6fb0b087a8e8e03a3df3b523267810a20f4864e53'), 'lesser-medium': (59, 'Lesser Medium Shoulders', 'table-shoulders-slot-lesser-medium', '2e72a2c9e09ce4dfcf4366b97f531ff8275d8e123b44daf7b5e3f86766af8aa1', '9e2b1387dd4cbe10a9d41c0a38375c1e1e9faceeae32715dc54cc207da533cd5'), 'greater-medium': (60, 'Greater Medium Shoulders', 'table-shoulders-slot-greater-medium', 'be3bbb00dddbb1baf4644d4a87266227bd3e3fbc94c09fb675caa3bd9c7ffc3d', 'f1bb539fd9ed54befbd1988f89386cf2c22204cf3988b5304f29c0df45e62e20'), 'lesser-major': (61, 'Lesser Major Shoulders', 'table-shoulders-slot-lesser-major', '9c9a7bc67d4b971b358271e1ccb1867e2f123efbc906520bf03062b28f492c2b', 'fcf55f767ff3937326ffc51d7b350415c1b0c5ddab6463bc5e9fd71b7be5f024'), 'greater-major': (62, 'Greater Major Shoulders', 'table-shoulders-slot-greater-major', '70fabfcd1b11f27dc92473de20e44d952c22c867ce200405474551f3cce10f2c', '64f7ca599594de7f4c326676cc11acadd3244e2ef942fef721cfc897abe48d6e')}
def _digest(v): return hashlib.sha256(json.dumps(v,ensure_ascii=False,separators=(',',':')).encode()).hexdigest()
def validate_capture(raw):
 if hashlib.sha256(raw).hexdigest()!=INVENTORY_SHA256: raise ValueError('inventory fingerprint mismatch')
 inv=json.loads(raw); page=next((p for p in inv['pages'] if p['url']==SOURCE),None)
 if page is None or page['sha256']!=RESPONSE_SHA256: raise ValueError('source provenance mismatch')
 manifest=json.loads((ROOT/'references/magic-item-wondrous-shoulders-bindings.json').read_text(encoding='utf-8')); result={}
 for tier,(idx,caption,anchor,rowhash,linkhash) in BINDINGS.items():
  b=next((x for x in manifest['bindings'] if x['tier']==tier),None)
  if not b or (b['inventory_table_index'],b['caption'],b['anchor_name'],b['row_text_sha256'],b['cell_links_sha256'])!=(idx,caption,anchor,rowhash,linkhash): raise ValueError(f'shoulders binding mismatch for {tier}: {b!r}')
  t=page['tables'][idx]; matrix=[[c['text'] for c in r['cells']] for r in t['rows']]
  links=[[[[l['text'],l['href']] for l in c['links']] for c in r['cells']] for r in t['rows']]
  if t['heading']!='Table: Shoulders Slot Wondrous Items' or _digest(matrix)!=rowhash or _digest(links)!=linkhash: raise ValueError('shoulders fingerprint mismatch')
  if matrix[0]!=['d%','Item','Price']: raise ValueError('shoulders shoulderser mismatch')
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
 if tier not in BINDINGS or type(roll)is not int or not 1<=roll<=100: raise ValueError('select supported shoulders tier and integer d100 result')
 idx,caption,anchor,rowhash,linkhash=BINDINGS[tier]; rows=_capture()[tier][roll]
 meta={'selection':'caller_selected','tier':tier,'roll':roll,'table_index':idx,'caption':caption,'anchor':anchor,'source_url':SOURCE,'source_response_sha256':RESPONSE_SHA256,'inventory_sha256':INVENTORY_SHA256,'cell_matrix_sha256':rowhash,'cell_links_sha256':linkhash}
 if len(rows)!=1: return {**meta,'status':'pending_source_gap','row':None}
 return {**meta,'status':'captured_row','row':copy.deepcopy(rows[0])}
