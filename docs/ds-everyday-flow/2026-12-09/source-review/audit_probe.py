#!/usr/bin/env python3
"""Review-only mutations in private symlink trees; original evidence is read-only."""
import hashlib,json,os,subprocess,tempfile
from pathlib import Path
ROOT=Path('/workspace/scratch/afa59f52f896/bore2')
BASE=ROOT/'.bore2-generated/ds-next-flow'
AUDIT=BASE/'audit_ds_evidence.py'
BUILD=BASE/'local-native/42c34df1f92e/normal'
E=BUILD/'services'
REPORT=Path(os.environ.get('BORE_REVIEW_AUDIT_REPORT',str(BASE/'review/archive-audit-probe.json')))
start=hashlib.sha256(AUDIT.read_bytes()).hexdigest()
results=[]
for case in ('wrong_symbol_size','duplicated_refusal_case','string_refusal_pass','string_refusal_rejected','wrong_result_rom'):
 with tempfile.TemporaryDirectory(prefix='bore2-audit-review-') as temp:
  private=Path(temp)
  for file in E.iterdir():
   if file.is_file(): (private/file.name).symlink_to(file.resolve())
  if case=='wrong_symbol_size':
   path=private/'manifest.json';obj=json.loads(path.read_text());obj['symbols']['funds']['size']=1
  elif case=='duplicated_refusal_case':
   path=private/'verifier-refusal.json';obj=json.loads(path.read_text());obj['tests'][0]=dict(obj['tests'][1])
  elif case=='string_refusal_pass':
   path=private/'verifier-refusal.json';obj=json.loads(path.read_text());obj['passed']='false'
  elif case=='string_refusal_rejected':
   path=private/'verifier-refusal.json';obj=json.loads(path.read_text());obj['tests'][0]['rejected']='false'
  else:
   path=private/'results.json';obj=json.loads(path.read_text());obj['rom_sha256']='0'*64
  path.unlink();path.write_text(json.dumps(obj))
  cmd=['python3',str(AUDIT),'services',str(private),'--rom',str(BUILD/'bore.nds'),'--elf',str(BUILD/'bore.elf'),'--bank',str(ROOT/'.bore2-generated/handheld/dsmusic.bin'),'--repo',str(ROOT),'--commit','42c34df1f92e36e508f61f64900d2e80b0523927','--tracks','126']
  env=dict(os.environ,PYTHONDONTWRITEBYTECODE='1')
  run=subprocess.run(cmd,cwd=ROOT,env=env,text=True,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
  try: report=json.loads(run.stdout)
  except ValueError: report={'stdout':run.stdout,'stderr':run.stderr}
  results.append({'mutation':case,'exit_code':run.returncode,'audit_result':report})
  print(case,'exit',run.returncode,'passed',report.get('passed'),flush=True)
assert hashlib.sha256(AUDIT.read_bytes()).hexdigest()==start,'Audit changed during probe'
REPORT.write_text(json.dumps({'auditor_sha256':start,'source_commit':'42c34df1f92e36e508f61f64900d2e80b0523927','scope':'Private mutations; original evidence and tracked source were not edited','tests':results},indent=2)+'\n')
print(REPORT)
