# A ball with two openings; inside, a random mess of tubes that meet and part. python3 maze.py seed genus nodes out.stl
import sys,numpy as np
from scipy.ndimage import distance_transform_edt
from skimage.measure import marching_cubes
seed,G,V,out=int(sys.argv[1]),int(sys.argv[2]),int(sys.argv[3]),sys.argv[4]
rg=np.random.default_rng(seed); R,r,WALL=50.,3.1,3.2; RI=R-r-5
def attempt():
    P=[]; gap=19.
    for _ in range(20000):
        p=rg.uniform(-RI,RI,3)
        if np.linalg.norm(p)<RI and all(np.linalg.norm(p-q)>gap for q in P): P.append(p)
        if len(P)==V: break
    if len(P)<V: return None
    P=np.array(P); T=np.linspace(0,1,41)[:,None]; E=[]; deg=np.zeros(V,int)
    def curve(a,b,bend):
        m=(a+b)/2+rg.normal(size=3)*bend*np.linalg.norm(b-a)
        return (1-T)**2*a+2*T*(1-T)*m+T**2*b
    def fits(c,i,j,mouth=False):
        if not mouth and np.linalg.norm(c,axis=1).max()>RI+1: return False
        for k in range(V):
            if k not in(i,j) and np.linalg.norm(c-P[k],axis=1).min()<2*r+WALL+1: return False
        for (a,b,d) in E:
            D=np.linalg.norm(c[:,None]-d[None],axis=2); sh={i,j}&{a,b}-{-1}
            for s in sh:   # tubes may only touch near the node they share, and leave it at a wide angle
                x=np.linalg.norm(c-P[s],axis=1); y=np.linalg.norm(d-P[s],axis=1)
                ok=(x<11)&(y[:,None]<11).T if False else (x[:,None]<11)&(y[None]<11); D=np.where(ok,99,D)
                u=c[np.argmin(abs(x-9))]-P[s]; v=d[np.argmin(abs(y-9))]-P[s]
                if u@v/np.linalg.norm(u)/np.linalg.norm(v)>.45: return False
            if D.min()<2*r+WALL: return False
        return True
    # two mouths, far apart
    order=np.argsort(-np.linalg.norm(P,axis=1)); a=order[0]; b=min(order[1:8],key=lambda k:P[k]@P[a])
    for k in(a,b): 
        d=P[k]/np.linalg.norm(P[k]); E.append((k,-1,P[k]+T*(d*(R+8)-P[k]))); deg[k]+=1
    root=list(range(V))
    def find(x):
        while root[x]!=x: x=root[x]
        return x
    pairs=[(i,j) for i in range(V) for j in range(i) if np.linalg.norm(P[i]-P[j])<46]; inner=0
    for phase in(0,1):   # first join everything up, then add loops at random
        for bend in(.22,.16,.1,.2,.05,.12,0):
            for q in rg.permutation(len(pairs)):
                i,j=pairs[q]
                if phase==0 and find(i)==find(j): continue
                if inner==V-2+G and phase: break
                if any({i,j}=={x,y} for x,y,_ in E) or max(deg[i],deg[j])>=5: continue
                c=curve(P[i],P[j],bend)
                if fits(c,i,j): E.append((i,j,c)); deg[i]+=1; deg[j]+=1; inner+=1; root[find(i)]=find(j)
    return (P,E,deg) if inner==V-2+G and len({find(i) for i in range(V)})==1 and deg.min()>=2 else None
import time;t0=time.time()
for n in range(4000):
    g=attempt()
    if g: break
    if time.time()-t0>200: sys.exit('no luck')
else: sys.exit('no luck')
P,E,deg=g; H=float(sys.argv[5]) if len(sys.argv)>5 else .5; n=int(2*(R+3)/H)+1; ax=np.linspace(-R-3,R+3,n); h=ax[1]-ax[0]
s=np.ones((n,n,n),bool); d=np.full((n,n,n),1e9,np.float32)
X=np.stack(np.meshgrid(ax,ax,ax,indexing='ij'),-1).astype(np.float32)
acc=np.zeros((n,n,n),np.float32); k=.55
for a,b,c in E:
    L=np.r_[0,np.cumsum(np.linalg.norm(np.diff(c,axis=0),axis=1))]; t=np.linspace(0,L[-1],int(L[-1]/2.)+2); q=np.stack([np.interp(t,L,c[:,i]) for i in range(3)],1).astype(np.float32)
    lo=np.clip(((q.min(0)-9+R+3)/h).astype(int),0,n); hi=np.clip(((q.max(0)+9+R+3)/h).astype(int)+2,0,n); sl=tuple(slice(l,u) for l,u in zip(lo,hi)); x=X[sl]; m=np.full(x.shape[:3],1e9,np.float32)
    for u,v in zip(q[:-1],q[1:]):
        e=v-u; w=np.clip(((x-u)@e)/(e@e),0,1); m=np.minimum(m,np.linalg.norm(x-u-w[...,None]*e,axis=-1))
    acc[sl]+=np.exp(-m/k)
tube=np.where(acc>0,-k*np.log(np.maximum(acc,1e-30)),30)-r
f=np.maximum(np.linalg.norm(X,axis=-1)-R,-tube)
# round the two mouths a little
a,b=np.linalg.norm(X,axis=-1)-R,-tube; q=1.2; w=np.maximum(q-abs(a-b),0)/q; f=np.maximum(a,b)+w*w*q/4
v,t,_,_=marching_cubes(f,0,spacing=(h,)*3); v-=R+3
A,B,C=v[t[:,0]],v[t[:,1]],v[t[:,2]]; N=np.cross(B-A,C-A)
if (A*np.cross(B,C)).sum()<0: t=t[:,::-1]; A,C=C,A; N=-N
rec=np.zeros(len(t),dtype=[('f','<f4',(12,)),('a','<u2')]); N/=np.linalg.norm(N,axis=1)[:,None]+1e-20
rec['f']=np.concatenate([N,A,B,C],1); open(out,'wb').write(b'maze'.ljust(80)+np.uint32(len(t)).tobytes()+rec.tobytes())
ed=len(t)*3//2; print(f'seed {seed} try {n and 0 or 0} nodes {V} tubes {len(E)} degrees {np.bincount(deg)} triangles {len(t)} genus {(2-(len(v)-ed+len(t)))/2}')
np.savez(out[:-4]+'.npz',P=P,**{f'e{i}':e[2] for i,e in enumerate(E)})
