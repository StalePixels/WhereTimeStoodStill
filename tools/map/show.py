"""show.py BANK FROM TO: the listing, packed: one line for each run up to a label or a jump"""
import os,re,sys
b=sys.argv[1]; lo,hi=int(sys.argv[2],16),int(sys.argv[3],16)
cur=None;line='';out=[]
def flush():
    global line
    if line: out.append(line)
    line=''
for l in open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','build','map','code.lst')):
    if l.startswith('----'): cur=l.split()[2]; flush(); gap=l; 
    m=re.match(r'  ([0-9a-f]{4}) (.*)',l)
    if m:
        a=int(m[1],16)
        if cur==b and lo<=a<=hi:
            if not line: line=m[1]+' '
            line+=m[2].replace('$','').replace('ld ','').replace(',','=',1) +'; ' if m[2].startswith('ld ') else m[2].replace('$','')+'; '
            if m[2].split()[0] in('ret','jp','jr','djnz') or len(line)>150: flush()
    elif l.strip() and cur==b:
        m=re.match(r'(SUB|L)_([0-9a-f]{4})',l)
        if m and lo<=int(m[2],16)<=hi: flush(); out.append(('\n' if m[1]=='SUB' else '')+l.strip()+('' if m[1]=='SUB' else ''))
flush(); print('\n'.join(out))
