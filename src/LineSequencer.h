#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace anks::line {
// Single-track adaptation of KINETAKT TRIG timing/conditions. ANKS Labs.
constexpr int maxSteps=64;
struct Step{bool on=false,tie=false;std::array<int,4>notes{{60,-1,-1,-1}};int velocity=100,probability=100,condition=0,micro=0,retrig=1;double length=1;};
struct Pattern{int length=16,speed=1,swing=50,division=3;std::array<Step,maxSteps>steps{};};
inline bool cycle(int code,int&a,int&b){if(code<9)return false;int n=code-9;for(b=2;b<=8;++b){if(n<b){a=n+1;return true;}n-=b;}return false;}
inline double divisionBeat(int i){constexpr double f[]={1,.5,1./3,.25,1./6,.125};return f[std::clamp(i,0,5)];}
inline double speedFactor(int i){constexpr double f[]={2,1,.5,.25,.125};return f[std::clamp(i,0,4)];}
struct Event{int offset=0,note=0,velocity=0;};
class Player{
 struct Pending{double at=0,end=0;int note=0,velocity=0;bool tie=false;};
 std::array<Pending,2048>queue{};int queued=0;
 std::array<double,128>ends{};
 double position=0,expected=0;bool running=false,previous=false;uint32_t random=1;
 bool pass(const Step&s,long long lap,bool fill){bool p=true,conditional=true;switch(s.condition){case 0:conditional=false;break;case 1:p=fill;break;case 2:p=!fill;break;case 3:p=previous;conditional=false;break;case 4:p=!previous;conditional=false;break;case 5:p=false;break;case 6:p=true;break;case 7:p=lap==0;break;case 8:p=lap>0;break;default:int a=1,b=1;if(cycle(s.condition,a,b))p=lap%b==a-1;break;}if(p&&s.probability<100){random=random*1664525u+1013904223u;p=int((random>>16)%100)<s.probability;conditional=true;}if(conditional)previous=p;return p;}
public:
 Player(){ends.fill(-1);}
 void reset(){queued=0;ends.fill(-1);position=expected=0;running=previous=false;random=1;}
 double playPosition()const{return position;}
 template<class Sink>void stop(Sink&&sink){for(int n=0;n<128;++n)if(ends[n]>=0){sink(Event{0,n,0});ends[n]=-1;}queued=0;running=false;previous=false;}
 template<class Sink>void process(const Pattern&p,int samples,double sr,double bpm,bool play,bool host,double ppq,bool fill,Sink&&sink){for(int base=0;base<samples;base+=1024)processChunk(p,std::min(1024,samples-base),sr,bpm,play,host,ppq+base*bpm/(60*sr),fill,[&](Event e){e.offset+=base;sink(e);});}
 // quarter-note timeline; all storage is fixed, generated events are ordered by sample.
 template<class Sink>void processChunk(const Pattern&p,int samples,double sr,double bpm,bool play,bool host,double ppq,bool fill,Sink&&sink){
  if(samples<=0)return;
  if(!play){if(running)stop(sink);return;}
  if(!std::isfinite(sr)||sr<=0)sr=48000;
  if(!std::isfinite(bpm))bpm=120;
  if(!std::isfinite(ppq)||std::abs(ppq)>1e9)ppq=expected;
  bpm=std::clamp(bpm,20.,400.);const double delta=bpm/(60*sr),speed=speedFactor(p.speed),step=divisionBeat(p.division)/speed;
  if(!running||(host&&std::abs(ppq-expected)>.01)){stop(sink);position=host?ppq:0;running=true;random=1;}
  const double start=position,end=start+samples*delta;const int length=std::clamp(p.length,1,64);
  // Include adjacent nominal steps because a negative micro offset anticipates a trig.
  const long long first=std::max(0LL,(long long)std::floor(start/step)-2),last=(long long)std::ceil(end/step)+2;
  struct Cue{double at;long long k;};std::array<Cue,128>cues{};int cueCount=0;
  for(long long k=first;k<=last;++k){const auto&s=p.steps[size_t(k%length)];if(!s.on)continue;
   const double at=(k+std::clamp(s.micro,-23,23)/24.+((k&1)?(std::clamp(p.swing,50,80)-50)/50.:0.))*step;
   if(at<start-1e-10||at>=end-1e-10||at<0)continue;
   if(cueCount<int(cues.size()))cues[cueCount++]={at,k};
  }
  std::sort(cues.begin(),cues.begin()+cueCount,[](auto&a,auto&b){return a.at==b.at?a.k<b.k:a.at<b.at;});
  for(int c=0;c<cueCount;++c){auto [at,k]=cues[c];const auto&s=p.steps[size_t(k%length)];
   if(!pass(s,k/length,fill))continue;
   const int hits=std::clamp(s.retrig,1,8);for(int h=0;h<hits;++h)for(int note:s.notes)if(note>=0&&note<=127&&queued<int(queue.size())){const double t=at+h*step/hits;queue[queued++]={t,t+(s.tie?std::max(1.,s.length):std::max(.02,s.length)/hits)*step,note,std::clamp(s.velocity,1,127),s.tie};}
  }
  std::sort(queue.begin(),queue.begin()+queued,[](auto&a,auto&b){if(a.at!=b.at)return a.at<b.at;if(a.note!=b.note)return a.note<b.note;return a.end<b.end;});
  int consumed=0;
  for(;;){double next=consumed<queued?queue[consumed].at:end;
   for(double t:ends)if(t>=0)next=std::min(next,t);
   const int offset=std::max(0,int(std::ceil((next-start)/delta-1e-8)));if(offset>=samples||next>=end-1e-10)break;
   while(consumed<queued&&queue[consumed].at<=next+1e-10){auto q=queue[consumed++];
    const bool joined=q.tie&&ends[q.note]>=q.at-1e-10;
    if(!joined){if(ends[q.note]>=0)sink(Event{offset,q.note,0});sink(Event{offset,q.note,q.velocity});}
    ends[q.note]=std::max(q.end,joined?ends[q.note]:q.end);
   }
   for(int n=0;n<128;++n)if(ends[n]>=0&&ends[n]<=next+1e-10){sink(Event{offset,n,0});ends[n]=-1;}
  }
  for(int i=consumed;i<queued;++i)queue[i-consumed]=queue[i];
  queued-=consumed;
  position=end;expected=end;
 }
};
}
