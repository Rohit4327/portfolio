import cv2,numpy as np,os
from concurrent.futures import ProcessPoolExecutor as P
os.makedirs("front",exist_ok=True); os.makedirs("duo",exist_ok=True)
ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
CR=np.float32([230,239,244]); IK=np.float32([18,15,14])
def f(i):
    im=cv2.imread(f"pl/{i:03d}.jpg").astype(np.float32); h,w=im.shape[:2]
    s=cv2.resize(im,(960,int(h/2)),interpolation=cv2.INTER_AREA); hh=s.shape[0]
    y=(np.arange(hh)/hh)[:,None]; d=cv2.GaussianBlur(s[...,2]-s[...,0],(0,0),2)
    a=np.maximum(ss(12,70,d)*ss(.72,.90,y),ss(.90,.95,y)); xx=np.arange(960)[None]; mid=np.exp(-((xx-480)/92.)**4); a=a*(1-mid*(1-ss(60,88,np.float32(i)))*(1-.9*ss(.945,.985,y))); a=cv2.GaussianBlur(a.astype(np.float32),(0,0),3)
    cv2.imwrite(f"front/{i:03d}.png",np.dstack([s,a*255]).astype(np.uint8),[16,1])
    if 38<=i<=72:
        L=cv2.GaussianBlur(im.mean(2)/255,(0,0),1.2); r=(im[...,2]-im[...,0])/255
        t=np.clip(ss(.30,.72,L)*.95+ss(.08,.35,r)*.45,0,1)[...,None]
        t=np.clip(t,0,1); cv2.imwrite(f"duo/{i:03d}.jpg",CR*(1-t)+IK*t,[1,93])
        a2=a*(1-mid); cv2.imwrite(f"duo/f{i:03d}.png",np.dstack([cv2.resize(CR*(1-t)+IK*t,(960,hh)),a2*255]).astype(np.uint8),[16,1])
if __name__=="__main__":
    with P(4) as ex: list(ex.map(f,range(16,130)))
