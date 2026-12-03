#include "Engine.h"
#include <iostream>
#include <memory>
#include <cmath>
int main(){std::cout<<"warmup,type,feedback,mix,first_nonzero,peak_at,peak\n";for(int warmup:{0,2048})for(int t:{7,8,17,18})for(double fb:{0.,.3})for(double mix:{0.,.5,1.}){if(t!=7&&fb!=0)continue;auto m=std::make_unique<anks::StereoRackModule>();m->prepare(48000);anks::RackParameters p;p.type=t;p.mix=mix;p.shiftHz=0;p.shiftFeedback=fb;p.freezeHold=false;m->configure(p,220,120,0,true);for(int i=0;i<warmup;++i)m->next({0,0});int first=-1,at=-1;double peak=0;for(int i=0;i<4096;++i){auto y=m->next({i==0?.1:0,0});if(first<0&&std::abs(y.left)>1e-8)first=i;if(std::abs(y.left)>peak){peak=std::abs(y.left);at=i;}}std::cout<<warmup<<','<<t<<','<<fb<<','<<mix<<','<<first<<','<<at<<','<<peak<<'\n';}}
