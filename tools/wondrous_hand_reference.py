"""Read-only lookup of caller-selected, captured hand-slot tables."""
import copy, hashlib, json, re
from functools import lru_cache
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
SOURCE='https://www.d20pfsrd.com/magic-items/wondrous-items/'
INVENTORY_SHA256='001eb067cb9da1ae982e56be1f43c19a10b2084800de6686856aa490c0b2bc66'
RESPONSE_SHA256='1f007e0afe93f9f42321936ef9c576beec819ea349988d379380e33473f169c5'
BINDINGS={'lesser-minor': (33, 'Lesser Minor Hand', 'table-hand-slot-lesser-minor', 'e3566ad42c92364b3c79561b4ff2dccfc91ad423cbfc4c532bfbd97df37607ec', '8b61231b8a700c2ad82e0f4960d6877ec872b24694d87674e0be18e03c0fb18f'), 'greater-minor': (34, 'Greater Minor Hand', 'table-hand-slot-greater-minor', 'd7d9e672ee2a12016121f85d96fa017f29ecf9847a9af86a64586c66555228a7', '94611a534bdae2e38f6fd05ef9aff30bf72b84d43ce82c0a10e0de1f597b83eb'), 'lesser-medium': (35, 'Lesser Medium Hand', 'table-hand-slot-lesser-medium', 'dce6dbba1e794f93c5812ebb13d4c5fdf350e78e0a109d76a62dd45413177da1', '9e3925ddebbff0859a503fb65f788e9a2e146e1f188a745f91bd52be8126e2cc'), 'greater-medium': (36, 'Greater Medium Hand', 'table-hand-slot-greater-medium', '6c29381bdf4d0e61d26abe367e4eb52f98fe18b3cff055f5597b80435b16ff77', '2e38adc176289afcebc52ecfa5158cad683b168966c56534bcf5af4507e301d7'), 'lesser-major': (37, 'Lesser Major Hand', 'table-hand-slot-lesser-major', 'f8b7a98d2460760510dfe0d2b9e19045f81bc3ca41f7b1e27243d4a4062e6f7f', 'dd52ddb4990804d158b174bf9c4f269805a2e60a8c641dcb3e4d331bfb3165fc'), 'greater-major': (38, 'Greater Major Hand', 'table-hand-slot-greater-major', '860a446d746dc7010182072955d878071f36a760a369439f428e657db48d0f59', '1780899f9fdb7bdde3bfbe2d14f8dd2886590b020a67d66e5d30db3dd32e50ca')}
def _digest(v): return hashlib.sha256(json.dumps(v,ensure_ascii=False,separators=(',',':')).encode()).hexdigest()
def validate_capture(raw):
 if hashlib.sha256(raw).hexdigest()!=INVENTORY_SHA256: raise ValueError('inventory fingerprint mismatch')
 inv=json.loads(raw); page=next((p for p in inv['pages'] if p['url']==SOURCE),None)
 if page is None or page['sha256']!=RESPONSE_SHA256: raise ValueError('source provenance mismatch')
 manifest=json.loads((ROOT/'references/magic-item-wondrous-hand-bindings.json').read_text(encoding='utf-8')); result={}
 for tier,(idx,caption,anchor,rowhash,linkhash) in BINDINGS.items():
  b=next((x for x in manifest['bindings'] if x['tier']==tier),None)
  if not b or (b['inventory_table_index'],b['caption'],b['anchor_name'],b['row_text_sha256'],b['cell_links_sha256'])!=(idx,caption,anchor,rowhash,linkhash): raise ValueError(f'hand binding mismatch for {tier}: {b!r}')
  t=page['tables'][idx]; matrix=[[c['text'] for c in r['cells']] for r in t['rows']]
  links=[[[[l['text'],l['href']] for l in c['links']] for c in r['cells']] for r in t['rows']]
  if t['heading']!='Table: Hand Slot Wondrous Items' or _digest(matrix)!=rowhash or _digest(links)!=linkhash: raise ValueError('hand fingerprint mismatch')
  if matrix[0]!=['d%','Item','Price']: raise ValueError('hand hander mismatch')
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
 if tier not in BINDINGS or type(roll)is not int or not 1<=roll<=100: raise ValueError('select supported hand tier and integer d100 result')
 idx,caption,anchor,rowhash,linkhash=BINDINGS[tier]; rows=_capture()[tier][roll]
 meta={'selection':'caller_selected','tier':tier,'roll':roll,'table_index':idx,'caption':caption,'anchor':anchor,'source_url':SOURCE,'source_response_sha256':RESPONSE_SHA256,'inventory_sha256':INVENTORY_SHA256,'cell_matrix_sha256':rowhash,'cell_links_sha256':linkhash}
 if len(rows)!=1: return {**meta,'status':'pending_source_gap','row':None}
 return {**meta,'status':'captured_row','row':copy.deepcopy(rows[0])}
