import sys,glob,subprocess
d,out,cols=sys.argv[1],sys.argv[2],int(sys.argv[3])
fs=sorted(glob.glob(d+'/*.jpg'));rows=-(-len(fs)//cols)
subprocess.run(['ffmpeg','-v','error','-y','-pattern_type','glob','-i',d+'/*.jpg','-vf',f"scale=640:360,drawtext=text='%{{metadata\\:lavf.image2.pattern_type}}':x=0:y=0,tile={cols}x{rows}",'-frames:v','1',out])
