#include "engine/world.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace engine;
constexpr float dt=1.f/60;
int main(){
 assert(overlaps({0,0,10,10},{9,9,2,2}));assert(!overlaps({0,0,10,10},{10,0,2,2}));
 Level l;l.rows={"..........","..........","##########"};l.width=10;l.height=3;Player p;p.box={45,0,20,20};Character c;
 for(int i=0;i<120;i++)step(p,l,{},dt,c);assert(p.grounded);assert(p.box.y==60);
 Input j;j.jumpPressed=true;j.jumpHeld=true;step(p,l,j,dt,c);assert(p.vy<0&&p.jumpsUsed==1);
 for(int i=0;i<12;i++){Input held;held.jumpHeld=true;step(p,l,held,dt,c);}
 step(p,l,j,dt,c);assert(p.jumpsUsed==2&&p.vy<-400);
 for(int i=0;i<8;i++){Input held;held.jumpHeld=true;step(p,l,held,dt,c);}
 float before=p.vy;step(p,l,j,dt,c);assert(p.jumpsUsed==2&&p.vy>before); // no third jump
 for(int i=0;i<180&&!p.grounded;i++)step(p,l,{},dt,c);assert(p.grounded);
 step(p,l,j,dt,c);assert(p.jumpsUsed==1&&p.vy<0); // landing restores both jumps
 auto dir=std::filesystem::temp_directory_path()/"kmscadventure-test";std::filesystem::create_directories(dir);auto path=dir/"save.json";Save s;s.character="character_02";s.coins=12;saveAtomic(path,s);auto t=loadSave(path);assert(t.character==s.character&&t.coins==12);{std::ofstream f(path);f<<"broken";}assert(loadSave(path).coins==0);std::filesystem::remove_all(dir);
 // Simulate real jumps in each shipped level. Each coin must be collectible
 // from a safe platform and every gap must be crossable at walking speed.
 for(int n=1;n<=5;n++){
  auto map=loadLevel(std::filesystem::path(KMSC_TEST_ASSETS)/"levels"/("level_0"+std::to_string(n)+".json"));int coins=0,gaps=0;
  for(int y=0;y<map.height;y++)for(int x=0;x<map.width;x++)if(map.rows[y][x]=='C'){
   ++coins;assert(map.rows[15][x]=='#');Player q;q.box={x*40.f+4,552,32,48};q.grounded=true;Rect coin{x*40.f,y*40.f,40,40};bool collected=overlaps(q.box,coin);
   for(int f=0;f<80&&!collected;f++){Input input;input.jumpPressed=f==0;input.jumpHeld=f<25;step(q,map,input,dt,c);collected=overlaps(q.box,coin);}assert(collected);
  }
  for(int x=1;x<map.width-1;x++)if(map.rows[15][x]=='.'&&map.rows[15][x-1]=='#'){
   int end=x;while(end<map.width&&map.rows[15][end]=='.')end++;assert(end<map.width);++gaps;
   Player q;q.box={x*40.f-75,552,32,48};q.grounded=true;
   for(int f=0;f<110 && q.box.x<end*40;f++){Input input;input.horizontal=1;input.jumpPressed=f==5;input.jumpHeld=f>=5&&f<30;step(q,map,input,dt,c);}
   assert(q.box.x>=end*40&&q.box.y<600);
  }
  assert(coins==12&&gaps==6);
 }
 std::cout<<"Engine and level tests passed\n";
}
