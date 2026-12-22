import json,re,urllib.request,concurrent.futures as cf,io,os
from PIL import Image
Image.MAX_IMAGE_PIXELS=None
UA={"User-Agent":"BinduFilmFetch/1.0 (personal video project)"}
def get(u,t=30): return urllib.request.urlopen(urllib.request.Request(u,headers=UA),timeout=t).read()
idx=json.load(open("data/stocksnap_index.json"))
SS="""ATX4KHFRHK 65IZ00R6EP 2EJYQBPJUU 2G3VPGYPBQ WXYINWDULE TNYTJ4YJBD RLKEERS2KW CPMOIDD6HK 3HY6QI9UFT OA7Y4F0QFK QHDM4P7AWV CSRIF40R4V MOGHVUSJIE ND9JSEK2QN 0XJAC8WFT0 RQ2OSZQHW9 X8CPTKKQEX IMUB39JBN1 R8N7JNCDF6 ZZBUGRU9DD 55UE1YGUPU BDUTHMGVCP 8LC5H9IZIU ELZU79WHYI XXNJAOGTCN LE8PCMM4GS QDNG1EOEU4 XBIQEOQM0O 9XY7V4YM5J 9KKTMNC9TP H5PBLQJSSY K2K4F0SJ4F ENTBVSVWWR UNVCFEO2HD 13LWXSWZKN URHMKVIMEC DZIZGF80RG 400OSSMOCJ B058618EEE KIQZK3COIU RGK6MWAYJK MGEIK1MVQX LU11OEKZEZ 1OBXVC1ARF LGBWHXHMEQ""".split()
CM="1999.227.a 1999.226.a 1977.62.b 1967.243.a 2011.212 1999.225 1955.49 1938.301.4.a 1932.119 1971.82 1925.500 1927.376 1936.17".split()
LC={"loc_bombay22":"ggbain/00300/00362v","loc_pydownee":"ppmsca/41400/41429v","loc_esplanade":"stereo/1s20000/1s26000/1s26600/1s26634v","loc_vt":"stereo/1s20000/1s26000/1s26500/1s26599v","loc_station":"wtc/4a00000/4a02000/4a02900/4a02943r","loc_calcutta":"wtc/4a00000/4a02000/4a02600/4a02649r","loc_loop":"stereo/1s20000/1s26000/1s26700/1s26707v","loc_office":"ds/06700/06730v","loc_rickshaw":"stereo/1s20000/1s27000/1s27000/1s27042v","loc_mosque":"stereo/1s20000/1s26000/1s26500/1s26575v","loc_barber":"stereo/1s20000/1s26000/1s26500/1s26581v","loc_madras":"wtc/4a00000/4a02000/4a02900/4a02951r"}
J=[("ss_"+i,["https://cdn.stocksnap.io/img-thumbs/960w/%s_%s.jpg"%(idx[i],i)]) for i in SS]
J+=[("cma_"+c.replace(".","_"),["https://openaccess-cdn.clevelandart.org/%s/%s_web.jpg"%(c,c)]) for c in CM]
J+=[(k,["https://tile.loc.gov/storage-services/service/pnp/%s.jpg"%v]) for k,v in LC.items()]
def f(j):
    for u in j[1]:
        for _ in range(2):
            try:
                im=Image.open(io.BytesIO(get(u))).convert("RGB")
                if "stereo" in u: # left half of a stereo card
                    w,h=im.size; im=im.crop((int(w*.075),int(h*.06),int(w*.485),int(h*.9)))
                im.save("img/%s.jpg"%j[0],quality=95); return j[0],im.size
            except Exception as e: err=repr(e)[:80]
    return j[0],err
with cf.ThreadPoolExecutor(12) as ex: r=list(ex.map(f,J))
print(len([1 for x in r if isinstance(x[1],tuple)]),"ok"); print([x for x in r if not isinstance(x[1],tuple)]); print([x for x in r if x[0].startswith(("cma","loc","ss_ATX"))])
