"""Read-only lookup of caller-selected, captured eyes-slot tables."""
import copy, hashlib, json, re
from functools import lru_cache
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
SOURCE='https://www.d20pfsrd.com/magic-items/wondrous-items/'
INVENTORY_SHA256='001eb067cb9da1ae982e56be1f43c19a10b2084800de6686856aa490c0b2bc66'
RESPONSE_SHA256='1f007e0afe93f9f42321936ef9c576beec819ea349988d379380e33473f169c5'
BINDINGS={'lesser-minor': (21, 'Lesser Minor Eye', 'table-eyes-slot-lesser-minor', '077cf346a12a4c11ea5d839127b8db75970b21a6e76dc552752435c95f08bce6', '862c1cb99e4c1622658355abca934c163fc4dcef45b869dc6faa6e7527b88664'), 'greater-minor': (22, 'Greater Minor Eye', 'table-eyes-slot-greater-minor', '6f8d85b9fabf76265368c9ee117572c9c7cd286bb040da1ca3bd8d1352aec754', 'eae418a0df87406a40c1ee33ae732be582e2a4ab0ca6a0853f90ded903a6638b'), 'lesser-medium': (23, 'Lesser Medium Eye', 'table-eyes-slot-lesser-medium', '935ad19349f7b6ec3da68f59cdf1112cb1a479d3db8f75566665b82b87104fcf', 'ea11460476f9a8dd6bac533a76ebfbd3f0c6b21c419b9012a5bc0198307ed864'), 'greater-medium': (24, 'Greater Medium Eye', 'table-eyes-slot-greater-medium', 'af9276b771b2bd10c528efa75e350443044fb5de378c6812d072ca989660972d', 'dbe5851a7f6a6ee2b22c0db0d84d4ee08248a0a9ba7623e7f559d1023fa322fd'), 'lesser-major': (25, 'Lesser Major Eye', 'table-eyes-slot-lesser-major', 'a773d2003663e94d03c7e553ce9c1491600d24ca0bb1a7888e7f79dc01ed8998', '78eb990112737c09011d23a89764344ced8d007ff3556f7a8f7d5dd596f96949'), 'greater-major': (26, 'Greater Major Eye Item', 'table-eyes-slot-greater-major', '96222d2fdd47bea1703aab1532545834a95f6c924aa3b91e5a3030b98f07f37a', '162c9e550715d35915719817322c49361bee34949c86e84b6787c3b4eb0a95ef')}
def _digest(v): return hashlib.sha256(json.dumps(v,ensure_ascii=False,separators=(',',':')).encode()).hexdigest()
def validate_capture(raw):
 if hashlib.sha256(raw).hexdigest()!=INVENTORY_SHA256: raise ValueError('inventory fingerprint mismatch')
 inv=json.loads(raw); page=next((p for p in inv['pages'] if p['url']==SOURCE),None)
 if page is None or page['sha256']!=RESPONSE_SHA256: raise ValueError('source provenance mismatch')
 manifest=json.loads((ROOT/'references/magic-item-wondrous-eyes-bindings.json').read_text(encoding='utf-8')); result={}
 for tier,(idx,caption,anchor,rowhash,linkhash) in BINDINGS.items():
  b=next((x for x in manifest['bindings'] if x['tier']==tier),None)
  if not b or (b['inventory_table_index'],b['caption'],b['anchor_name'],b['row_text_sha256'],b['cell_links_sha256'])!=(idx,caption,anchor,rowhash,linkhash): raise ValueError(f'eyes binding mismatch for {tier}: {b!r}')
  t=page['tables'][idx]; matrix=[[c['text'] for c in r['cells']] for r in t['rows']]
  links=[[[[l['text'],l['href']] for l in c['links']] for c in r['cells']] for r in t['rows']]
  if t['heading']!='Table: Eyes Slot Wondrous Items' or _digest(matrix)!=rowhash or _digest(links)!=linkhash: raise ValueError('eyes fingerprint mismatch')
  if matrix[0]!=['d%','Item','Price']: raise ValueError('eyes header mismatch')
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
 if tier not in BINDINGS or type(roll)is not int or not 1<=roll<=100: raise ValueError('select supported eyes tier and integer d100 result')
 idx,caption,anchor,rowhash,linkhash=BINDINGS[tier]; rows=_capture()[tier][roll]
 meta={'selection':'caller_selected','tier':tier,'roll':roll,'table_index':idx,'caption':caption,'anchor':anchor,'source_url':SOURCE,'source_response_sha256':RESPONSE_SHA256,'inventory_sha256':INVENTORY_SHA256,'cell_matrix_sha256':rowhash,'cell_links_sha256':linkhash}
 if len(rows)!=1: return {**meta,'status':'pending_source_gap','row':None}
 return {**meta,'status':'captured_row','row':copy.deepcopy(rows[0])}
