#include "engine/world.h"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <stdexcept>
namespace engine {
using json=nlohmann::json;
bool overlaps(const Rect&a,const Rect&b){return a.x<b.x+b.w&&a.x+a.w>b.x&&a.y<b.y+b.h&&a.y+a.h>b.y;}
std::vector<Character> loadCharacters(const std::filesystem::path& root){
 std::vector<Character> result; if(!std::filesystem::exists(root)) return result;
 for(const auto& entry:std::filesystem::directory_iterator(root)){if(!entry.is_directory())continue; try {std::ifstream f(entry.path()/"character.json"); json j; f>>j; Character c; c.id=j.at("id"); c.name=j.value("name",c.id); c.description=j.value("description",std::string{}); c.speed=j.value("speed",250.f); c.sprint=j.value("sprintSpeed",360.f); c.jump=j.value("jumpStrength",600.f); c.health=j.value("maxHealth",3); result.push_back(c);}catch(const std::exception&){} }
 std::sort(result.begin(),result.end(),[](auto&a,auto&b){return a.id<b.id;}); return result;
}
std::filesystem::path levelFilename(int number) {
 return "level_" + std::string(number < 10 ? "0" : "") + std::to_string(number) + ".json";
}
Level loadLevel(const std::filesystem::path& path){std::ifstream f(path); if(!f)throw std::runtime_error("Cannot open level: "+path.string()); json j; f>>j; Level l; l.name=j.at("name"); l.rows=j.at("rows").get<std::vector<std::string>>(); if(l.rows.empty()||l.rows[0].empty())throw std::runtime_error("Empty level"); l.height=(int)l.rows.size(); l.width=(int)l.rows[0].size(); for(auto&r:l.rows)if((int)r.size()!=l.width)throw std::runtime_error("Inconsistent level row widths"); l.spawnX=j.value("spawnX",100.f);l.spawnY=j.value("spawnY",400.f); return l;}
Save loadSave(const std::filesystem::path&p){Save s;try{std::ifstream f(p);json j;f>>j;if(j.value("version",0)!=1)return s;s.character=j.value("character",s.character);s.unlocked=std::max(1,j.value("unlocked",1));s.coins=std::max(0,j.value("coins",0));s.bestScore=std::max(0,j.value("bestScore",0));}catch(const std::exception&){}return s;}
void saveAtomic(const std::filesystem::path&p,const Save&s){std::filesystem::create_directories(p.parent_path());auto tmp=p;tmp+=".tmp";{std::ofstream f(tmp,std::ios::trunc);if(!f)throw std::runtime_error("Cannot write save");f<<json{{"version",1},{"character",s.character},{"unlocked",s.unlocked},{"coins",s.coins},{"bestScore",s.bestScore}}.dump(2);f.flush();if(!f)throw std::runtime_error("Cannot flush save");}std::error_code ec;std::filesystem::rename(tmp,p,ec);if(ec){std::filesystem::remove(p,ec);std::filesystem::rename(tmp,p);}}
static bool solid(const Level&l,int x,int y){return x<0||x>=l.width||(y>=0&&y<l.height&&l.rows[y][x]=='#');}
std::vector<Cup> spawnCups(const Level& level) {
 std::vector<Cup> cups;
 for (int y = 0; y + 1 < level.height; ++y) {
  for (int x = 0; x < level.width; ++x) {
   if (level.rows[y][x] == 'E' && level.rows[y + 1][x] == '#') {
    cups.push_back({{x * 40.f + 4, (y + 1) * 40.f - 30, 32, 30}});
   }
  }
 }
 return cups;
}
void patrol(Cup& cup, const Level& level, float dt) {
 const float destination = cup.box.x + cup.direction * 80.f * dt;
 const float leadingEdge = destination + (cup.direction > 0 ? cup.box.w : 0.f);
 const int column = static_cast<int>(std::floor(leadingEdge / 40));
 const int row = static_cast<int>(std::floor(cup.box.y / 40));
 if (solid(level, column, row) || !solid(level, column, row + 1)) {
  cup.direction = -cup.direction;
 } else {
  cup.box.x = destination;
 }
}
CupContact contactCup(const Rect& previous, const Player& player, const Cup& cup) {
 const float previousFeet = previous.y + previous.h;
 const float currentFeet = player.box.y + player.box.h;
 const bool horizontallyAligned = player.box.x < cup.box.x + cup.box.w &&
                                   player.box.x + player.box.w > cup.box.x;
 if (horizontallyAligned && previousFeet <= cup.box.y && currentFeet > cup.box.y) {
  return CupContact::Stomp;
 }
 return overlaps(player.box, cup.box) ? CupContact::Hit : CupContact::None;
}
void step(Player&p,const Level&l,const Input&i,float dt,const Character&c){
 if(p.grounded) p.jumpsUsed=0;
 p.coyote=p.grounded?0.10f:std::max(0.f,p.coyote-dt);p.buffer=i.jumpPressed?0.12f:std::max(0.f,p.buffer-dt);
 // Walking off a ledge uses the ground jump after the coyote window.
 if(!p.grounded&&p.coyote<=0&&p.jumpsUsed==0)p.jumpsUsed=1;
 float target=i.horizontal*(i.sprint?c.sprint:c.speed), accel=p.grounded?1800.f:1000.f; p.vx+=std::clamp(target-p.vx,-accel*dt,accel*dt);
 if(p.buffer>0&&p.coyote>0){p.vy=-c.jump;p.grounded=false;p.jumpsUsed=1;p.buffer=p.coyote=0;}
 else if(i.jumpPressed&&!p.grounded&&p.jumpsUsed==1){p.vy=-c.jump*0.9f;p.jumpsUsed=2;p.buffer=0;}
 if(!i.jumpHeld&&p.vy<0)p.vy+=1400*dt;
 p.vy=std::min(p.vy+1500*dt,900.f);
 // Small substeps prevent crossing a tile even for unusually large frame deltas.
 int n=std::max(1,(int)std::ceil(std::max(std::abs(p.vx*dt),std::abs(p.vy*dt))/12));float h=dt/n;p.grounded=false;
 for(int k=0;k<n;k++){p.box.x+=p.vx*h;for(int y=(int)std::floor(p.box.y/40);y<=(int)std::floor((p.box.y+p.box.h-0.01f)/40);y++)for(int x=(int)std::floor(p.box.x/40);x<=(int)std::floor((p.box.x+p.box.w-0.01f)/40);x++)if(solid(l,x,y)){if(p.vx>0)p.box.x=x*40-p.box.w;else if(p.vx<0)p.box.x=(x+1)*40;p.vx=0;}
 p.box.y+=p.vy*h;for(int y=(int)std::floor(p.box.y/40);y<=(int)std::floor((p.box.y+p.box.h-0.01f)/40);y++)for(int x=(int)std::floor(p.box.x/40);x<=(int)std::floor((p.box.x+p.box.w-0.01f)/40);x++)if(solid(l,x,y)){if(p.vy>0){p.box.y=y*40-p.box.h;p.grounded=true;}else if(p.vy<0)p.box.y=(y+1)*40;p.vy=0;}}
}
}
