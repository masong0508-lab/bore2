"""Audit the actual native Spr layout and occupied cells in an emulator RAM dump."""
import hashlib,json,sys
from pathlib import Path
from elftools.elf.elffile import ELFFile
elf_path,ram_path,out_path=map(Path,sys.argv[1:])
ram=ram_path.read_bytes()
assert len(ram)==2*1024*1024,'Expected stock 2 MiB native RAM'
with elf_path.open('rb') as f:
 elf=ELFFile(f)
 assert elf.little_endian and elf.elfclass==32,'Expected little-endian 32-bit PS1 ELF'
 dwarf=elf.get_dwarf_info()
 cus=[cu for cu in dwarf.iter_CUs() if Path(cu.get_top_DIE().attributes['DW_AT_name'].value.decode()).name=='crowd.c']
 assert len(cus)==1,len(cus)
 top=cus[0].get_top_DIE()
 def name(d):
  a=d.attributes.get('DW_AT_name');return a.value.decode() if a else None
 variables={name(d):d for d in top.iter_children() if d.tag=='DW_TAG_variable'}
 def underlying(d):
  while d.tag in ['DW_TAG_typedef','DW_TAG_const_type','DW_TAG_volatile_type']:
   d=d.get_DIE_from_attribute('DW_AT_type')
  return d
 def vtype(k):return underlying(variables[k].get_DIE_from_attribute('DW_AT_type'))
 def address(k):
  loc=variables[k].attributes['DW_AT_location'].value
  assert len(loc)==5 and loc[0]==3,(k,loc)
  a=int.from_bytes(bytes(loc[1:]),'little')&0x1fffffff
  assert 0<=a<len(ram),(k,a)
  return a
 def size(d):return underlying(d).attributes['DW_AT_byte_size'].value
 def scalar(d,offset):
  d=underlying(d);n=size(d);sign=d.attributes['DW_AT_encoding'].value in (5,6)
  return int.from_bytes(ram[offset:offset+n],'little',signed=sign)
 def shape(k):
  arr=vtype(k);assert arr.tag=='DW_TAG_array_type'
  subs=[d for d in arr.iter_children() if d.tag=='DW_TAG_subrange_type'];assert len(subs)==1
  sub=subs[0];low=sub.attributes.get('DW_AT_lower_bound');low=low.value if low else 0
  n=sub.attributes['DW_AT_upper_bound'].value-low+1
  item=underlying(arr.get_DIE_from_attribute('DW_AT_type'))
  return n,item
 def fields(d):
  return {name(m):(m.attributes['DW_AT_data_member_location'].value,underlying(m.get_DIE_from_attribute('DW_AT_type'))) for m in d.iter_children() if m.tag=='DW_TAG_member'}
 def row(fs,offset):return {k:scalar(t,offset+off) for k,(off,t) in fs.items()}
 count,stype=shape('spr');width=size(stype);fs=fields(stype)
 assert count==136,(count,width)
 expected={'cx':16,'cy':18,'cw':20,'ch':21,'tw':22,'th':23,'shelf':24,'ok':25,'meas':28,'z':32,'ang':36,'frame':38,'drawn':40,'focal':42}
 assert width==44 and all(fs[k][0]==v for k,v in expected.items()),(width,{k:v[0] for k,v in fs.items()})
 cells=[dict(id=i,**row(fs,address('spr')+i*width)) for i in range(count)]
 nsh=scalar(vtype('nsh'),address('nsh'));fr=scalar(vtype('fr'),address('fr'))
 cap,shtype=shape('sh');shsize=size(shtype);shfs=fields(shtype)
 assert 0<=nsh<=cap==40
 shelves=[dict(id=i,**row(shfs,address('sh')+i*shsize)) for i in range(nsh)]
 occupied=[c for c in cells if c['shelf']>=0]
 problems=[]
 for s in shelves:
  if not (256<=s['y']<512 and s['h']>0 and s['y']+s['h']<=512):problems.append({'shelf_bounds':s})
 for a,b in zip(shelves,shelves[1:]):
  if a['y']+a['h']>b['y']:problems.append({'overlapping_shelves':[a['id'],b['id']]})
 for c in occupied:
  if not (c['shelf']<nsh and c['cw']>0 and c['ch']>0 and 0<=c['cx'] and c['cx']+c['cw']<=640 and 256<=c['cy'] and c['cy']+c['ch']<=512):
   problems.append({'cell_bounds':c});continue
  s=shelves[c['shelf']]
  if c['cy']!=s['y'] or c['ch']!=s['h']:problems.append({'cell_shelf_mismatch':c})
  if c['ok'] and not (0<c['tw']<=c['cw'] and 0<c['th']<=c['ch']):problems.append({'ready_texel_bounds':c})
 for i,a in enumerate(occupied):
  for b in occupied[i+1:]:
   if a['cx']<b['cx']+b['cw'] and b['cx']<a['cx']+a['cw'] and a['cy']<b['cy']+b['ch'] and b['cy']<a['cy']+a['ch']:
    problems.append({'overlap':[a['id'],b['id']]})
 ready=[c for c in occupied if c['ok']]
 j={'result':'PASS' if not problems else 'FAIL','elf_sha256':hashlib.sha256(elf_path.read_bytes()).hexdigest(),'ram_sha256':hashlib.sha256(ram).hexdigest(),'layout_source':'Actual crowd.c DWARF types and native static-variable addresses','slots_inspected':count,'spr_bytes':width,'spr_address':hex(address('spr')),'member_offsets':{k:v[0] for k,v in fs.items()},'frame_stamp':fr,'shelves':shelves,'allocated_count':len(occupied),'ready_count':len(ready),'household_allocated_ids':[c['id'] for c in occupied if c['id']>=128],'household_ready_ids':[c['id'] for c in ready if c['id']>=128],'pinned_this_frame_ids':[c['id'] for c in occupied if c['drawn']==fr],'occupied_cells':occupied,'problems':problems,'limits':'All 136 owner slots are inspected, but only the listed allocated cells are exercised by this native snapshot. This is a stopped emulator RAM state, not a claim of continuous cache-pressure coverage.'}
 out_path.write_text(json.dumps(j,indent=2)+'\n')
 print(json.dumps({k:j[k] for k in ['result','slots_inspected','allocated_count','ready_count','household_allocated_ids','household_ready_ids','frame_stamp','problems']}))
 if problems:raise SystemExit(1)
