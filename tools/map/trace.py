"""Follows the code of the original with the bank at 0xC000 known. Writes build/map/code.lst"""
import os,re,shutil,subprocess,sys
sys.setrecursionlimit(20000)
D=os.environ.get('Z88DK_DIS') or shutil.which('z88dk-dis') or sys.exit('Z88DK_DIS: the path of z88dk-dis')
B=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','build','map','')
SET={0x8c75:5,0x8c7a:6,0x8c7f:0,0x8c83:7,0x8c88:4,0x8c8d:1,0x8c92:3}
# where the code starts: the game, the interrupt, and what the tables of jumps lead to
STARTS='''8521@0 bebe@0 794b@0 7117@0 7120@0 7143@0 7151@0 7155@0 937f@1 9283@1 9298@1 92a6@1 92b6@1 931a@1 934c@1
9350@1 93e3@1 9413@1 93f3@1 93eb@1 93a6@1 92e5@1 9775@3 978f@3 9747@3 975c@3 980f@3 982e@3 97a4@3 97c0@3
97fb@3 98fa@3 9771@3 978b@3 98f5@3 97dd@3 97ec@3 9805@3 ca48@3 cacb@3 cad7@3 caa7@3 ca9d@3 caa2@3 cab3@3
ca93@3 ca98@3 cc49@3 cc4e@3 cc22@3 cc1f@3 cd33@3 cdbb@3 cdee@3 cd77@3 cd4b@3 cd83@3 ce13@3 f51d@3 cd71@3
cd69@3 fcf0@3 fde3@3 fda5@3 fe5b@3 fec8@3 ff96@3 fcbd@3 fcc1@3 fcc5@3 df60@3 df8b@3 f0d3@3 e082@3 e4c2@3
e576@3 e535@3 e07a@3 df5a@3 df88@3 f8a5@3 fa3a@3 fa3e@3 fa42@3 fa46@3 f98d@3 f8ab@3 f8af@3 fa62@3 fa1e@3
fa73@3 faa1@3 f97e@3 f888@3 f865@3 9085@3 9093@3 f2f5@3 f26e@3 e8d7@3 fac0@3'''.split()
cache={}
def dis(a,b):
    b=b if a>=0xc000 and b in(0,1,3,4,6,7) else 0
    k=(b,a)
    if k not in cache:
        t=subprocess.run([D,'-mz80','-o','0','-s',hex(a),'-e',hex(min(a+0x300,0xffff)),B+f'mem{b}.bin'],capture_output=True,text=True).stdout
        for l in t.splitlines():
            m=re.match(r'\s*(.*?)\s*;\[([0-9a-f]{4})\] ((?:[0-9a-f]{2} ?)+)',l)
            if m: cache.setdefault((b,int(m[2],16)),(re.sub(r'\s+',' ',m[1]),len(m[3].split())))
    return cache.get(k)
code={};calls={};jumps={};memo={};odd=set();ind=set()
def run(entry,bank,stack=()):
    if (entry,bank) in memo: return memo[(entry,bank)]
    memo[(entry,bank)]=None          # in progress
    seen=set();exits=set();todo=[(entry,bank)]
    while todo:
        a,b=todo.pop()
        while (a,b) not in seen:
            seen.add((a,b))
            if a<0x5b00: odd.add((a,b,entry)); break
            r=dis(a,b)
            if not r: break
            t,n=r; kb=b if a>=0xc000 else None; code[(kb,a)]=(t,n)
            op=t.split()[0]; m=re.search(r'\$([0-9a-f]{4})$',t) if op in('call','jp','jr','djnz') else None
            cond=',' in t
            if t.startswith('jp (') : ind.add((a,b)); break
            if op=='call':
                d=int(m[1],16)
                if d in SET: b=SET[d]
                elif d==0x8ca5: b=57
                else:
                    calls.setdefault((b if d>=0xc000 else None,d),set()).add(a)
                    x=run(d,b)
                    if x is not None and not cond: b=x
            elif op in('jp','jr','djnz') and m:
                d=int(m[1],16)
                if d in SET: exits.add(SET[d]); 
                elif d==0x8ca5: exits.add(57)
                else:
                    jumps.setdefault((b if d>=0xc000 else None,d),set()).add(a); todo.append((d,b))
                if op!='djnz' and not cond: break
            elif op in('ret','reti','retn'):
                exits.add(b)
                if len(t.split())==1: break
            a+=n
    r=exits.pop() if len(exits)==1 else (bank if bank in exits else (sorted(exits,key=str)[0] if exits else bank))
    memo[(entry,bank)]=r
    return r
for e in (sys.argv[1:] or STARTS):
    a,b=e.split('@'); run(int(a,16),int(b)); calls.setdefault((int(b) if int(a,16)>=0xc000 else None,int(a,16)),set())
order=sorted(code,key=lambda k:(-1 if k[0] is None else k[0],k[1]))
with open(B+'code.lst','w') as f:
    last=None
    for k in order:
        b,a=k; t,n=code[k]
        if last!=(b,a): f.write(f'---- bank {b} {a:04x}, gap from {last[1] if last else 0:04x}\n')
        if k in calls: f.write(f'\nSUB_{a:04x}_{b}: ; from '+' '.join(f'{c:04x}' for c in sorted(calls[k])[:16])+'\n')
        elif k in jumps: f.write(f'L_{a:04x}:\n')
        f.write(f'  {a:04x} {t}\n'); last=(b,a+n)
import json
json.dump({f'{b}:{a}':n for (b,a),(t,n) in code.items()},open(B+'sizes.json','w'))
for b in (None,0,1,3,4,6,7):
    s=[k for k in code if k[0]==b]; print('bank',b,'bytes',sum(code[k][1] for k in s),'range',hex(min(s,key=lambda k:k[1])[1]) if s else '',hex(max(s,key=lambda k:k[1])[1]) if s else '','subs',len([k for k in calls if k[0]==b]))
print('low jumps',[(hex(a),b,hex(e)) for a,b,e in odd][:20]); print('indirect',sorted((hex(a),b) for a,b in ind))
