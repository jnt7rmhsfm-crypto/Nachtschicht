"""How different the layers of a draft sound: compare_layers.py <folder with bass_samples.wav and bass_synth.wav>"""
import subprocess, sys
import numpy as np
SR=48000
def load(p,sec=None):
    x=np.frombuffer(subprocess.run(['ffmpeg','-loglevel','error','-i',p,'-f','f32le','-ac','1','-ar',str(SR),'-'],capture_output=True).stdout,np.float32).astype(float)
    return x

import song_draft as q
st=15/128*SR; D=sys.argv[1]
E3=45*2**(np.arange(0,19)/3)
def feat(x,k):
    S=[];env=[]
    for s,l,p,v,kk in q.SCORE:
        if kk!=k: continue
        a=x[int(s*st):int((s+l)*st)]/v**1.15; F=np.abs(np.fft.rfft(a*np.hanning(len(a)),1<<16))**2; f=np.fft.rfftfreq(1<<16,1/SR)/2**(p/12)
        S.append([F[(f>=u)&(f<w)].sum() for u,w in zip(E3,E3[1:])]); n=int(.02*SR); env.append([np.sqrt(np.mean(a[int(t*SR):int(t*SR)+n]**2)) if int(t*SR)+n<len(a) else np.nan for t in (.005,.03,.06,.1,.16,.24)])
    S=np.mean(S,0); T=10*np.log10(S/S.sum()+1e-5); e=20*np.log10(np.nanmean(env,0)+1e-9); return T,e-np.nanmax(e)
for n in('samples','synth'):
    x=load(f'{D}/bass_{n}.wav'); R={k:feat(x,k) for k in q.LAYERS}; print('\n'+{'samples':'A Originale','synth':'B Synth'}[n])
    for k,(T,e) in R.items():
        g=lambda a,b:10*np.log10(sum(10**(t/10) for t,u in zip(T,E3) if a<=u<b)+1e-6); print(f'  {k:6} <115Hz {g(0,110):5.1f}  115-230 {g(110,220):5.1f}  230-460 {g(220,440):5.1f}  460-1800 {g(440,1750):5.1f} dB | Verlauf',' '.join('--' if np.isnan(v) else f'{v:.0f}' for v in e))
    ks=list(R); A=np.maximum(np.array([R[k][0] for k in ks]),-35); M=np.array([[np.mean(np.abs(a-b)) for b in A] for a in A]); print('  Abstand dB'); [print('   ',f'{k:6}',' '.join(f'{v:4.1f}' for v in r)) for k,r in zip(ks,M)]; print('  Mittel',round(M[np.triu_indices(len(ks),1)].mean(),1),'kleinster',round(M[np.triu_indices(len(ks),1)].min(),1))
