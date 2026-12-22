import cv2,sys,numpy as np
f,out,step=sys.argv[1],sys.argv[2],int(sys.argv[3]); a,b=int(sys.argv[4]),int(sys.argv[5]); cols=int(sys.argv[6]); w=int(sys.argv[7])
v=cv2.VideoCapture(f); T=[]; L=[]; i=0; sm=[]
while 1:
    ok,x=v.read()
    if not ok: break
    s=cv2.resize(x,(64,36) if x.shape[1]>x.shape[0] else (36,64),interpolation=cv2.INTER_AREA).astype(np.float32)/255; lin=np.where(s<=.04045,s/12.92,((s+.055)/1.055)**2.4); L.append((lin*[.0722,.7152,.2126]).sum(2))
    if a<=i<b and (i-a)%step==0:
        h=int(w*x.shape[0]/x.shape[1]); t=cv2.resize(x,(w,h),interpolation=cv2.INTER_AREA); cv2.putText(t,f"{i/24:.2f}",(4,14),0,.42,(0,0,0),3); cv2.putText(t,f"{i/24:.2f}",(4,14),0,.42,(0,255,255),1); T.append(t)
    i+=1
while len(T)%cols: T.append(np.zeros_like(T[0]))
cv2.imwrite(out,np.vstack([np.hstack(T[k:k+cols]) for k in range(0,len(T),cols)]),[1,86])
# general flashes (WCAG): opposing luminance swings >=.10 where the darker side <.80, over >25% of the frame; count pairs in any second
L=np.array(L); n,h,w2=L.shape; ext=L[0].copy(); last=np.zeros((h,w2)); ref=L[0].copy(); ev=np.zeros((n,h,w2),bool)
hi=L[0].copy(); lo=L[0].copy()
for k in range(1,n):
    hi=np.maximum(hi,L[k]); lo=np.minimum(lo,L[k]); up=(L[k]-lo>=.1)&(lo<.8)&(last!=1); dn=(hi-L[k]>=.1)&(L[k]<.8)&(last!=-1)
    ev[k]=up|dn; last=np.where(up,1,np.where(dn,-1,last)); hi=np.where(ev[k],L[k],hi); lo=np.where(ev[k],L[k],lo)
c=np.cumsum(ev,0); W=[(c[min(n-1,k+23)]-(c[k-1] if k else 0)) for k in range(n)]; fr=[(x>=7).mean() for x in W]
bad=[(round(k/24,2),round(float(q),2)) for k,q in enumerate(fr) if q>.25]; print(n,"frames; seconds with >3 flashes over >25% of screen:",bad[:3],"...",bad[-2:] if bad else "none", "worst area",round(max(fr),3))
