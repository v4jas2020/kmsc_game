#include "engine/world.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace engine;
int main(){assert(overlaps({0,0,10,10},{9,9,2,2}));assert(!overlaps({0,0,10,10},{10,0,2,2}));Level l;l.rows={"..........","..........","##########"};l.width=10;l.height=3;Player p;p.box={45,0,20,20};Character c;for(int i=0;i<120;i++)step(p,l,{},1.f/60,c);assert(p.grounded);assert(p.box.y==60);Input j;j.jumpPressed=true;j.jumpHeld=true;step(p,l,j,1.f/60,c);assert(p.vy<0);auto dir=std::filesystem::temp_directory_path()/"kmscadventure-test";std::filesystem::create_directories(dir);auto path=dir/"save.json";Save s;s.character="character_02";s.coins=12;saveAtomic(path,s);auto t=loadSave(path);assert(t.character==s.character&&t.coins==12);{std::ofstream f(path);f<<"broken";}assert(loadSave(path).coins==0);std::filesystem::remove_all(dir);std::cout<<"Engine tests passed\n";}
