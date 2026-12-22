"""Read-only lookup of caller-selected, captured chest-slot tables."""
import copy, hashlib, json, re
from functools import lru_cache
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
SOURCE='https://www.d20pfsrd.com/magic-items/wondrous-items/'
INVENTORY_SHA256='001eb067cb9da1ae982e56be1f43c19a10b2084800de6686856aa490c0b2bc66'
RESPONSE_SHA256='1f007e0afe93f9f42321936ef9c576beec819ea349988d379380e33473f169c5'
BINDINGS={
'lesser-minor':(15,'Lesser Minor Chest','table-chest-slot-lesser-minor','ad3be16a532a1b6d17a1cf15db934ebe7c876d5cba2b6fafe1e6c77bdf7c7603','341751d38c0b58494fb5f9d6908d2760b8bc1d7ee6b01af2f93e504706a4a039'),
'greater-minor':(16,'Greater Minor Chest','table-chest-slot-greater-minor','81873d08f9efd67be345fff8cfd45820ea721276faa750d14f691aa9b7b56144','926964605d260c6910712bacec73cd97ddaccd76836f61fb7203024f4232856d'),
'lesser-medium':(17,'Lesser Medium Chest','table-chest-slot-lesser-medium','a6466592c9b200dbe133eee9d4ee6ef0de7d41bafec8027822525541e2bec991','6de585821058aec9aa69ec283d7b715b93f15c673e2d85ec76f035549c89f89a'),
'greater-medium':(18,'Greater Medium Chest','table-chest-slot-greater-medium','6ebceaf8c69460a280bf76e9dd92c2a660f8c0f61fb76223446b66c64c809a99','dc83dcac8cf744d401b700dde57eed4a6f32e34a77ce98d1fbe3d0ee6986cd69'),
'lesser-major':(19,'Lesser Major Chest','table-chest-slot-lesser-major','810695f392591483c6624c73c1634411f05ad7ab3974df84b87cb6df5bf73568','e5ea1b438b46451a46c89c4e6bb20e1ef0db8514adf6366e2fd1675794dc8712'),
'greater-major':(20,'Greater Major Chest Item','table-chest-slot-greater-major','8ed50d2bb171b3cc2f44f6c44644c2c32a250f829b430e3d6002df20fb3c39db','7d372252645ef454208566a1e7db154b0c96f84c048edf8c52738a2bf745c2cd')}
def _digest(v): return hashlib.sha256(json.dumps(v,ensure_ascii=False,separators=(',',':')).encode()).hexdigest()
def validate_capture(raw):
 if hashlib.sha256(raw).hexdigest()!=INVENTORY_SHA256: raise ValueError('inventory fingerprint mismatch')
 inv=json.loads(raw); page=next((p for p in inv['pages'] if p['url']==SOURCE),None)
 if page is None or page['sha256']!=RESPONSE_SHA256: raise ValueError('source provenance mismatch')
 manifest=json.loads((ROOT/'references/magic-item-wondrous-chest-bindings.json').read_text(encoding='utf-8')); result={}
 for tier,(idx,caption,anchor,rowhash,linkhash) in BINDINGS.items():
  b=next((x for x in manifest['bindings'] if x['tier']==tier),None)
  if not b or (b['inventory_table_index'],b['caption'],b['anchor_name'],b['row_text_sha256'],b['cell_links_sha256'])!=(idx,caption,anchor,rowhash,linkhash): raise ValueError(f'chest binding mismatch for {tier}: {b!r}')
  t=page['tables'][idx]; matrix=[[c['text'] for c in r['cells']] for r in t['rows']]
  links=[[[[l['text'],l['href']] for l in c['links']] for c in r['cells']] for r in t['rows']]
  if t['heading']!='Table: Chest Slot Wondrous Items' or _digest(matrix)!=rowhash or _digest(links)!=linkhash: raise ValueError('chest fingerprint mismatch')
  if matrix[0]!=['d%','Item','Price']: raise ValueError('chest header mismatch')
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
 if tier not in BINDINGS or type(roll)is not int or not 1<=roll<=100: raise ValueError('select supported chest tier and integer d100 result')
 idx,caption,anchor,rowhash,linkhash=BINDINGS[tier]; rows=_capture()[tier][roll]
 meta={'selection':'caller_selected','tier':tier,'roll':roll,'table_index':idx,'caption':caption,'anchor':anchor,'source_url':SOURCE,'source_response_sha256':RESPONSE_SHA256,'inventory_sha256':INVENTORY_SHA256,'cell_matrix_sha256':rowhash,'cell_links_sha256':linkhash}
 if len(rows)!=1: return {**meta,'status':'pending_source_gap','row':None}
 return {**meta,'status':'captured_row','row':copy.deepcopy(rows[0])}
