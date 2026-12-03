#include "Engine.h"
#include <memory>
#include <iostream>
int main(){std::cout<<"unison_voices,pre_limit_peak,post_limit_peak,clamped_samples\n";for(int n:{1,2,4,8}){auto e=std::make_unique<anks::Engine>();e->parameters.rack.enabled=true;e->parameters.waveform=1;e->parameters.polyphony=8;e->prepare(48000);for(int i=0;i<n;++i)e->noteOn(60,1,1);double peak=0,post=0;int hits=0;for(int i=0;i<9600;++i){if(i%128==0)e->beginBlock();auto y=e->nextStereo();peak=std::max(peak,e->peak);post=std::max(post,std::abs(y.left));if(std::abs(y.left)>=.9799999)++hits;}std::cout<<n<<','<<peak<<','<<post<<','<<hits<<'\n';}}
