import sys,soundfile as sf,numpy as np
from kokoro_onnx import Kokoro
k=Kokoro("dl/kokoro.onnx","dl/kokoro_voices.bin")
print([v for v in k.get_voices() if v[0]=='h'])
L=["ध्यान से देखो।","तुम्हें वो बिंदु दिखा?","हज़ारों तस्वीरों में, बस एक बिंदु।","ढूँढना है?","बस पूछ लो।","आई पे बिंदु क्यों होता है?","तीन।","दो।","एक।","हर बिंदु में, एक कहानी।","बिंदु। वन डॉट, इनफ़िनिट स्टोरीज़।"]
for v in sys.argv[1:]:
    for i,t in enumerate(L):
        a,sr=k.create(t,voice=v,speed=1.0,lang="hi"); sf.write(f"vo/{v}_{i:02d}.wav",a,sr)
    print(v,[round(len(sf.read(f"vo/{v}_{i:02d}.wav")[0])/24000,2) for i in range(len(L))])
