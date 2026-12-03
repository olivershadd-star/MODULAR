#include "Engine.h"
#include <iostream>
#include <memory>
#include <iomanip>
int main(){
 auto m=std::make_unique<anks::RackModule>();m->prepare(48000);anks::RackParameters p;p.type=4;p.mix=1;p.scatter=0;m->configure(p,220,120,0,true);
 int births=0,oldCount=0;std::cout<<std::setprecision(10)<<"onset_s,grain_length_s,fragment_ms,period_ms,estimated_wraps\n";
 for(int i=0;i<24000;++i){auto y=m->next(.1*std::sin(2*anks::pi*377*i/48000));(void)y;if(m->grainCount>oldCount&&births++<10){auto&g=m->grains[m->grainCount-1];std::cout<<(i+1)/48000.<<','<<g.length/48000.<<','<<g.span/48.<<','<<g.period/48.<<','<<g.length*g.step/g.period<<'\n';}oldCount=m->grainCount;}
 auto stereo=std::make_unique<anks::StereoRackModule>();stereo->prepare(48000);p.scatter=1;stereo->configure(p,220,120,0,true);double difference=0;
 for(int i=0;i<96000;++i){double x=.1*std::sin(2*anks::pi*377*i/48000);auto y=stereo->next({x,x});difference=std::max(difference,std::abs(y.left-y.right));}std::cout<<"mono_in_stereo_difference,"<<difference<<'\n';
 for(double density:{1.,4.,8.,12.,20.,32.,48.,64.}){m->prepare(48000);p.density=density;p.grainSize=.08;p.scatter=0;m->configure(p,220,120,0,true);double energy=0,peak=0;int silent=0;for(int i=0;i<96000;++i){double y=m->next(.1*std::sin(2*anks::pi*377*i/48000));if(i>=48000){energy+=y*y;peak=std::max(peak,std::abs(y));silent+=std::abs(y)<1e-6;}}std::cout<<"density,"<<density<<",RMS,"<<std::sqrt(energy/48000)<<",peak,"<<peak<<",silent_fraction,"<<silent/48000.<<'\n';}
}
