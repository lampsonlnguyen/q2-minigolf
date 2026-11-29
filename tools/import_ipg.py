#!/usr/bin/env python3
"""Extract only known resources from a locally owned Mini Golf IPG."""
import argparse, zipfile, pathlib, struct, json, re

def main():
 p=argparse.ArgumentParser(); p.add_argument('ipg'); p.add_argument('output',type=pathlib.Path); a=p.parse_args(); a.output.mkdir(parents=True,exist_ok=True)
 with zipfile.ZipFile(a.ipg) as z:
  names=set(z.namelist()); courses=[]
  for c in range(3):
   base=f'c{c:02d}'; holes=[]
   for s in z.read(base+'.en').decode('ascii').strip('\0').split('\0'):
    m=re.fullmatch(r'(\d+)\) (.+) \((\d+)\)',s)
    if not m: raise ValueError(s)
    holes.append(dict(number=int(m[1]),name=m[2],par=int(m[3])))
   if len(holes)!=18: raise ValueError('expected 18 holes')
   courses.append(holes)
   for n in [base,base+'0',base+'sheets',base+'sheets0',base+'.en',base+'0.en']:
    (a.output/n).write_bytes(z.read(n))
  for n in sorted(names):
   if re.fullmatch(r'(?:[am][0-2]\.m4a|c0[0-2]bank/[0-9]+\.wav|jdmg(?:0(?:\.en)?|\.en|sheets0?)?|Minigolf\.raw\.lcd5)',n):
    dest=a.output/n; dest.parent.mkdir(parents=True,exist_ok=True); dest.write_bytes(z.read(n))
  (a.output/'holes.json').write_text(json.dumps(courses,indent=2))
if __name__=='__main__': main()
