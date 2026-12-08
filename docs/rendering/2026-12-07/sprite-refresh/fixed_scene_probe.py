"""Run frozen-world endpoints without modifying production code."""
import concurrent.futures, hashlib, json, os, struct, subprocess, sys
from pathlib import Path
root=Path(sys.argv[1]).resolve()
source=Path(sys.argv[2]).resolve()
build=root/'build'
sdk=Path(os.environ['PS1_SDK'])
runner=Path(os.environ['PS1_REGTEST'])
nm=subprocess.check_output([str(sdk/'bin/mipsel-none-elf-nm'),'--defined-only','--print-size',str(build/'bore2.elf')],text=True)
(root/'symbols.txt').write_text(nm)
subprocess.run([sys.executable,str(source/'test/ps1_stack_headroom.py'),str(root/'symbols.txt')],check=True)
syms={}
for line in nm.splitlines():
 p=line.split()
 if len(p)==4 and p[2] in 'bBdDrR':
  syms.setdefault(p[3],[]).append((int(p[0],16)&0x1fffffff,int(p[1],16)))
def endpoint(n):
 out=root/str(n);out.mkdir(exist_ok=True)
 (out/'shots').mkdir(exist_ok=True)
 (out/'route.txt').write_text(f'{n-200} shot\n{n-100} shot\n')
 env=dict(os.environ);env.pop('DS8MB',None)
 env.update(DSCROP='None',DSRAW='1',DSSCRIPT=str(out/'route.txt'),DSRAM=str(out/'ram.bin'))
 env.pop('DSPROF',None);env.pop('DSPROFFROM',None)
 args=[str(runner),'-log','info','-frames',str(n),'-dumpdir',str(out/'shots'),'-dumpinterval','100000',str(build/'bore2.cue')]
 with (out/'emulate.log').open('w') as log:
  subprocess.run(args,cwd=build,env=env,stdout=log,stderr=subprocess.STDOUT,timeout=780,check=True)
 ram=(out/'ram.bin').read_bytes()
 assert len(ram)==2097152,len(ram)
 def raw(name):
  entries=syms[name];assert len(entries)==1,(name,entries)
  a,s=entries[0];assert a+s<=len(ram),(name,a,s)
  return ram[a:a+s]
 def read(name,n=1):
  b=raw(name);assert len(b)>=n*4,(name,len(b),n)
  vals=struct.unpack_from('<'+str(n)+'i',b)
  return vals[0] if n==1 else list(vals)
 scalars=['state','wsalt','wseed','bm_gen','world_zone','world_wbx','world_wby','world_view_lvl','clock_min','clock_day','nsims','player','cam_fx','cam_fy','cam_fz','cam_yaw','cam_pitch','cam_dist','cam_view','world_detail_r','world_item_r','nc_loose','far_view','far_trees','far_detail','far_lite','gfx_focal']
 j={'endpoint':n,'ram_sha256':hashlib.sha256(ram).hexdigest(),'state':{s:read(s) for s in scalars if s in syms},'raw_state_sha256':{s:hashlib.sha256(raw(s)).hexdigest() for s in ['cam','lifeMap','floorMap','wallMap','roofH','opt'] if s in syms},'raw_state_sizes':{s:len(raw(s)) for s in ['cam','lifeMap','floorMap','wallMap','roofH','opt'] if s in syms}}
 counters={'dbg_life_n':1,'dbg_sum_cpu':1,'dbg_sum_part':6,'dbg_sum_w':8,'dbg_sum_prof':8,'dbg_sum_pn':8,'dbg_sum_far':6,'dbg_sum_shed':1,'dbg_sum_r':1,'gfx_profn_last':8,'far_pn':3,'dbg_gw':3,'gfx_peak_bytes':1,'dbg_pk_ovf':1,'dbg_pk_ovf_n':1,'dbg_sum_lg':4,'dbg_sum_ppl':4}
 j['counters']={k:read(k,count) for k,count in counters.items() if k in syms}
 (out/'endpoint.json').write_text(json.dumps(j,indent=2)+'\n')
 print('Endpoint complete',n,j['counters']['dbg_life_n'],flush=True)
 return j
with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:
 results=list(pool.map(endpoint,[3600,4800]))
a,b=results;n=b['counters']['dbg_life_n']-a['counters']['dbg_life_n']
assert n>0
interval={}
for key in ['dbg_sum_cpu','dbg_sum_part','dbg_sum_w','dbg_sum_prof','dbg_sum_pn','dbg_sum_far','dbg_sum_shed','dbg_sum_r','dbg_sum_ppl']:
 x,y=a['counters'][key],b['counters'][key]
 interval[key]=[(v-u)/n for u,v in zip(x,y)] if isinstance(x,list) else (y-x)/n
j={'endpoints':results,'interval_draws':n,'per_draw':interval,'state_equal':a['state']==b['state'],'raw_state_equal':a['raw_state_sha256']==b['raw_state_sha256'],'pc_profile':{'enabled':False}}
(root/'results.json').write_text(json.dumps(j,indent=2)+'\n')
print(json.dumps({k:v for k,v in j.items() if k!='endpoints'},indent=2))
