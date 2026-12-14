import json,struct,os,sys,re
# lines.json comes from: render x 125 --dumplines > lines.json
d=json.load(open(sys.argv[2] if len(sys.argv) > 2 else 'lines.json'))
out=sys.argv[1]; tpq=960; bpm=125
def vlq(n):
    b=[n&0x7f]; n>>=7
    while n: b.append((n&0x7f)|0x80); n>>=7
    return bytes(reversed(b))
for li,l in enumerate(d):
    ev=[]
    for step,ln,semi,vel,slide in l['notes']:
        p=33+semi
        while p<26: p+=12
        on=step*tpq//4; L=ln*tpq//4
        off=on+(L+int(tpq*0.02) if slide else L-int(min(0.035*tpq,L*0.18)))
        v=max(1,min(127,round(vel*127)))
        ev.append((on,1,bytes([0x90,p,v]))); ev.append((off,0,bytes([0x80,p,0])))
    ev.sort(key=lambda e:(e[0],e[1]))
    trk=b'\x00\xff\x51\x03'+struct.pack('>I',int(60e6/bpm))[1:]+b'\x00\xff\x58\x04\x04\x02\x18\x08'
    name=l['name'].encode(); trk+=b'\x00\xff\x03'+vlq(len(name))+name
    t=0
    for when,_,m in ev: trk+=vlq(when-t)+m; t=when
    trk+=b'\x00\xff\x2f\x00'
    data=b'MThd'+struct.pack('>IHHH',6,0,1,tpq)+b'MTrk'+struct.pack('>I',len(trk))+trk
    cat=l['cat'].replace(' ','_'); fn=re.sub(r'[^A-Za-z0-9_-]','_',l['name'])
    os.makedirs(f"{out}/{cat}",exist_ok=True)
    open(f"{out}/{cat}/{li+1:02d}_{fn}_A-Moll.mid",'wb').write(data)
print('ok')
