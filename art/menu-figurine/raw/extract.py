"""Cuts the figurine out of the menu pictures, using the empty menu (gfx00-042-empty.png).

Run: blender -b --factory-startup --python extract.py
"""
import bpy, numpy as np, os
S=os.path.dirname(os.path.abspath(__file__))
D=os.path.join(S,'..')
def load(f):
    im=bpy.data.images.load(os.path.join(D,f)); w,h=im.size
    return np.array(im.pixels[:],np.float32).reshape(h,w,4)[::-1,:,:3]
def save(a,name):
    h,w=a.shape[:2]
    im=bpy.data.images.new(name,w,h,alpha=True)
    if a.shape[2]==3: a=np.dstack([a,np.ones((h,w))])
    im.pixels=a[::-1].astype(np.float32).ravel(); im.filepath_raw=os.path.join(S,name); im.file_format='PNG'; im.save()
e=load('gfx00-042-empty.png')*255
def boxf(a,r):
    for ax in (0,1):
        p=np.pad(a,[(r+1,r) if k==ax else (0,0) for k in range(a.ndim)],mode='edge')
        c=np.cumsum(p,ax,dtype=np.float64)
        a=(np.take(c,range(2*r+1,c.shape[ax]),ax)-np.take(c,range(0,c.shape[ax]-2*r-1),ax))/(2*r+1)
    return a
def grow(m,seed):
    while True:
        n=seed.copy()
        n[1:]|=seed[:-1]; n[:-1]|=seed[1:]; n[:,1:]|=seed[:,:-1]; n[:,:-1]|=seed[:,1:]
        n&=m
        if (n==seed).all(): return n
        seed=n
def dil(m,k):
    for _ in range(k):
        n=m.copy()
        n[1:]|=m[:-1]; n[:-1]|=m[1:]; n[:,1:]|=m[:,:-1]; n[:,:-1]|=m[:,1:]
        m=n
    return m
def ero(m,k): return ~dil(~m,k)
out={}
for f in ['gfx00-043.png','gfx00-045.png','gfx00-046.png','gfx00-047.png','gfx00-048.png','gfx18-056.png']:
    a=load(f)*255
    off=np.median((a-e)[150:500,660:720].reshape(-1,3),0)
    a2=a-off
    k=(boxf((a2*e).sum(2),2)/np.maximum(boxf((e*e).sum(2),2),1))
    k=np.clip(k,0.25,1.3)
    r=np.sqrt(boxf(((a2-k[...,None]*e)**2).mean(2),1))
    # chroma change against the background, brightness free
    ca=boxf(a2,1); ce=boxf(e,1)
    ch=np.abs(ca/np.maximum(ca.sum(2,keepdims=True),1)-ce/np.maximum(ce.sum(2,keepdims=True),1)).sum(2)
    score=r/14+ch/0.06
    lum=ca.sum(2)/np.maximum(ce.sum(2),1)
    score[(lum<0.62)&(ch<0.05)]=0
    out[f]=(a,score)
gy,gx=np.mgrid[0:600,0:800]
def box(x1,y1,x2,y2): return (gx>=x1)&(gx<x2)&(gy>=y1)&(gy<y2)
regions={'gfx00-043':(box(30,45,306,555)|box(280,60,340,125)),
 'gfx00-045':box(170,90,645,550),
 'gfx00-046':box(40,40,420,550),
 'gfx00-047':box(35,40,240,550),
 'gfx00-048':box(30,45,392,550)&~box(284,322,530,510),
 'gfx18-056':box(30,45,362,550)}
def polygon(points):
    inside=np.zeros((600,800),bool)
    for (x1,y1),(x2,y2) in zip(points,points[1:]+points[:1]):
        if y1!=y2: inside^=((y1>gy)!=(y2>gy))&(gx<(x2-x1)*(gy-y1)/(y2-y1)+x1)
    return inside
force={'gfx18-056':[[(112,150),(135,130),(160,175),(190,195),(150,205),(125,190)],
                    [(108,380),(165,385),(160,430),(148,470),(140,500),(100,500),(102,455),(105,420)],
                    [(175,385),(218,390),(218,440),(222,470),(232,495),(200,500),(190,460),(180,430)],
                    [(100,300),(130,295),(140,375),(100,375)],
                    [(75,262),(108,290),(112,330),(85,300)]]}
cuts=[]
for f,(a,s) in out.items():
    n=f[:-4]
    m=(boxf(np.minimum(s,6),1)>2.6)&regions[n]
    for p in force.get(n,[]): m|=polygon(p)
    low=boxf(a,1)
    shadow=(((low.mean(2)<105)&(low[...,0]<low[...,1]*1.16))|(low.mean(2)<24))&(gy>412)
    m&=~shadow
    m=ero(dil(m,1),1)
    m=dil(ero(m,2),2)&m
    seed=np.zeros_like(m)
    ys,xs=np.nonzero(m&box(100,0,200,250) if n!='gfx00-045' else m&box(380,0,430,300))
    seed[ys[len(ys)//2],xs[len(ys)//2]]=True
    m=grow(m,seed)
    # fill enclosed holes that look like figure (large see-through gaps stay)
    bg=~m; border=np.zeros_like(m); border[0]=border[-1]=True; border[:,0]=border[:,-1]=True
    holes=bg&~grow(bg,border&bg)
    left=holes.copy()
    while left.any():
        s0=np.zeros_like(m); y,x=np.argwhere(left)[0]; s0[y,x]=True
        h=grow(left,s0); left&=~h
        if h.sum()<120: m|=h
    m&=~shadow
    for p in force.get(n,[]): m|=polygon(p)
    if n=='gfx00-043': m&=~(box(277,60,345,91)|box(322,60,345,120))
    m=grow(m,seed&m) if (seed&m).any() else m
    m=ero(m,1)
    alpha=boxf(m.astype(float),1)
    alpha=np.clip(alpha*1.5-0.25,0,1)
    rgba=np.dstack([a/255,alpha])
    save(rgba,'cut-'+n+'.png')
    mag=np.array([1,0,1.])
    cuts.append(a/255*alpha[...,None]+mag*(1-alpha[...,None]))
    yy,xx=np.nonzero(m); print('BOX',n,xx.min(),yy.min(),xx.max(),yy.max())
save(np.vstack([np.hstack(cuts[:3]),np.hstack(cuts[3:])]),'preview.png')
