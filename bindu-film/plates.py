import cv2,numpy as np,os
from concurrent.futures import ProcessPoolExecutor as P
os.makedirs("pl",exist_ok=True)
AX,RE=706,1112
def half(i):
    im=cv2.imread(f"plate/{i:04d}.jpg"); return im[4:716,AX:RE].astype(np.float32)
W0=(RE-AX)*2; S=1920/W0
def mk(i):
    r=half(i); l=half(min(i+9,150))[:,::-1]
    # break the mirror: left plume runs 9 frames later and a touch lower
    M=np.float32([[1.0,0,0],[0,1.06,-0.06*712+14]]); l=cv2.warpAffine(l,M,(l.shape[1],712),borderMode=cv2.BORDER_REPLICATE)
    n=60; x=np.arange(W0)-W0/2; f=np.concatenate([l,r],1)
    # feather the seam
    a=np.concatenate([l,l[:,::-1]],1); b=np.concatenate([r[:,::-1],r],1); w=np.clip(x/n*.5+.5,0,1); w=(w*w*(3-2*w))[None,:,None]
    f=a*(1-w)+b*w
    f=cv2.resize(f,(1920,int(712*S)),interpolation=cv2.INTER_CUBIC); f=cv2.GaussianBlur(f,(0,0),1.6)
    f=np.clip(f,0,255); 
    # deepen towards ink, keep the fire
    g=f/255; lum=g.mean(2,keepdims=True); g=np.clip((g-.035)*1.16,0,1); g=g*(.72+.5*np.clip(lum*1.6,0,1)); 
    cv2.imwrite(f"pl/{i:03d}.jpg",np.clip(g*255,0,255).astype(np.uint8),[1,94]); return f.shape
if __name__=="__main__":
    with P(4) as ex: print(list(ex.map(mk,range(14,130)))[0])
    v=[cv2.resize(cv2.imread(f"pl/{i:03d}.jpg"),(640,560)) for i in (20,45,70,95,110,125)]
    cv2.imwrite("ref/pl.png",np.vstack([np.hstack(v[:3]),np.hstack(v[3:])]))
