#include "LineSequencer.h"
#include <vector>
#include <stdexcept>
#include <iostream>
#include <cstdlib>
#include <new>
static bool tracking=false;static size_t allocations=0;
void*operator new(size_t n){if(tracking)++allocations;if(auto*p=std::malloc(n?n:1))return p;throw std::bad_alloc();}
void*operator new[](size_t n){return ::operator new(n);}
void operator delete(void*p)noexcept{std::free(p);}
void operator delete[](void*p)noexcept{std::free(p);}
void operator delete(void*p,size_t)noexcept{std::free(p);}
void operator delete[](void*p,size_t)noexcept{std::free(p);}
using namespace anks::line;
void check(bool b,const char*s){if(!b)throw std::runtime_error(s);}
std::vector<std::array<int,3>>run(int block,bool host=false){Pattern p;p.steps[0].on=true;p.steps[0].notes={{60,64,67,-1}};p.steps[0].length=.5;p.steps[3].on=true;p.steps[3].notes[0]=72;p.steps[3].micro=-7;p.steps[3].retrig=3;p.steps[7].on=true;p.steps[7].probability=43;p.steps[7].notes[0]=45;Player player;std::vector<std::array<int,3>>events;for(int base=0;base<96000;base+=block)player.process(p,std::min(block,96000-base),48000,120,true,host,base/24000.,false,[&](Event e){events.push_back({base+e.offset,e.note,e.velocity});});return events;}
int main(){check(run(64)==run(511),"callback-size dependent notes");check(run(64)==run(127,true),"host timing differs from internal clock");auto a=run(128);check(a.size()>=12,"missing chord/retrig");check(a[0][0]==0&&a[0][2]>0,"first note delayed");Pattern p;p.steps[0].on=true;p.steps[0].probability=0;Player q;int on=0,off=0;q.process(p,48000,48000,120,true,false,0,false,[&](Event e){if(e.velocity)++on;});check(!on,"probability zero played");p.steps[0].probability=100;q.reset();q.process(p,128,48000,120,true,false,0,false,[&](Event e){if(e.velocity)++on;});q.process(p,128,48000,120,false,false,0,false,[&](Event e){if(!e.velocity)++off;});check(on==1&&off==1,"stop left notes held");int x,y;check(cycle(9,x,y)&&x==1&&y==2,"cycle condition coding changed");p.length=1;p.steps[0].condition=9;q.reset();on=0;q.process(p,48000,48000,120,true,false,0,false,[&](Event e){if(e.velocity)++on;});check(on==4,"1:2 condition incorrect");q.reset();on=0;q.process(p,128,48000,120,true,true,-4,false,[&](Event e){if(e.velocity)++on;});check(!on,"host preroll triggered early");q.reset();tracking=true;for(int i=0;i<1000;++i)q.process(p,128,48000,120,true,false,0,false,[](Event){});tracking=false;check(!allocations,"sequencer allocated in audio");std::cout<<"PASS: internal/host timing, callback invariance, chords/retrigs, probability, stop and cycle conditions\n";}
