"""Read-only lookup of caller-selected, captured feet-slot tables."""
import copy, hashlib, json, re
from functools import lru_cache
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
SOURCE='https://www.d20pfsrd.com/magic-items/wondrous-items/'
INVENTORY_SHA256='001eb067cb9da1ae982e56be1f43c19a10b2084800de6686856aa490c0b2bc66'
RESPONSE_SHA256='1f007e0afe93f9f42321936ef9c576beec819ea349988d379380e33473f169c5'
BINDINGS={'lesser-minor': (27, 'Lesser Minor Feet', 'table-feet-slot-lesser-minor', '9bf6ba622d0b04405a382774f03803610bb3eb4cca4f4457675f093cb30e6e33', '4cec175336e88ebd656224a20ce1e2d1a3b7387ecba07124bacbd5bc185e7405'), 'greater-minor': (28, 'Greater Minor Feet', 'table-feet-slot-greater-minor', 'eabe5fbb533a9376ba6377cbd6a40bab4e2c9ed2be9007a2a1d83af3c93ac1bf', 'a265ba940298b3225ba880d90437e82b23768fdc0be18ab6a1271c95ae065309'), 'lesser-medium': (29, 'Lesser Medium Feet', 'table-feet-slot-lesser-medium', '43730b4767019f8f0faab77225178ba00e6beb3c4ae3b5215e7aecbdffcf2905', '84a4f5fac4ccf82955c973723dc0c16e890be01a540e510b08c093af58d23909'), 'greater-medium': (30, 'Greater Medium Feet', 'table-feet-slot-greater-medium', 'cd64ddbf2b503298189f97d478c0a725c50791a6753d95d15cb3985e07fc4e56', '826c6a08c95654cd1dd8eb955b9b9460322c05f853dba089dcce106b775a6d3b'), 'lesser-major': (31, 'Lesser Major Feet', 'table-feet-slot-lesser-major', 'ce8665a06cba9524cf545073ee1e426fc2e738ab6a6636532f14b82ead570562', '339cd41ddb0f9d79fa69b39c6a68043ca92cad3ea0cedcec58bd487244d5ce18'), 'greater-major': (32, 'Greater Major Feet', 'table-feet-slot-greater-major', '60a38893f97c4421b98c14969634c1ea377bbebbc995f89c06491301de9094b0', 'c4e560ba73b79927b87ca696d3d8a9a36d4d85dfc293e8b6f01b45bfa6cbcbe6')}
def _digest(v): return hashlib.sha256(json.dumps(v,ensure_ascii=False,separators=(',',':')).encode()).hexdigest()
def validate_capture(raw):
 if hashlib.sha256(raw).hexdigest()!=INVENTORY_SHA256: raise ValueError('inventory fingerprint mismatch')
 inv=json.loads(raw); page=next((p for p in inv['pages'] if p['url']==SOURCE),None)
 if page is None or page['sha256']!=RESPONSE_SHA256: raise ValueError('source provenance mismatch')
 manifest=json.loads((ROOT/'references/magic-item-wondrous-feet-bindings.json').read_text(encoding='utf-8')); result={}
 for tier,(idx,caption,anchor,rowhash,linkhash) in BINDINGS.items():
  b=next((x for x in manifest['bindings'] if x['tier']==tier),None)
  if not b or (b['inventory_table_index'],b['caption'],b['anchor_name'],b['row_text_sha256'],b['cell_links_sha256'])!=(idx,caption,anchor,rowhash,linkhash): raise ValueError(f'feet binding mismatch for {tier}: {b!r}')
  t=page['tables'][idx]; matrix=[[c['text'] for c in r['cells']] for r in t['rows']]
  links=[[[[l['text'],l['href']] for l in c['links']] for c in r['cells']] for r in t['rows']]
  if t['heading']!='Table: Feet Slot Wondrous Items' or _digest(matrix)!=rowhash or _digest(links)!=linkhash: raise ValueError('feet fingerprint mismatch')
  if matrix[0]!=['d%','Item','Price']: raise ValueError('feet header mismatch')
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
 if tier not in BINDINGS or type(roll)is not int or not 1<=roll<=100: raise ValueError('select supported feet tier and integer d100 result')
 idx,caption,anchor,rowhash,linkhash=BINDINGS[tier]; rows=_capture()[tier][roll]
 meta={'selection':'caller_selected','tier':tier,'roll':roll,'table_index':idx,'caption':caption,'anchor':anchor,'source_url':SOURCE,'source_response_sha256':RESPONSE_SHA256,'inventory_sha256':INVENTORY_SHA256,'cell_matrix_sha256':rowhash,'cell_links_sha256':linkhash}
 if len(rows)!=1: return {**meta,'status':'pending_source_gap','row':None}
 return {**meta,'status':'captured_row','row':copy.deepcopy(rows[0])}
