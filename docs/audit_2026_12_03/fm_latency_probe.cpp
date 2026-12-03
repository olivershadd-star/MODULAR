#include "Engine.h"
#include <iostream>
#include <memory>
#include <vector>
#include <cmath>
int main(){const int event=4096;for(double sr:{44100.,48000.,96000.})for(double hz:{110.,440.}){anks::FmSource a,b;a.prepare(sr);b.prepare(sr);anks::FmParameters p;p.index=.001;p.modSustain=1;p.velocity=0;p.ampSustain=1;a.configure(hz,p,0,.01,1,true);b.configure(hz,p,0,.01,1,true);int peak=-1,first=-1;double max=0,energy=0,weighted=0;std::vector<double> delta(128);for(int i=0;i<event+128;++i){double base=b.next(true,0,true),y=a.next(true,i==event?1.:0.,true),d=y-base;if(i>=event){delta[size_t(i-event)]=d;if(std::abs(d)>max){max=std::abs(d);peak=i-event;}if(first<0&&std::abs(d)>1e-12)first=i-event;energy+=d*d;weighted+=(i-event)*d*d;}}std::cout<<"sr="<<sr<<" carrier="<<hz<<" modulation impulse: first>1e-12="<<first<<" max sample="<<peak<<" energy centroid="<<weighted/energy<<" amplitude="<<max<<"\n";if(sr==48000&&hz==110)for(int i=0;i<32;++i)std::cout<<"delta["<<i<<"]="<<delta[size_t(i)]<<"\n";}
// Envelope-only response in the full module: index=0, constant input established, slight step.
for(double sr:{44100.,48000.,96000.}){auto a=std::make_unique<anks::StereoRackModule>();auto b=std::make_unique<anks::StereoRackModule>();a->prepare(sr);b->prepare(sr);anks::RackParameters p;p.type=14;p.inputConnected=true;p.genIndex=0;p.mix=1;a->configure(p,110,120,0,true);b->configure(p,110,120,0,true);int first=-1;double max=0;for(int i=0;i<event+64;++i){double y=a->next({i<event?.1:.11,0}).left,base=b->next({.1,0}).left,d=y-base;if(i>=event){if(first<0&&std::abs(d)>1e-12)first=i-event;max=std::max(max,std::abs(d));}}std::cout<<"sr="<<sr<<" full module amplitude step (FMindex0): first>1e-12="<<first<<" maxdiff="<<max<<"\n";}
}
