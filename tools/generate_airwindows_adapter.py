from pathlib import Path
import re
root=Path(__file__).resolve().parents[1];names=['PurestDrive','Mackity','Highpass','Lowpass','Chorus','PurestEcho','Reverb','Mojo'];ref=root/'third_party/airwindows/reference'
out='''// Derived from Chris Johnson / Airwindows, MIT. See third_party/airwindows/LICENSE.
// Pinned Kick sources retained verbatim in reference/. Native double DSP, no VST host.
#pragma once
#include <cmath>
#include <cstdint>
#include <array>
#include <vector>
#include <memory>
#include <algorithm>
namespace anks::air {
// Generation-tagged delay memory: no buffer clearing or allocation on Note On.
template<class T,size_t N>class Ring{std::vector<T>d=std::vector<T>(N);std::vector<uint32_t>stamp=std::vector<uint32_t>(N);uint32_t epoch=1;public:void clear(){if(++epoch==0){std::fill(stamp.begin(),stamp.end(),0);epoch=1;}}T&operator[](size_t i){i%=N;if(stamp[i]!=epoch){d[i]=0;stamp[i]=epoch;}return d[i];}};
'''
for name in names:
 h=(ref/(name+'.h')).read_text();cpp=(ref/(name+'.cpp')).read_text();proc=(ref/(name+'Proc.cpp')).read_text();fields=h.split('private:')[1].split('};')[0];fields=re.sub(r'char _programName[^;]+;|std::set< std::string > _canDo;','',fields)
 constants={k:int(v) for k,v in re.findall(r'const static int (\w+) = (\d+);',fields)};large=[]
 def arr(m):
  typ,key,sz=m.groups();n=int(sz) if sz.isdigit() else constants[sz]
  if n<64:return m.group(0)
  large.append(key);return f'Ring<{typ},{n}> {key};'
 fields=re.sub(r'(double|float) (\w+)\[(\w+)\];',arr,fields)
 init=cpp.split('AudioEffectX(audioMaster, kNumPrograms, kNumParameters)')[1].split('_canDo.insert')[0].lstrip().removeprefix('{')
 # Remove initialization loops only for large delay arrays. Scalar and small filter state remain.
 init=re.sub(r'for\s*\([^)]*\)\s*\{[^}]*\}',lambda m:'' if any(re.search(r'\b'+k+r'\[',m.group()) for k in large) else m.group(),init)
 init=re.sub(r'fpdL = 1.0; while[^\n]+','fpdL=0x9e3779b9u;',init);init=re.sub(r'fpdR = 1.0; while[^\n]+','fpdR=0x1234567u;',init)
 init=re.sub(r'double\(rand\(\)\) \* -2147483647.0','0.37',init)
 reset=''.join(k+'.clear();' for k in large)+init
 method=proc.split('void '+name+'::processDoubleReplacing')[1];method=method[method.index('{')+1:method.rfind('}')]
 # Preserve the upstream sample loop, parameter scaling and dither/denormal handling.
 count=int(re.search(r'kNumParameters\s*=\s*(\d+)',h).group(1));params='ABCDE'[:count]
 labels=dict(re.findall(r'case kParam([A-E]): vst_strncpy \(text, "([^"]*)"',cpp.split('getParameterName')[1].split('getParameterDisplay')[0]))
 defaults=[float(re.search(r'\b'+p+r'\s*=\s*([0-9.]+)',init).group(1)) for p in params]
 out+=f'class {name}{{\n{fields}\ndouble sampleRate=48000;double getSampleRate()const{{return sampleRate;}}\npublic:\n{name}(){{reset();}}void reset(){{{reset}}}\nvoid prepare(double sr){{sampleRate=sr;reset();}}\nvoid set(int n,double v){{switch(n){{'+''.join(f'case {i}:{p}=float(v);break;' for i,p in enumerate(params))+'}}\n'
 out+=f'void process(double**inputs,double**outputs,int sampleFrames){{{method}}}\n}};\n'
 print(name,count,labels,defaults)
 # metadata for later generation
 (ref/(name+'.meta.json')).write_text(__import__('json').dumps({'name':name,'params':[labels.get(p,p) for p in params],'defaults':defaults}))
out+='}\n';(root/'src/AirwindowsDsp.h').write_text(out)
