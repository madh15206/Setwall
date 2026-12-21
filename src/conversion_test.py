# Run with Python 3 on a development host with ffmpeg and ffprobe on PATH.
import subprocess as sp, re,json,shlex,pathlib,tempfile,struct
workspace=tempfile.TemporaryDirectory()
root=pathlib.Path(workspace.name)
read=pathlib.Path(__file__).with_name("setwall.cpp").read_text()
def value(name):
 return re.search(r'static const wchar_t '+name+r'\[\]\s*=\s*L"(.*?)";',read,re.S).group(1)
cmd=read.split('if(!fmt(cmd,',1)[1].split(',ff,path,hq?filterHQ:filter,hq?hqEncode:standardEncode,temp)',1)[0]
cmd="".join(json.loads('"'+line.strip()[2:-1]+'"') for line in cmd.splitlines())
inputfile=str(root/'sample & (Sky) test.mp4')
outputfile=str(root/'test capped.mp4')
assert 'add(hq?3:2)' in read
stillfile=root/'test capped.bmp.part'
preview=pathlib.Path(__file__).with_name("preview.h").read_text()
line=preview.split('if(!fmt(command,',1)[1].split(',ff,file,temp)',1)[0]
command="".join(json.loads('"'+x.strip()[2:-1]+'"') for x in line.splitlines())
stillargs=shlex.split(command.replace('%ls','%s')%('ffmpeg',outputfile,str(stillfile)))
for profile,encoder in [('filter','standardEncode'),('filterHQ','hqEncode')]:
 fil=value(profile)
 options=value(encoder)
 args=shlex.split(cmd.replace('%ls','%s')%('ffmpeg',inputfile,fil,options,outputfile))
 print(profile,options)
 for w,h,f,ow,oh,of in [(3840,2160,60,1920,1080,"24/1"),(1920,1080,30,1920,1080,"24/1"),(1280,720,15,1280,720,"15/1"),(1080,1920,24,608,1080,"24/1"),(2560,1080,'24000/1001',1920,810,'24000/1001'),(1280,720,'30000/1001',1280,720,'24/1')]:
  sp.check_call(['ffmpeg','-v','error','-y','-f','lavfi','-i',f"testsrc2=size={w}x{h}:rate={f}:duration=0.25",'-f','lavfi','-i','sine=frequency=220:duration=1','-c:v','libx264','-threads','2','-preset','ultrafast','-c:a','aac',inputfile])
  sp.check_call(args,stderr=sp.PIPE)
  s=json.loads(sp.check_output(['ffprobe','-v','error','-of','json','-show_streams',outputfile]))['streams']
  assert len(s)==1
  v=s[0]
  info=tuple(v[k] for k in ('width','height','avg_frame_rate','codec_name','pix_fmt'))
  print((w,h,f),'->',info,flush=True)
  assert info==(ow,oh,of,'h264','yuv420p')
  sp.check_call(stillargs)
  data=stillfile.read_bytes()
  assert data[:2]==b'BM'
  assert struct.unpack_from('<I',data,10)[0]==54
  assert struct.unpack_from('<IiiHHI',data,14)==(40,ow,oh,1,24,0)
  assert len(data)==54+((ow*3+3)&~3)*oh
  assert len(data)<=6500000
  print('PASS: valid standby frame',len(data),'bytes',flush=True)
open(inputfile,'wb').write(b'bad input')
assert sp.call(args,stderr=sp.DEVNULL)!=0
print("bad input rejected")
