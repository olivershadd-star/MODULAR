#include "Engine.h"
#include <memory>
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
std::string rss(){std::ifstream f("/proc/self/status");std::string s;while(std::getline(f,s))if(s.rfind("VmRSS:",0)==0)return s;return "unavailable";}
std::vector<double> fm(bool input,double ratio,double feedback){auto m=std::make_unique<anks::StereoRackModule>();m->prepare(48000);anks::RackParameters p;p.type=14;p.mix=1;p.inputConnected=input;p.genRatio=ratio;p.genFeedback=feedback;m->configure(p,220,120,0,true);std::vector<double> out(8192);for(int i=0;i<8192;++i){m->setSourceEnvelope(1);out[i]=m->next({.15*std::sin(2*anks::pi*317*i/48000),0}).left;}return out;}
double diff(const std::vector<double>&a,const std::vector<double>&b){double d=0;for(size_t i=0;i<a.size();++i)d=std::max(d,std::abs(a[i]-b[i]));return d;}
int main(){std::cout<<"sizeof RackParameters "<<sizeof(anks::RackParameters)<<" StereoRackModule "<<sizeof(anks::StereoRackModule)<<" Engine "<<sizeof(anks::Engine)<<" bytes\n";std::cout<<"before "<<rss()<<"\n";{auto e=std::make_unique<anks::Engine>();std::cout<<"engine constructed "<<rss()<<"\n";e->prepare(48000);std::cout<<"engine prepared 48k "<<rss()<<"\n";}
for(bool input:{false,true}){auto baseline=fm(input,2,0);std::cout<<"FM input="<<input<<" ratio 2->7 maxdiff "<<diff(baseline,fm(input,7,0))<<" feedback0->.9 "<<diff(baseline,fm(input,2,.9))<<"\n";}
anks::FrequencyShift shift;shift.prepare(48000);int peak=-1;double max=0;for(int i=0;i<256;++i){double x=shift.next(i==0?1:0,0);if(std::abs(x)>max){max=std::abs(x);peak=i;}}std::cout<<"frequency shifter shift0 impulse peak "<<peak<<" amplitude "<<max<<"\n";
anks::SpectralHold freeze;freeze.prepare();peak=-1;max=0;for(int i=0;i<8192;++i){double x=freeze.next(i==4096?1:0,false);if(std::abs(x)>max){max=std::abs(x);peak=i;}}std::cout<<"freeze free impulse delay "<<peak-4096<<" amplitude "<<max<<"\n";}
